// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_ASH_USB_IMAGER_FLASH_CONTROLLER_H_
#define CHROME_BROWSER_ASH_USB_IMAGER_FLASH_CONTROLLER_H_

#include <cstdint>
#include <string>

#include "ash/webui/usb_imager_ui/mojom/usb_imager.mojom.h"
#include "base/files/file_path.h"
#include "base/functional/callback.h"
#include "base/memory/weak_ptr.h"
#include "chromeos/ash/components/disks/disk_mount_manager.h"

namespace ash {

// Drives the privileged flash pipeline for a single device:
//   unmount (recursively) -> burn -> progress/done/error.
//
// The picked image is passed straight to the image_burner daemon, which
// auto-detects the format and streams-decompresses .xz/.gz on the fly
// (DecompressingBurnReader). There is no in-browser extraction step: raw and
// compressed images take the identical path here.
//
// Safety / correctness contract:
//   * Only ONE flash may run at a time. Starting while busy is rejected
//     synchronously via ErrorCb(kBurnFailed) without disturbing the in-flight
//     flash (the mojom FlashError enum has no dedicated "busy" value).
//   * Exactly one result is ever delivered. A burn callback arriving after a
//     terminal result is a no-op and never double-fires. This is enforced with
//     both a busy_ guard and a monotonically increasing epoch captured by every
//     bound burn callback. Cancel() is itself idempotent.
//   * A cancelled flash is NOT abandoned. Because the daemon cannot abort a
//     running burn, Cancel() keeps observing it and the eventual burn callback
//     is what produces the kCancelled result — so the result always means the
//     device has actually stopped being written.
//   * The image bytes never transit JS/Mojo; only filesystem paths are used.
//
// All methods run on the UI thread (ImageBurnerClient and DiskMountManager both
// require the UI thread).
class FlashController {
 public:
  using ProgressCb =
      base::RepeatingCallback<void(usb_imager::mojom::ProgressPtr)>;
  using DoneCb = base::OnceCallback<void()>;
  using ErrorCb = base::OnceCallback<void(usb_imager::mojom::FlashError)>;

  FlashController();
  FlashController(const FlashController&) = delete;
  FlashController& operator=(const FlashController&) = delete;
  ~FlashController();

  // Begins flashing |image_path| onto |device_path| (a real /dev/... path that
  // the caller resolved from an opaque device id). |progress_cb| is called
  // repeatedly with stage progress; exactly one of |done_cb| / |error_cb| fires
  // on completion. If a flash is already running this rejects immediately via
  // |error_cb|(kBurnFailed) and leaves the running flash untouched.
  void Start(const base::FilePath& device_path,
             const base::FilePath& image_path,
             ProgressCb progress_cb,
             DoneCb done_cb,
             ErrorCb error_cb);

  // Requests cancellation of an in-progress flash. No-op when idle or already
  // cancelling.
  //
  // If the burn has not reached the daemon yet this takes effect immediately.
  // Once the daemon owns the write there is no way to abort it — the
  // org.chromium.ImageBurner interface exposes only BurnImage — so the flash
  // stays busy and keeps reporting progress until the daemon signals that the
  // write has ended, and only then fires ErrorCb(kCancelled). Callers can rely
  // on that callback meaning "nothing is writing to the device any more",
  // which is what makes it safe to tell the user to unplug it.
  void Cancel();

  // True from Cancel() until the flash actually stops.
  bool is_cancelling() const { return cancel_requested_; }

  bool is_busy() const { return busy_; }

 private:
  // DiskMountManager::UnmountDeviceRecursively completion.
  void OnUnmounted(int epoch, MountError error_code);

  // Starts the burn step using |source_path| (the picked image) as the burn
  // source. The daemon decompresses compressed sources on the fly.
  void StartBurn(int epoch, const base::FilePath& source_path);

  // ImageBurnerClient event handlers.
  void OnBurnProgress(int epoch,
                      const std::string& target_path,
                      int64_t num_bytes_burnt,
                      int64_t total_size);
  void OnBurnFinished(int epoch,
                      const std::string& target_path,
                      bool success,
                      const std::string& error);
  void OnBurnError(int epoch);

  // Terminal helpers. Each first checks busy_, then tears down state (resetting
  // the burner event handlers) BEFORE running the user callback, so a callback
  // that re-enters Start() observes a clean idle controller.
  void FinishWithSuccess();
  void FinishWithError(usb_imager::mojom::FlashError error);

  // The daemon refused to cancel; the burn keeps running to completion.
  void OnCancelBurnFailed();

  // Clears per-flash state and detaches the burner event handlers.
  void ResetState();

  bool busy_ = false;

  // Set by Cancel(). While true the flash is winding down: progress keeps
  // flowing, and whatever the burn reports is surfaced as kCancelled.
  bool cancel_requested_ = false;

  // Incremented on every Start(). Every bound burn/unmount callback captures the
  // epoch active when it was scheduled; a callback whose epoch no longer matches
  // |epoch_| (because of a Cancel + new Start, or a stale terminal) is dropped.
  int epoch_ = 0;

  base::FilePath device_path_;
  // The /dev node (Disk::file_path) the daemon burns to, resolved after unmount.
  // Distinct from device_path_ (the sysfs path used for unmount/lookup).
  base::FilePath burn_target_;
  base::FilePath image_path_;

  ProgressCb progress_cb_;
  DoneCb done_cb_;
  ErrorCb error_cb_;

  base::WeakPtrFactory<FlashController> weak_ptr_factory_{this};
};

}  // namespace ash

#endif  // CHROME_BROWSER_ASH_USB_IMAGER_FLASH_CONTROLLER_H_
