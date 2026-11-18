// Copyright 2013 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chromeos/ash/components/dbus/image_burner/fake_image_burner_client.h"

#include <utility>

namespace ash {

FakeImageBurnerClient::FakeImageBurnerClient() = default;

FakeImageBurnerClient::~FakeImageBurnerClient() = default;

void FakeImageBurnerClient::Init(dbus::Bus* bus) {}

void FakeImageBurnerClient::ResetEventHandlers() {
  burn_finished_handler_.Reset();
  burn_progress_update_handler_.Reset();
}

void FakeImageBurnerClient::BurnImage(const std::string& from_path,
                                      const std::string& to_path,
                                      ErrorCallback error_callback) {
  from_path_ = from_path;
  target_path_ = to_path;
}

void FakeImageBurnerClient::CancelBurn(ErrorCallback error_callback) {
  ++cancel_burn_count_;
  // The real daemon stops at the next block boundary and then emits
  // burn_finished; tests drive that with SendFinished().
}

void FakeImageBurnerClient::SetEventHandlers(
    BurnFinishedHandler burn_finished_handler,
    const BurnProgressUpdateHandler& burn_progress_update_handler) {
  burn_finished_handler_ = std::move(burn_finished_handler);
  burn_progress_update_handler_ = burn_progress_update_handler;
}

void FakeImageBurnerClient::SendProgress(int64_t num_bytes_burnt,
                                         int64_t total_size) {
  if (burn_progress_update_handler_) {
    burn_progress_update_handler_.Run(target_path_, num_bytes_burnt,
                                      total_size);
  }
}

void FakeImageBurnerClient::SendFinished(bool success) {
  if (burn_finished_handler_) {
    std::move(burn_finished_handler_)
        .Run(target_path_, success, /*error=*/std::string());
  }
}

}  // namespace ash
