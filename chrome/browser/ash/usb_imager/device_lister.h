// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_ASH_USB_IMAGER_DEVICE_LISTER_H_
#define CHROME_BROWSER_ASH_USB_IMAGER_DEVICE_LISTER_H_

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "ash/webui/usb_imager_ui/mojom/usb_imager.mojom.h"
#include "base/files/file_path.h"
#include "base/functional/callback.h"
#include "base/memory/weak_ptr.h"
#include "chromeos/ash/components/disks/disk_mount_manager.h"

namespace ash {

// Lists removable (non-boot) block devices and notifies when the set changes.
//
// Safety invariant: only devices with on_removable_device() == true and
// on_boot_device() == false ever appear in the list returned by List().
// The internal disk (boot device) is therefore excluded unconditionally.
//
// The opaque |id| field in each RemovableDevice is a hex encoding of the
// device path; callers use ResolvePath() to recover the real /dev/... path.
// The UI never constructs its own /dev/... strings.
class DeviceLister : public disks::DiskMountManager::Observer {
 public:
  using DeviceListCallback = base::OnceCallback<void(
      std::vector<usb_imager::mojom::RemovableDevicePtr>)>;

  // |on_changed| is invoked on the calling sequence whenever a removable
  // device is added or removed.
  explicit DeviceLister(base::RepeatingClosure on_changed);

  DeviceLister(const DeviceLister&) = delete;
  DeviceLister& operator=(const DeviceLister&) = delete;

  ~DeviceLister() override;

  // Enumerates all removable (non-boot) devices and invokes |callback|
  // synchronously. Also refreshes the internal id→path map so that
  // ResolvePath() is up to date.
  void List(DeviceListCallback callback);

  // Returns the real device path (e.g. /dev/sdb) for an opaque |id|
  // previously returned by List(), or std::nullopt if the id is unknown.
  std::optional<base::FilePath> ResolvePath(const std::string& id);

 private:
  // disks::DiskMountManager::Observer:
  void OnAutoMountableDiskEvent(disks::DiskMountManager::DiskEvent event,
                                const disks::Disk& disk) override;

  // Runs |on_changed_|. Posted rather than called from the disk event, because
  // DiskMountManager still holds the departing disk while it notifies.
  void NotifyChanged();

  base::RepeatingClosure on_changed_;

  // Maps opaque id → real device file path (e.g. /dev/sdb).
  std::map<std::string, base::FilePath> id_to_path_;

  // Must be last: invalidates posted refreshes before other members die.
  base::WeakPtrFactory<DeviceLister> weak_ptr_factory_{this};
};

}  // namespace ash

#endif  // CHROME_BROWSER_ASH_USB_IMAGER_DEVICE_LISTER_H_
