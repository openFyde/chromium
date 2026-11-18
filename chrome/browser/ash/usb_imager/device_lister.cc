// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ash/usb_imager/device_lister.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "base/files/file_path.h"
#include "base/functional/bind.h"
#include "base/location.h"
#include "base/strings/string_number_conversions.h"
#include "base/task/sequenced_task_runner.h"
#include "chromeos/ash/components/disks/disk.h"
#include "chromeos/ash/components/disks/disk_mount_manager.h"

namespace ash {

namespace {

// Returns a stable, opaque identifier for a device path.
// Uses hex-encoding so the result never looks like a /dev/... path.
std::string MakeDeviceId(const std::string& device_path) {
  return base::HexEncode(device_path);
}

// Builds a human-readable label for a drive.
//
// cros-disks fills these fields inconsistently: plenty of USB sticks report an
// empty VendorName and ProductName while carrying the real name in DriveModel
// (a SanDisk RW310X reports vendor="", product="", drive_label="RW310X").
// Relying on vendor+product alone therefore renders a nameless row. Fall
// through the candidates in order of how much they tell the user, and use the
// device node as a last resort so a drive is never unnamed -- an unnamed row
// is dangerous here, since picking the wrong one erases it.
std::string MakeLabel(const disks::Disk& disk) {
  const std::string& vendor = disk.vendor_name();
  const std::string& product = disk.product_name();
  if (!vendor.empty() && !product.empty()) {
    return vendor + " " + product;
  }
  if (!vendor.empty() || !product.empty()) {
    return vendor.empty() ? product : vendor;
  }
  // Manufacturer's model string, e.g. "RW310X".
  if (!disk.drive_label().empty()) {
    return disk.drive_label();
  }
  // Volume label, e.g. "UNTITLED". Weaker, but still recognisable.
  if (!disk.device_label().empty()) {
    return disk.device_label();
  }
  // Last resort: the device node's name, e.g. "sdd".
  return base::FilePath(disk.file_path()).BaseName().value();
}

// True if the disk is on the USB or SD bus (the only buses we expose as flash
// targets). Internal eMMC/SATA/NVMe disks are other device types, so this is
// the load-bearing half of the safety invariant.
bool IsUsbOrSdBus(const disks::Disk& disk) {
  return disk.device_type() == DeviceType::kUSB ||
         disk.device_type() == DeviceType::kSD;
}

// A flashable target is a whole disk (not a partition) with media, on the USB
// or SD bus, that is not the boot device. This mirrors the upstream
// removable_storage_provider_chromeos filter. NOTE: we gate on device *type*,
// not disk->on_removable_device(): USB-SATA bridge / enclosure drives report
// on_removable_device()==false (kernel RM=0) even though they sit on the USB
// bus, so the removable flag would wrongly hide them. Internal eMMC/NVMe are
// neither kUSB nor kSD, so they remain excluded.
bool IsFlashableTarget(const disks::Disk& disk) {
  return disk.is_parent() && !disk.on_boot_device() && disk.has_media() &&
         IsUsbOrSdBus(disk);
}

}  // namespace

DeviceLister::DeviceLister(base::RepeatingClosure on_changed)
    : on_changed_(std::move(on_changed)) {
  disks::DiskMountManager::GetInstance()->AddObserver(this);
}

DeviceLister::~DeviceLister() {
  disks::DiskMountManager::GetInstance()->RemoveObserver(this);
}

void DeviceLister::List(DeviceListCallback callback) {
  id_to_path_.clear();
  std::vector<usb_imager::mojom::RemovableDevicePtr> devices;

  const disks::DiskMountManager::Disks& disks =
      disks::DiskMountManager::GetInstance()->disks();

  for (const auto& disk : disks) {
    // Safety invariant: only whole USB/SD disks with media, never the boot
    // disk. See IsFlashableTarget — internal eMMC/NVMe are excluded by bus type.
    if (!IsFlashableTarget(*disk)) {
      continue;
    }

    const std::string id = MakeDeviceId(disk->device_path());
    id_to_path_[id] = base::FilePath(disk->device_path());

    auto device = usb_imager::mojom::RemovableDevice::New();
    device->id = id;
    device->label = MakeLabel(*disk);
    device->capacity = static_cast<double>(disk->total_size_in_bytes());
    devices.push_back(std::move(device));
  }

  std::move(callback).Run(std::move(devices));
}

std::optional<base::FilePath> DeviceLister::ResolvePath(const std::string& id) {
  auto it = id_to_path_.find(id);
  if (it == id_to_path_.end()) {
    return std::nullopt;
  }
  return it->second;
}

void DeviceLister::OnAutoMountableDiskEvent(
    disks::DiskMountManager::DiskEvent event,
    const disks::Disk& disk) {
  // Refresh the list when a USB/SD (non-boot) device is added or removed. This
  // is intentionally looser than IsFlashableTarget (no is_parent/has_media
  // check): a DISK_REMOVED event reports no media, but we still need to refresh
  // so the departed device leaves the UI. The authoritative filtering happens
  // in List(), so a spurious refresh here is harmless.
  if (disk.on_boot_device() || !IsUsbOrSdBus(disk)) {
    return;
  }
  if (event != disks::DiskMountManager::DISK_ADDED &&
      event != disks::DiskMountManager::DISK_REMOVED) {
    return;
  }
  // Refresh after this callback returns, not inside it. DiskMountManager emits
  // DISK_REMOVED *before* erasing the disk from its map
  // (disk_mount_manager.cc: NotifyDiskStatusUpdate then disks_.erase), so
  // re-listing synchronously would read the departing disk back and leave it
  // on screen for good -- nothing else refreshes afterwards.
  base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE, base::BindOnce(&DeviceLister::NotifyChanged,
                                weak_ptr_factory_.GetWeakPtr()));
}

void DeviceLister::NotifyChanged() {
  on_changed_.Run();
}

}  // namespace ash
