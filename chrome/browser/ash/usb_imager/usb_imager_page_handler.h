// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_ASH_USB_IMAGER_USB_IMAGER_PAGE_HANDLER_H_
#define CHROME_BROWSER_ASH_USB_IMAGER_USB_IMAGER_PAGE_HANDLER_H_

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "ash/webui/usb_imager_ui/mojom/usb_imager.mojom.h"
#include "base/files/file_path.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/scoped_refptr.h"
#include "base/memory/weak_ptr.h"
#include "chrome/browser/ash/usb_imager/device_lister.h"
#include "chrome/browser/ash/usb_imager/flash_controller.h"
#include "chrome/browser/ash/usb_imager/image_inspector.h"
#include "mojo/public/cpp/bindings/pending_receiver.h"
#include "mojo/public/cpp/bindings/pending_remote.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "mojo/public/cpp/bindings/remote.h"
#include "ui/shell_dialogs/select_file_dialog.h"

namespace content {
class WebContents;
}  // namespace content

namespace ash {

class UsbImagerPageHandler : public usb_imager::mojom::PageHandler,
                             public ui::SelectFileDialog::Listener {
 public:
  UsbImagerPageHandler(
      mojo::PendingReceiver<usb_imager::mojom::PageHandler> receiver,
      mojo::PendingRemote<usb_imager::mojom::Page> page,
      content::WebContents* web_contents);
  UsbImagerPageHandler(const UsbImagerPageHandler&) = delete;
  UsbImagerPageHandler& operator=(const UsbImagerPageHandler&) = delete;
  ~UsbImagerPageHandler() override;

  // usb_imager::mojom::PageHandler:
  void ListDevices(ListDevicesCallback callback) override;
  void PickImage(PickImageCallback callback) override;
  void StartFlash(const std::string& device_id,
                  const std::string& image_path) override;
  void CancelFlash() override;

 private:
  // Called by DeviceLister when a removable device is added or removed.
  // Re-enumerates the device list and pushes it to the renderer via Page.
  void PushDeviceList();

  // Receives the re-enumerated list from DeviceLister and forwards it.
  void OnDeviceListReady(
      std::vector<usb_imager::mojom::RemovableDevicePtr> devices);

  // FlashController result forwarders -> Page (renderer push).
  void OnFlashProgress(usb_imager::mojom::ProgressPtr progress);
  void OnFlashDone();
  void OnFlashFailed(usb_imager::mojom::FlashError error);

  // ui::SelectFileDialog::Listener:
  void FileSelected(const ui::SelectedFileInfo& file, int index) override;
  void FileSelectionCanceled() override;

  // Replies to the pending PickImage with |path|, its size (0 when the file
  // could not be stat'ed) and partition-table result, then releases the
  // picker.
  void OnImageInspected(const base::FilePath& path, ImageInfo info);

  mojo::Receiver<usb_imager::mojom::PageHandler> receiver_;
  mojo::Remote<usb_imager::mojom::Page> page_;

  // The WebContents that owns this handler's UI; used to parent the file
  // picker dialog and to create a ChromeSelectFilePolicy.
  raw_ptr<content::WebContents> web_contents_;

  // Constructed in the constructor body (after weak_ptr_factory_ exists) so
  // that the on_changed callback can safely hold a WeakPtr.
  // Declared before weak_ptr_factory_ so it is destroyed after
  // weak_ptr_factory_ is invalidated, which is the safe ordering.
  std::unique_ptr<DeviceLister> device_lister_;

  // Drives the privileged unmount->burn pipeline. One flash at a time; rejects
  // concurrent StartFlash via is_busy().
  FlashController flash_controller_;

  // Active file picker dialog, if any. Held alive until the selection or
  // cancellation callback fires, then reset.
  scoped_refptr<ui::SelectFileDialog> select_file_dialog_;

  // Pending PickImage callback. Set when a picker is open, cleared on
  // FileSelected / FileSelectionCanceled.
  PickImageCallback pick_image_callback_;

  // Must be the last member so it is destroyed (and WeakPtrs invalidated)
  // before any other member.
  base::WeakPtrFactory<UsbImagerPageHandler> weak_ptr_factory_{this};
};

}  // namespace ash

#endif  // CHROME_BROWSER_ASH_USB_IMAGER_USB_IMAGER_PAGE_HANDLER_H_
