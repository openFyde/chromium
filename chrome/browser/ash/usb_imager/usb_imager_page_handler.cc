// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ash/usb_imager/usb_imager_page_handler.h"

#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "base/files/file_path.h"
#include "base/functional/bind.h"
#include "base/task/thread_pool.h"
#include "chrome/grit/generated_resources.h"
#include "content/public/browser/web_contents.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/shell_dialogs/select_file_policy.h"
#include "ui/shell_dialogs/selected_file_info.h"

namespace ash {

UsbImagerPageHandler::UsbImagerPageHandler(
    mojo::PendingReceiver<usb_imager::mojom::PageHandler> receiver,
    mojo::PendingRemote<usb_imager::mojom::Page> page,
    content::WebContents* web_contents)
    : receiver_(this, std::move(receiver)),
      page_(std::move(page)),
      web_contents_(web_contents) {
  // Construct DeviceLister here (after weak_ptr_factory_ is initialized via
  // its in-class initializer) so the on_changed callback can hold a WeakPtr.
  device_lister_ = std::make_unique<DeviceLister>(base::BindRepeating(
      &UsbImagerPageHandler::PushDeviceList, weak_ptr_factory_.GetWeakPtr()));
}

UsbImagerPageHandler::~UsbImagerPageHandler() {
  if (select_file_dialog_) {
    select_file_dialog_->ListenerDestroyed();
  }
}

void UsbImagerPageHandler::ListDevices(ListDevicesCallback callback) {
  device_lister_->List(std::move(callback));
}

void UsbImagerPageHandler::PickImage(PickImageCallback callback) {
  // Only one picker at a time; reject re-entrant calls immediately.
  if (select_file_dialog_) {
    std::move(callback).Run(std::nullopt, std::nullopt, 0,
                            usb_imager::mojom::PartitionTable::kUnknown);
    return;
  }

  pick_image_callback_ = std::move(callback);

  // Pass nullptr for the policy: this is an internal ash SWA (not an extension
  // or web page), so no enterprise file-dialog policy check is needed.
  select_file_dialog_ = ui::SelectFileDialog::Create(this, nullptr);

  // Build the FileTypeInfo for disk images (one group, multiple extensions).
  ui::SelectFileDialog::FileTypeInfo file_type_info;
  file_type_info.extensions.resize(1);
  // Only formats we actually support: raw (.img/.iso/.bin) burned directly,
  // plus .xz/.gz which the image_burner daemon stream-decompresses on the fly.
  file_type_info.extensions[0] = {
      FILE_PATH_LITERAL("img"),
      FILE_PATH_LITERAL("iso"),
      FILE_PATH_LITERAL("bin"),
      // The image_burner daemon streams-decompresses .xz and .gz on the fly.
      // .zip is not offered: it is not streamable and the daemon rejects it.
      FILE_PATH_LITERAL("xz"),
      FILE_PATH_LITERAL("gz"),
  };
  file_type_info.extension_description_overrides.resize(1);
  file_type_info.extension_description_overrides[0] =
      l10n_util::GetStringUTF16(IDS_USB_IMAGER_FILE_TYPE_DISK_IMAGES);

  gfx::NativeWindow parent_window =
      web_contents_->GetTopLevelNativeWindow();

  select_file_dialog_->SelectFile(
      ui::SelectFileDialog::SELECT_OPEN_FILE,
      /*title=*/std::u16string(),
      /*default_path=*/base::FilePath(),
      &file_type_info,
      /*file_type_index=*/0,
      /*default_extension=*/base::FilePath::StringType(),
      parent_window);
}

void UsbImagerPageHandler::StartFlash(const std::string& device_id,
                                      const std::string& image_path) {
  // One flash at a time. Reject a concurrent start the same way FlashController
  // does (the mojom FlashError enum has no dedicated "busy" value).
  if (flash_controller_.is_busy()) {
    page_->OnFlashError(usb_imager::mojom::FlashError::kBurnFailed);
    return;
  }

  // Resolve the opaque, backend-issued device id to a real /dev/... path. The
  // UI never sends a constructed path; if the id is unknown the device was
  // unplugged between enumeration and start.
  std::optional<base::FilePath> device_path =
      device_lister_->ResolvePath(device_id);
  if (!device_path) {
    page_->OnFlashError(usb_imager::mojom::FlashError::kDeviceGone);
    return;
  }

  flash_controller_.Start(
      *device_path, base::FilePath(image_path),
      base::BindRepeating(&UsbImagerPageHandler::OnFlashProgress,
                          weak_ptr_factory_.GetWeakPtr()),
      base::BindOnce(&UsbImagerPageHandler::OnFlashDone,
                     weak_ptr_factory_.GetWeakPtr()),
      base::BindOnce(&UsbImagerPageHandler::OnFlashFailed,
                     weak_ptr_factory_.GetWeakPtr()));
}

void UsbImagerPageHandler::CancelFlash() {
  flash_controller_.Cancel();
}

void UsbImagerPageHandler::OnFlashProgress(
    usb_imager::mojom::ProgressPtr progress) {
  page_->OnProgress(std::move(progress));
}

void UsbImagerPageHandler::OnFlashDone() {
  page_->OnFlashComplete();
}

void UsbImagerPageHandler::OnFlashFailed(usb_imager::mojom::FlashError error) {
  page_->OnFlashError(error);
}

void UsbImagerPageHandler::PushDeviceList() {
  device_lister_->List(
      base::BindOnce(&UsbImagerPageHandler::OnDeviceListReady,
                     weak_ptr_factory_.GetWeakPtr()));
}

void UsbImagerPageHandler::OnDeviceListReady(
    std::vector<usb_imager::mojom::RemovableDevicePtr> devices) {
  page_->OnDeviceListChanged(std::move(devices));
}

void UsbImagerPageHandler::FileSelected(const ui::SelectedFileInfo& file,
                                        int index) {
  // Inspect the image off the UI thread; the size lets the renderer reject an
  // image that cannot fit on the target drive before any writing starts, and
  // the partition-table result lets it warn about an unbootable image.
  // select_file_dialog_ stays alive until the reply so PickImage keeps
  // rejecting re-entrant calls while the inspection is in flight.
  base::FilePath path = file.path();
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE},
      base::BindOnce(&InspectImage, path),
      base::BindOnce(&UsbImagerPageHandler::OnImageInspected,
                     weak_ptr_factory_.GetWeakPtr(), path));
}

void UsbImagerPageHandler::OnImageInspected(const base::FilePath& path,
                                            ImageInfo info) {
  if (!pick_image_callback_.is_null()) {
    std::move(pick_image_callback_)
        .Run(path.value(), path.BaseName().value(),
             static_cast<double>(info.size.value_or(0)), info.partition_table);
  }
  select_file_dialog_.reset();
}

void UsbImagerPageHandler::FileSelectionCanceled() {
  if (!pick_image_callback_.is_null()) {
    std::move(pick_image_callback_)
        .Run(std::nullopt, std::nullopt, 0,
             usb_imager::mojom::PartitionTable::kUnknown);
  }
  select_file_dialog_.reset();
}

}  // namespace ash
