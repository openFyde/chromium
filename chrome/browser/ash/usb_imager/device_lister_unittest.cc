// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ash/usb_imager/device_lister.h"

#include <memory>
#include <string>
#include <vector>

#include "ash/webui/usb_imager_ui/mojom/usb_imager.mojom.h"
#include "base/functional/callback_helpers.h"
#include "base/memory/raw_ptr.h"
#include "base/test/bind.h"
#include "base/test/task_environment.h"
#include "base/test/test_future.h"
#include "chromeos/ash/components/disks/disk.h"
#include "chromeos/ash/components/disks/disk_mount_manager.h"
#include "chromeos/ash/components/disks/fake_disk_mount_manager.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace ash {

namespace {

class DeviceListerTest : public testing::Test {
 public:
  DeviceListerTest() = default;

  void SetUp() override {
    fake_manager_ = new disks::FakeDiskMountManager();
    disks::DiskMountManager::InitializeForTesting(fake_manager_);
    lister_ = std::make_unique<DeviceLister>(base::DoNothing());
  }

  void TearDown() override {
    // Destroy the lister first so it can remove itself as an observer while
    // the DiskMountManager is still alive.
    lister_.reset();
    disks::DiskMountManager::Shutdown();
    // fake_manager_ is now deleted by Shutdown(); do not access it.
  }

  // Adds a whole-disk (is_parent, has_media) device. The flash-target filter
  // gates on device_type (USB/SD) and on_boot_device, NOT on_removable_device
  // (USB-SATA bridges report on_removable_device()==false), so those are
  // independent parameters here.
  void AddDisk(const std::string& path,
               DeviceType device_type,
               bool on_boot_device,
               bool on_removable_device,
               const std::string& vendor,
               const std::string& model,
               uint64_t capacity) {
    auto disk = disks::Disk::Builder()
                    .SetDevicePath(path)
                    .SetVendorName(vendor)
                    .SetProductName(model)
                    .SetSizeInBytes(capacity)
                    .SetDeviceType(device_type)
                    .SetIsParent(true)
                    .SetHasMedia(true)
                    .SetOnBootDevice(on_boot_device)
                    .SetOnRemovableDevice(on_removable_device)
                    .Build();
    fake_manager_->AddDiskForTest(std::move(disk));
  }

 protected:
  base::test::TaskEnvironment task_environment_;
  // Raw pointer; ownership is transferred to DiskMountManager via
  // InitializeForTesting. After Shutdown() this pointer is dangling —
  // only access it before TearDown() calls Shutdown().
  raw_ptr<disks::FakeDiskMountManager, DanglingUntriaged> fake_manager_ =
      nullptr;
  std::unique_ptr<DeviceLister> lister_;
};

}  // namespace

// Safety invariant: internal disks must never appear — neither the boot disk
// nor a non-boot internal disk (e.g. an NVMe), which is excluded by bus type
// because it is neither kUSB nor kSD.
TEST_F(DeviceListerTest, NeverListsInternalDisk) {
  AddDisk("/dev/sda", DeviceType::kUnknown, /*on_boot_device=*/true,
          /*on_removable_device=*/false, "Intel", "eMMC", 128'000'000'000);
  AddDisk("/dev/nvme0n1", DeviceType::kUnknown, /*on_boot_device=*/false,
          /*on_removable_device=*/false, "Toshiba", "NVMe", 128'000'000'000);
  base::test::TestFuture<std::vector<usb_imager::mojom::RemovableDevicePtr>>
      future;
  lister_->List(future.GetCallback());
  EXPECT_TRUE(future.Get().empty());
}

// Only USB/SD-bus disks appear; internal disks are excluded.
TEST_F(DeviceListerTest, ListsOnlyUsbOrSdDevices) {
  AddDisk("/dev/sdb", DeviceType::kUSB, /*on_boot_device=*/false,
          /*on_removable_device=*/true, "SanDisk", "Ultra", 32'000'000'000);
  AddDisk("/dev/sda", DeviceType::kUnknown, /*on_boot_device=*/true,
          /*on_removable_device=*/false, "Intel", "eMMC", 128'000'000'000);
  base::test::TestFuture<std::vector<usb_imager::mojom::RemovableDevicePtr>>
      future;
  lister_->List(future.GetCallback());
  const auto& out = future.Get();
  ASSERT_EQ(out.size(), 1u);
  EXPECT_EQ(out[0]->label, "SanDisk Ultra");
  EXPECT_EQ(out[0]->capacity, 32'000'000'000.0);
}

// Regression: a USB-SATA bridge / enclosure drive sits on the USB bus but
// reports on_removable_device()==false (kernel RM=0). It MUST still be listed —
// gating on the removable flag would wrongly hide it.
TEST_F(DeviceListerTest, UsbBridgeListedDespiteNonRemovableFlag) {
  AddDisk("/dev/sdb", DeviceType::kUSB, /*on_boot_device=*/false,
          /*on_removable_device=*/false, "JMicron", "Generic", 60'022'480'896);
  base::test::TestFuture<std::vector<usb_imager::mojom::RemovableDevicePtr>>
      future;
  lister_->List(future.GetCallback());
  const auto& out = future.Get();
  ASSERT_EQ(out.size(), 1u);
  EXPECT_EQ(out[0]->label, "JMicron Generic");
}

// The opaque id returned by List() must resolve back to the real device path.
TEST_F(DeviceListerTest, ResolvePathRoundTrips) {
  AddDisk("/dev/sdb", DeviceType::kUSB, /*on_boot_device=*/false,
          /*on_removable_device=*/true, "SanDisk", "Ultra", 32'000'000'000);
  base::test::TestFuture<std::vector<usb_imager::mojom::RemovableDevicePtr>>
      future;
  lister_->List(future.GetCallback());
  EXPECT_EQ(lister_->ResolvePath(future.Get()[0]->id),
            base::FilePath("/dev/sdb"));
}


// DiskMountManager emits DISK_REMOVED while the departing disk is still in its
// map, erasing it only after the notification returns (disk_mount_manager.cc:
// NotifyDiskStatusUpdate then disks_.erase). Refreshing synchronously would
// therefore re-read the disk that just left and strand it in the UI, because
// nothing refreshes again afterwards. The refresh must be posted.
TEST_F(DeviceListerTest, RemovalRefreshRunsAfterTheDiskEvent) {
  auto disk = disks::Disk::Builder()
                  .SetDevicePath("/dev/sdb")
                  .SetDeviceType(DeviceType::kUSB)
                  .SetIsParent(true)
                  .SetHasMedia(true)
                  .SetOnBootDevice(false)
                  .Build();

  int refreshes = 0;
  DeviceLister lister(base::BindLambdaForTesting([&]() { ++refreshes; }));

  fake_manager_->InvokeDiskEventForTest(disks::DiskMountManager::DISK_REMOVED,
                                        disk.get());
  EXPECT_EQ(refreshes, 0)
      << "refreshing inside the event re-lists the departing disk";

  task_environment_.RunUntilIdle();
  EXPECT_EQ(refreshes, 1);
}

TEST_F(DeviceListerTest, InsertionAlsoRefreshes) {
  auto disk = disks::Disk::Builder()
                  .SetDevicePath("/dev/sdb")
                  .SetDeviceType(DeviceType::kUSB)
                  .SetIsParent(true)
                  .SetHasMedia(true)
                  .SetOnBootDevice(false)
                  .Build();

  int refreshes = 0;
  DeviceLister lister(base::BindLambdaForTesting([&]() { ++refreshes; }));

  fake_manager_->InvokeDiskEventForTest(disks::DiskMountManager::DISK_ADDED,
                                        disk.get());
  task_environment_.RunUntilIdle();
  EXPECT_EQ(refreshes, 1);
}

// The boot disk must not even wake the UI up, let alone appear in it.
TEST_F(DeviceListerTest, BootDiskEventsAreIgnored) {
  auto disk = disks::Disk::Builder()
                  .SetDevicePath("/dev/sda")
                  .SetDeviceType(DeviceType::kUSB)
                  .SetIsParent(true)
                  .SetHasMedia(true)
                  .SetOnBootDevice(true)
                  .Build();

  int refreshes = 0;
  DeviceLister lister(base::BindLambdaForTesting([&]() { ++refreshes; }));

  fake_manager_->InvokeDiskEventForTest(disks::DiskMountManager::DISK_REMOVED,
                                        disk.get());
  task_environment_.RunUntilIdle();
  EXPECT_EQ(refreshes, 0);
}

// A refresh posted by a disk event must not run after the lister is gone.
TEST_F(DeviceListerTest, PendingRefreshIsDroppedWhenTheListerDies) {
  auto disk = disks::Disk::Builder()
                  .SetDevicePath("/dev/sdb")
                  .SetDeviceType(DeviceType::kUSB)
                  .SetIsParent(true)
                  .SetHasMedia(true)
                  .SetOnBootDevice(false)
                  .Build();

  int refreshes = 0;
  {
    DeviceLister lister(base::BindLambdaForTesting([&]() { ++refreshes; }));
    fake_manager_->InvokeDiskEventForTest(disks::DiskMountManager::DISK_REMOVED,
                                          disk.get());
  }
  task_environment_.RunUntilIdle();
  EXPECT_EQ(refreshes, 0);
}


// --- Drive naming -----------------------------------------------------------
//
// cros-disks populates these fields inconsistently, and a row with no name is
// dangerous here: the user picks a drive to erase by reading it.

// Adds a disk with explicit naming fields, then returns the label the UI shows.
std::string LabelFor(disks::FakeDiskMountManager* manager,
                     DeviceLister* lister,
                     const std::string& path,
                     const std::string& vendor,
                     const std::string& product,
                     const std::string& drive_label,
                     const std::string& device_label) {
  manager->AddDiskForTest(disks::Disk::Builder()
                              .SetDevicePath(path)
                              .SetFilePath(path)
                              .SetVendorName(vendor)
                              .SetProductName(product)
                              .SetDriveLabel(drive_label)
                              .SetDeviceLabel(device_label)
                              .SetDeviceType(DeviceType::kUSB)
                              .SetIsParent(true)
                              .SetHasMedia(true)
                              .SetOnBootDevice(false)
                              .Build());
  base::test::TestFuture<std::vector<usb_imager::mojom::RemovableDevicePtr>>
      future;
  lister->List(future.GetCallback());
  return future.Get().empty() ? std::string() : future.Get()[0]->label;
}

TEST_F(DeviceListerTest, PrefersVendorAndProduct) {
  EXPECT_EQ(LabelFor(fake_manager_, lister_.get(), "/dev/sdb", "SanDisk",
                     "Ultra", "RW310X", "MYSTICK"),
            "SanDisk Ultra");
}

TEST_F(DeviceListerTest, UsesWhicheverOfVendorOrProductIsPresent) {
  EXPECT_EQ(LabelFor(fake_manager_, lister_.get(), "/dev/sdb", "", "Ultra", "",
                     ""),
            "Ultra");
}

// The case that shipped broken: real sticks report empty vendor/product and
// carry the model in DriveModel, which rendered a nameless row.
TEST_F(DeviceListerTest, FallsBackToDriveLabelWhenVendorAndProductAreEmpty) {
  EXPECT_EQ(LabelFor(fake_manager_, lister_.get(), "/dev/sdb", "", "", "RW310X",
                     "MYSTICK"),
            "RW310X");
}

TEST_F(DeviceListerTest, FallsBackToVolumeLabel) {
  EXPECT_EQ(
      LabelFor(fake_manager_, lister_.get(), "/dev/sdb", "", "", "", "MYSTICK"),
      "MYSTICK");
}

// Last resort. A drive must never come back unnamed.
TEST_F(DeviceListerTest, FallsBackToTheDeviceNodeName) {
  EXPECT_EQ(LabelFor(fake_manager_, lister_.get(), "/dev/sdb", "", "", "", ""),
            "sdb");
}

}  // namespace ash
