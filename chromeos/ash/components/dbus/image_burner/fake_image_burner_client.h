// Copyright 2013 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROMEOS_ASH_COMPONENTS_DBUS_IMAGE_BURNER_FAKE_IMAGE_BURNER_CLIENT_H_
#define CHROMEOS_ASH_COMPONENTS_DBUS_IMAGE_BURNER_FAKE_IMAGE_BURNER_CLIENT_H_

#include <string>

#include "base/component_export.h"
#include "chromeos/ash/components/dbus/image_burner/image_burner_client.h"

namespace ash {

// A fake implemetation of ImageBurnerClient. This class does nothing.
class COMPONENT_EXPORT(ASH_DBUS_IMAGE_BURNER) FakeImageBurnerClient
    : public ImageBurnerClient {
 public:
  FakeImageBurnerClient();

  FakeImageBurnerClient(const FakeImageBurnerClient&) = delete;
  FakeImageBurnerClient& operator=(const FakeImageBurnerClient&) = delete;

  ~FakeImageBurnerClient() override;

  // ImageBurnerClient overrides
  void Init(dbus::Bus* bus) override;
  void BurnImage(const std::string& from_path,
                 const std::string& to_path,
                 ErrorCallback error_callback) override;
  void CancelBurn(ErrorCallback error_callback) override;
  void SetEventHandlers(
      BurnFinishedHandler burn_finished_handler,
      const BurnProgressUpdateHandler& burn_progress_update_handler) override;
  void ResetEventHandlers() override;

  // Test seams: drive the burn_progress_update / burn_finished signals that the
  // real image burner would emit over D-Bus. SendProgress() may be called any
  // number of times; SendFinished() consumes the (one-shot) finished handler.
  // Both are no-ops if no handler is currently registered (e.g. after a
  // ResetEventHandlers()), which lets tests exercise cancel/idempotency paths.
  void SendProgress(int64_t num_bytes_burnt, int64_t total_size);
  void SendFinished(bool success);

  // The |to_path| from the most recent BurnImage() call.
  const std::string& target_path() const { return target_path_; }
  // The |from_path| (source image) from the most recent BurnImage() call.
  const std::string& from_path() const { return from_path_; }
  // Number of CancelBurn() calls, so a test can assert the daemon was actually
  // asked to stop rather than the client merely detaching its handlers.
  int cancel_burn_count() const { return cancel_burn_count_; }

 private:
  std::string from_path_;
  std::string target_path_;
  int cancel_burn_count_ = 0;
  BurnFinishedHandler burn_finished_handler_;
  BurnProgressUpdateHandler burn_progress_update_handler_;
};

}  // namespace ash

#endif  // CHROMEOS_ASH_COMPONENTS_DBUS_IMAGE_BURNER_FAKE_IMAGE_BURNER_CLIENT_H_
