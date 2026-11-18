// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ash/usb_imager/flash_controller.h"

#include <memory>
#include <string>
#include <algorithm>
#include <utility>
#include <vector>

#include "base/containers/contains.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/files/scoped_temp_dir.h"
#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/memory/raw_ptr.h"
#include "base/test/bind.h"
#include "base/test/task_environment.h"
#include "base/test/test_future.h"
#include "chromeos/ash/components/dbus/image_burner/fake_image_burner_client.h"
#include "chromeos/ash/components/dbus/image_burner/image_burner_client.h"
#include "chromeos/ash/components/disks/disk.h"
#include "chromeos/ash/components/disks/disk_mount_manager.h"
#include "chromeos/ash/components/disks/fake_disk_mount_manager.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace ash {
namespace {

namespace mojom = ::ash::usb_imager::mojom;

// A FakeDiskMountManager whose UnmountDeviceRecursively actually invokes its
// callback (the upstream fake leaves it a no-op). Records which device paths
// were unmounted and lets a test force a failure.
class TestDiskMountManager : public disks::FakeDiskMountManager {
 public:
  void SetUnmountResult(MountError error) { unmount_result_ = error; }

  bool WasUnmounted(const std::string& device_path) const {
    return base::Contains(unmounted_, device_path);
  }

  int UnmountCount(const std::string& device_path) const {
    return static_cast<int>(
        std::count(unmounted_.begin(), unmounted_.end(), device_path));
  }

  // Makes the next UnmountDeviceRecursively() hold its callback instead of
  // running it, so a test can act while the unmount is still in flight.
  void DeferNextUnmount() { defer_next_ = true; }
  void RunDeferredUnmount() {
    ASSERT_TRUE(deferred_);
    std::move(deferred_).Run(unmount_result_);
  }

  void UnmountDeviceRecursively(
      const std::string& device_path,
      UnmountDeviceRecursivelyCallbackType callback) override {
    unmounted_.push_back(device_path);
    if (defer_next_) {
      defer_next_ = false;
      deferred_ = std::move(callback);
      return;
    }
    std::move(callback).Run(unmount_result_);
  }

 private:
  MountError unmount_result_ = MountError::kSuccess;
  std::vector<std::string> unmounted_;
  bool defer_next_ = false;
  UnmountDeviceRecursivelyCallbackType deferred_;
};

class FlashControllerTest : public testing::Test {
 protected:
  void SetUp() override {
    ImageBurnerClient::InitializeFake();
    fake_burner_ =
        static_cast<FakeImageBurnerClient*>(ImageBurnerClient::Get());

    // InitializeForTesting takes ownership; Shutdown() deletes it.
    disk_mgr_ = new TestDiskMountManager();
    disks::DiskMountManager::InitializeForTesting(disk_mgr_);

    ASSERT_TRUE(temp_dir_.CreateUniqueTempDir());
    // |dev_| is the sysfs device_path (the unmount/lookup key); the burn must
    // target the disk's distinct /dev node (file_path). Registering the disk so
    // the post-unmount lookup in FlashController resolves the burn target.
    dev_ = base::FilePath("/sys/devices/pci/usb/block/sdb");
    burn_node_ = base::FilePath("/dev/sdb");
    disk_mgr_->AddDiskForTest(disks::Disk::Builder()
                                  .SetDevicePath(dev_.value())
                                  .SetFilePath(burn_node_.value())
                                  .SetIsParent(true)
                                  .Build());
    image_ = temp_dir_.GetPath().AppendASCII("os.img");

    ctrl_ = std::make_unique<FlashController>();
    progress_cb_ = base::BindLambdaForTesting(
        [this](mojom::ProgressPtr p) { progress_.push_back(std::move(p)); });
  }

  void TearDown() override {
    ctrl_.reset();
    disks::DiskMountManager::Shutdown();
    fake_burner_ = nullptr;
    ImageBurnerClient::Shutdown();
  }

  void WriteTempFile(const base::FilePath& path, size_t bytes) {
    const std::string data(bytes, '\0');
    ASSERT_TRUE(base::WriteFile(path, data));
  }

  base::test::TaskEnvironment task_environment_;
  base::ScopedTempDir temp_dir_;

  raw_ptr<FakeImageBurnerClient> fake_burner_ = nullptr;
  raw_ptr<TestDiskMountManager> disk_mgr_ = nullptr;

  base::FilePath dev_;        // sysfs device_path (unmount/lookup key)
  base::FilePath burn_node_;  // /dev node the burn must target (file_path)
  base::FilePath image_;

  std::unique_ptr<FlashController> ctrl_;
  std::vector<mojom::ProgressPtr> progress_;
  FlashController::ProgressCb progress_cb_;
  base::test::TestFuture<void> done_;
  base::test::TestFuture<mojom::FlashError> error_;
};

TEST_F(FlashControllerTest, RawImageUnmountsThenBurns) {
  WriteTempFile(image_, /*bytes=*/1024);  // raw .img
  base::test::TestFuture<void> done;
  std::vector<mojom::ProgressPtr> progress;
  ctrl_->Start(
      dev_, image_,
      base::BindLambdaForTesting(
          [&](mojom::ProgressPtr p) { progress.push_back(std::move(p)); }),
      done.GetCallback(), error_.GetCallback());
  // The daemon reports total = 2*image_size: [0,size] is the write, [size,2*size]
  // is the read-back verify. Drive one tick in each half.
  fake_burner_->SendProgress(/*burnt=*/512, /*total=*/2048);   // write, 50%
  fake_burner_->SendProgress(/*burnt=*/1536, /*total=*/2048);  // verify, 50%
  fake_burner_->SendFinished(/*success=*/true);
  EXPECT_TRUE(done.Wait());
  EXPECT_TRUE(disk_mgr_->WasUnmounted(dev_.value()));
  // The daemon must burn to the /dev node (file_path), not the sysfs
  // device_path we unmounted by — otherwise image_burner rejects the target.
  EXPECT_EQ(fake_burner_->target_path(), burn_node_.value());
  // The device is unmounted twice: once before the burn, once as the
  // post-flash eject.
  EXPECT_EQ(disk_mgr_->UnmountCount(dev_.value()), 2);
  ASSERT_FALSE(progress.empty());
  // Verify is the final phase, so the bar lands on kVerify 100%.
  EXPECT_EQ(progress.back()->stage, mojom::Stage::kVerify);
  EXPECT_EQ(progress.back()->percent, 100u);
  // Each phase's mid-tick surfaces the right stage + a 50% value, proving the
  // write/verify split is mapped correctly.
  bool saw_write_50 = false;
  bool saw_verify_50 = false;
  for (const auto& p : progress) {
    if (p->stage == mojom::Stage::kWrite && p->percent == 50u) {
      saw_write_50 = true;
    }
    if (p->stage == mojom::Stage::kVerify && p->percent == 50u) {
      saw_verify_50 = true;
    }
  }
  EXPECT_TRUE(saw_write_50);
  EXPECT_TRUE(saw_verify_50);
  EXPECT_FALSE(ctrl_->is_busy());
}

TEST_F(FlashControllerTest, UnmountFailureReportsError) {
  WriteTempFile(image_, /*bytes=*/1024);
  disk_mgr_->SetUnmountResult(ash::MountError::kInternalError);
  ctrl_->Start(dev_, image_, progress_cb_, done_.GetCallback(),
               error_.GetCallback());
  EXPECT_EQ(error_.Get(), mojom::FlashError::kUnmountFailed);
  EXPECT_FALSE(ctrl_->is_busy());
}

// If the device disappears between unmount and burn (no disk for the path),
// the burn target can't be resolved and we report kDeviceGone, not kBurnFailed.
TEST_F(FlashControllerTest, DeviceGoneAfterUnmountReportsError) {
  WriteTempFile(image_, /*bytes=*/1024);
  // A path with no registered disk: unmount "succeeds" in the fake, but the
  // post-unmount file_path lookup finds nothing.
  ctrl_->Start(base::FilePath("/sys/devices/missing/block/sdz"), image_,
               progress_cb_, done_.GetCallback(), error_.GetCallback());
  EXPECT_EQ(error_.Get(), mojom::FlashError::kDeviceGone);
  EXPECT_FALSE(ctrl_->is_busy());
}

TEST_F(FlashControllerTest, BurnFailureReportsError) {
  WriteTempFile(image_, /*bytes=*/1024);
  ctrl_->Start(dev_, image_, progress_cb_, done_.GetCallback(),
               error_.GetCallback());
  fake_burner_->SendFinished(/*success=*/false);
  EXPECT_EQ(error_.Get(), mojom::FlashError::kBurnFailed);
  EXPECT_FALSE(ctrl_->is_busy());
}

// The image_burner daemon has no cancel method, so a burn already handed to it
// cannot be aborted — it can only be waited out. Cancel() therefore keeps
// observing the burn and only reports kCancelled once the daemon says the write
// has actually stopped, which is the point at which the drive is safe to
// unplug. Reporting "cancelled" earlier would tell the user the write had
// stopped while the device was still being written.
TEST_F(FlashControllerTest, CancelWaitsForTheBurnToActuallyStop) {
  WriteTempFile(image_, /*bytes=*/1024);
  ctrl_->Start(dev_, image_, progress_cb_, done_.GetCallback(),
               error_.GetCallback());
  ASSERT_TRUE(ctrl_->is_busy());

  ctrl_->Cancel();
  // The daemon is actually asked to stop, rather than us merely detaching.
  EXPECT_EQ(fake_burner_->cancel_burn_count(), 1);
  // Still writing: no result yet, and the controller stays busy so a new flash
  // cannot start on top of the one still running on the device.
  EXPECT_FALSE(error_.IsReady());
  EXPECT_FALSE(done_.IsReady());
  EXPECT_TRUE(ctrl_->is_busy());

  fake_burner_->SendFinished(/*success=*/true);
  EXPECT_EQ(error_.Get(), mojom::FlashError::kCancelled);
  EXPECT_FALSE(done_.IsReady());
  EXPECT_FALSE(ctrl_->is_busy());
  // The drive is ejected once the write really stopped: unmounted before the
  // burn and again afterwards.
  EXPECT_EQ(disk_mgr_->UnmountCount(dev_.value()), 2);
}

// Progress must keep flowing after Cancel() so the UI can show that the write
// is still winding down rather than appearing hung.
TEST_F(FlashControllerTest, ProgressStillFlowsWhileStopping) {
  WriteTempFile(image_, /*bytes=*/1024);
  ctrl_->Start(dev_, image_, progress_cb_, done_.GetCallback(),
               error_.GetCallback());
  ctrl_->Cancel();

  progress_.clear();
  fake_burner_->SendProgress(/*burnt=*/512, /*total=*/2048);
  ASSERT_FALSE(progress_.empty());
  EXPECT_EQ(progress_.back()->stage, mojom::Stage::kWrite);
  EXPECT_EQ(progress_.back()->percent, 50u);
}

// A cancelled burn that then fails still reports the user's intent (cancelled),
// not a failure they did not cause.
TEST_F(FlashControllerTest, CancelledBurnThatFailsReportsCancelled) {
  WriteTempFile(image_, /*bytes=*/1024);
  ctrl_->Start(dev_, image_, progress_cb_, done_.GetCallback(),
               error_.GetCallback());
  ctrl_->Cancel();
  fake_burner_->SendFinished(/*success=*/false);
  EXPECT_EQ(error_.Get(), mojom::FlashError::kCancelled);
  EXPECT_FALSE(ctrl_->is_busy());
}

// Cancelling before the burn was handed to the daemon is a true cancel: nothing
// is writing yet, so it takes effect immediately and no burn is started.
TEST_F(FlashControllerTest, CancelBeforeBurnStartsIsImmediate) {
  WriteTempFile(image_, /*bytes=*/1024);
  disk_mgr_->DeferNextUnmount();
  ctrl_->Start(dev_, image_, progress_cb_, done_.GetCallback(),
               error_.GetCallback());
  ctrl_->Cancel();
  EXPECT_EQ(error_.Get(), mojom::FlashError::kCancelled);
  EXPECT_FALSE(ctrl_->is_busy());
  // Nothing was handed to the daemon, so there is nothing to ask it to stop.
  EXPECT_EQ(fake_burner_->cancel_burn_count(), 0);

  // Letting the unmount land afterwards must not start a burn.
  disk_mgr_->RunDeferredUnmount();
  EXPECT_TRUE(fake_burner_->target_path().empty());
  EXPECT_FALSE(done_.IsReady());
}

TEST_F(FlashControllerTest, CancelIsIdempotentAndResultFiresOnce) {
  WriteTempFile(image_, /*bytes=*/1024);
  ctrl_->Start(dev_, image_, progress_cb_, done_.GetCallback(),
               error_.GetCallback());
  ctrl_->Cancel();
  ctrl_->Cancel();
  // The second Cancel() is a no-op: the daemon is asked exactly once.
  EXPECT_EQ(fake_burner_->cancel_burn_count(), 1);
  fake_burner_->SendFinished(/*success=*/true);
  EXPECT_EQ(error_.Get(), mojom::FlashError::kCancelled);

  // Stale signals arriving afterwards must not double-fire a result or crash.
  fake_burner_->SendFinished(/*success=*/true);
  fake_burner_->SendProgress(/*burnt=*/1024, /*total=*/1024);
  EXPECT_FALSE(done_.IsReady());
  EXPECT_FALSE(ctrl_->is_busy());
}

// After a cancelled flash has finished winding down, the controller is idle and
// a fresh flash can start normally.
TEST_F(FlashControllerTest, CanStartAgainAfterACancelledFlashStops) {
  WriteTempFile(image_, /*bytes=*/1024);
  ctrl_->Start(dev_, image_, progress_cb_, base::DoNothing(),
               base::DoNothing());
  ctrl_->Cancel();
  fake_burner_->SendFinished(/*success=*/true);
  ASSERT_FALSE(ctrl_->is_busy());

  base::test::TestFuture<void> done2;
  ctrl_->Start(dev_, image_, progress_cb_, done2.GetCallback(),
               error_.GetCallback());
  EXPECT_TRUE(ctrl_->is_busy());
  fake_burner_->SendFinished(/*success=*/true);
  EXPECT_TRUE(done2.Wait());
}

// While a cancelled burn is still winding down the device is still being
// written, so a new flash must be rejected rather than racing it.
TEST_F(FlashControllerTest, RejectsStartWhileACancelledBurnIsStillStopping) {
  WriteTempFile(image_, /*bytes=*/1024);
  ctrl_->Start(dev_, image_, progress_cb_, base::DoNothing(),
               base::DoNothing());
  ctrl_->Cancel();
  ASSERT_TRUE(ctrl_->is_busy());

  base::test::TestFuture<mojom::FlashError> err2;
  ctrl_->Start(dev_, image_, progress_cb_, base::DoNothing(),
               err2.GetCallback());
  EXPECT_EQ(err2.Get(), mojom::FlashError::kBurnFailed);
}

TEST_F(FlashControllerTest, RejectsConcurrentStart) {
  WriteTempFile(image_, /*bytes=*/1024);
  ctrl_->Start(dev_, image_, progress_cb_, base::DoNothing(),
               base::DoNothing());
  EXPECT_TRUE(ctrl_->is_busy());

  // Second Start must immediately error without corrupting the running flash.
  base::test::TestFuture<mojom::FlashError> err2;
  ctrl_->Start(dev_, image_, progress_cb_, base::DoNothing(),
               err2.GetCallback());
  EXPECT_EQ(err2.Get(), mojom::FlashError::kBurnFailed);

  // The original flash is still alive and can finish normally.
  EXPECT_TRUE(ctrl_->is_busy());
  fake_burner_->SendFinished(/*success=*/true);
  EXPECT_FALSE(ctrl_->is_busy());
}

TEST_F(FlashControllerTest, CompressedImageBurnedDirectly) {
  // Compressed images are no longer extracted in-process: the picked .xz path is
  // passed straight to the image_burner daemon, which streams-decompresses it.
  // FlashController must burn the ORIGINAL file (source == the .xz path), never
  // an extracted temp copy, and must not emit a kUnzip stage.
  base::FilePath xz = temp_dir_.GetPath().AppendASCII("os.img.xz");
  WriteTempFile(xz, /*bytes=*/1024);
  base::test::TestFuture<void> done;
  std::vector<mojom::ProgressPtr> progress;
  ctrl_->Start(
      dev_, xz,
      base::BindLambdaForTesting(
          [&](mojom::ProgressPtr p) { progress.push_back(std::move(p)); }),
      done.GetCallback(), error_.GetCallback());
  EXPECT_TRUE(disk_mgr_->WasUnmounted(dev_.value()));
  // The burn source is the compressed file itself, not an extracted copy.
  EXPECT_EQ(fake_burner_->from_path(), xz.value());
  fake_burner_->SendProgress(/*burnt=*/512, /*total=*/2048);
  fake_burner_->SendFinished(/*success=*/true);
  EXPECT_TRUE(done.Wait());
  // No extraction stage is ever emitted; the daemon handles decompression.
  for (const auto& p : progress) {
    EXPECT_NE(p->stage, mojom::Stage::kUnzip);
  }
  EXPECT_FALSE(ctrl_->is_busy());
}

}  // namespace
}  // namespace ash
