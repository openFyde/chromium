// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ash/usb_imager/flash_controller.h"

#include <algorithm>
#include <string>
#include <utility>

#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/logging.h"
#include "chromeos/ash/components/dbus/image_burner/image_burner_client.h"
#include "chromeos/ash/components/disks/disk.h"
#include "chromeos/ash/components/disks/disk_mount_manager.h"

namespace ash {

namespace {

namespace mojom = ::ash::usb_imager::mojom;

// Returns a Progress for |stage| at |percent| (clamped to 0-100).
mojom::ProgressPtr MakeProgress(mojom::Stage stage, int percent) {
  percent = std::clamp(percent, 0, 100);
  return mojom::Progress::New(stage, static_cast<uint8_t>(percent));
}

}  // namespace

FlashController::FlashController() = default;

FlashController::~FlashController() {
  // If a flash is still in flight when we are torn down, detach the burner
  // handlers so no stale callback fires into freed state.
  if (busy_ && ImageBurnerClient::Get()) {
    ImageBurnerClient::Get()->ResetEventHandlers();
  }
}

void FlashController::Start(const base::FilePath& device_path,
                            const base::FilePath& image_path,
                            ProgressCb progress_cb,
                            DoneCb done_cb,
                            ErrorCb error_cb) {
  // One flash at a time. Reject the second start synchronously without touching
  // the in-flight flash. The mojom FlashError enum has no "busy" value, so we
  // surface kBurnFailed (see header contract).
  if (busy_) {
    std::move(error_cb).Run(mojom::FlashError::kBurnFailed);
    return;
  }

  busy_ = true;
  ++epoch_;
  const int epoch = epoch_;
  device_path_ = device_path;
  image_path_ = image_path;
  progress_cb_ = std::move(progress_cb);
  done_cb_ = std::move(done_cb);
  error_cb_ = std::move(error_cb);

  // Step 1: unmount every volume on the target device before we write to it.
  disks::DiskMountManager::GetInstance()->UnmountDeviceRecursively(
      device_path_.value(),
      base::BindOnce(&FlashController::OnUnmounted,
                     weak_ptr_factory_.GetWeakPtr(), epoch));
}

void FlashController::OnUnmounted(int epoch, MountError error_code) {
  // A cancel landing during the unmount finishes the flash outright (nothing is
  // writing yet), so this also guards against starting a burn we just cancelled.
  if (epoch != epoch_ || !busy_ || cancel_requested_) {
    return;  // Stale callback (cancelled or superseded).
  }

  if (error_code != MountError::kSuccess) {
    LOG(ERROR) << "usb-imager: unmount failed, error=" << error_code;
    FinishWithError(mojom::FlashError::kUnmountFailed);
    return;
  }

  // We unmounted by the sysfs device_path, but the image_burner daemon
  // validates its target against ^/dev/... and rejects a sysfs path. Re-resolve
  // the disk to its /dev node (file_path) for the burn — and if it vanished
  // during unmount, surface kDeviceGone (mirrors operation_chromeos.cc).
  const disks::DiskMountManager::Disks& current_disks =
      disks::DiskMountManager::GetInstance()->disks();
  auto it = current_disks.find(device_path_.value());
  if (it == current_disks.end()) {
    LOG(ERROR) << "usb-imager: device disappeared after unmount";
    FinishWithError(mojom::FlashError::kDeviceGone);
    return;
  }
  burn_target_ = base::FilePath(it->get()->file_path());

  // Burn the picked image straight onto the device. The image_burner daemon
  // auto-detects the source format and streams-decompresses .xz/.gz on the fly
  // (DecompressingBurnReader), so there is no on-disk extraction step here:
  // raw and compressed images take the identical path. The daemon rejects an
  // unsupported compressed source (e.g. .zip) rather than mis-burning it.
  StartBurn(epoch, image_path_);
}

void FlashController::StartBurn(int epoch, const base::FilePath& source_path) {
  ImageBurnerClient* burner = ImageBurnerClient::Get();
  burner->SetEventHandlers(
      base::BindOnce(&FlashController::OnBurnFinished,
                     weak_ptr_factory_.GetWeakPtr(), epoch),
      base::BindRepeating(&FlashController::OnBurnProgress,
                          weak_ptr_factory_.GetWeakPtr(), epoch));
  burner->BurnImage(source_path.value(), burn_target_.value(),
                    base::BindOnce(&FlashController::OnBurnError,
                                   weak_ptr_factory_.GetWeakPtr(), epoch));
}

void FlashController::OnBurnProgress(int epoch,
                                     const std::string& target_path,
                                     int64_t num_bytes_burnt,
                                     int64_t total_size) {
  if (epoch != epoch_ || !busy_) {
    return;
  }
  // The daemon reports total = 2 * image_size: the first half is the device
  // write, the second half is the post-write read-back verification. Split at
  // the midpoint and report the matching stage (each phase 0-100%) so the UI can
  // label them "Writing…" / "Verifying…". total_size <= 0 (unknown size) or a
  // degenerate half suppresses the update rather than dividing.
  const int64_t half = total_size / 2;
  if (half <= 0) {
    return;
  }
  mojom::Stage stage;
  int percent;
  if (num_bytes_burnt <= half) {
    stage = mojom::Stage::kWrite;
    percent = static_cast<int>(100 * num_bytes_burnt / half);
  } else {
    stage = mojom::Stage::kVerify;
    percent = static_cast<int>(100 * (num_bytes_burnt - half) / half);
  }
  progress_cb_.Run(MakeProgress(stage, percent));
}

void FlashController::OnBurnFinished(int epoch,
                                     const std::string& target_path,
                                     bool success,
                                     const std::string& error) {
  if (epoch != epoch_ || !busy_) {
    return;  // Stale signal from a flash we already reported on.
  }
  // This is also how a cancelled burn ends: the daemon cannot be told to stop,
  // so its "finished" signal is what tells us the device is no longer being
  // written.
  //
  // Eject once it has stopped touching the device: unmount any volume
  // cros-disks may have auto-mounted so the stick is left in a clean,
  // safely-removable state. Fire-and-forget — an eject failure does not change
  // the outcome. This matters just as much for a cancelled burn, where the
  // whole point is to hand back a drive that is safe to unplug.
  if (success || cancel_requested_) {
    disks::DiskMountManager::GetInstance()->UnmountDeviceRecursively(
        device_path_.value(), base::DoNothing());
  }

  // The user asked to stop; report their intent rather than however the
  // un-abortable burn happened to end.
  if (cancel_requested_) {
    FinishWithError(mojom::FlashError::kCancelled);
    return;
  }
  if (success) {
    FinishWithSuccess();
  } else {
    LOG(ERROR) << "usb-imager: burn failed: " << error;
    FinishWithError(mojom::FlashError::kBurnFailed);
  }
}

void FlashController::OnBurnError(int epoch) {
  if (epoch != epoch_ || !busy_) {
    return;
  }
  FinishWithError(cancel_requested_ ? mojom::FlashError::kCancelled
                                    : mojom::FlashError::kBurnFailed);
}

void FlashController::FinishWithSuccess() {
  if (!busy_) {
    return;
  }
  // Verify is the final phase, so land the bar on a complete verify, then done.
  progress_cb_.Run(MakeProgress(mojom::Stage::kVerify, 100));
  DoneCb done = std::move(done_cb_);
  ResetState();
  if (done) {
    std::move(done).Run();
  }
}

void FlashController::FinishWithError(mojom::FlashError error) {
  if (!busy_) {
    return;
  }
  ErrorCb cb = std::move(error_cb_);
  ResetState();
  if (cb) {
    std::move(cb).Run(error);
  }
}

void FlashController::Cancel() {
  if (!busy_ || cancel_requested_) {
    return;
  }
  cancel_requested_ = true;

  // If the burn has not been handed to the daemon yet, nothing is writing to
  // the device: stop right here and never start it.
  if (burn_target_.empty()) {
    FinishWithError(mojom::FlashError::kCancelled);
    return;
  }

  // Otherwise the write is already running on the device. Ask the daemon to
  // stop it (FydeOS adds CancelBurn to org.chromium.ImageBurner; upstream has
  // no way to abort a burn). Either way we keep observing rather than
  // detaching: the burn_finished signal is what tells us the device is no
  // longer being written, so the result is reported from
  // OnBurnFinished/OnBurnError. If CancelBurn fails the burn simply runs to
  // completion and is still reported as cancelled.
  if (ImageBurnerClient::Get()) {
    ImageBurnerClient::Get()->CancelBurn(
        base::BindOnce(&FlashController::OnCancelBurnFailed,
                       weak_ptr_factory_.GetWeakPtr()));
  }
}

void FlashController::OnCancelBurnFailed() {
  LOG(WARNING) << "usb-imager: image-burner rejected CancelBurn; the burn will "
                  "run to completion";
}

void FlashController::ResetState() {
  // Detach the burner handlers first so any in-flight signal becomes a no-op.
  // NOTE: this only stops US from observing the burn; it ABANDONS, not cancels,
  // any write already running on the device. ImageBurnerClient has no cancel
  // API, so the on-device write may continue to completion in the background.
  if (ImageBurnerClient::Get()) {
    ImageBurnerClient::Get()->ResetEventHandlers();
  }
  busy_ = false;
  cancel_requested_ = false;
  device_path_.clear();
  burn_target_.clear();
  image_path_.clear();
  progress_cb_.Reset();
  done_cb_.Reset();
  error_cb_.Reset();
  // Invalidate any not-yet-run bound callbacks belonging to this flash.
  weak_ptr_factory_.InvalidateWeakPtrs();
}

}  // namespace ash
