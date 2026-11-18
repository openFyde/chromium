// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ash/fydeos/vnc/fydeos_vnc_service.h"

#include <utility>

namespace fydeos::vnc {

FydeosVncServiceImpl::FydeosVncServiceImpl(
    mojo::PendingReceiver<::fydeos::vnc::mojom::FydeosVncService> receiver)
    : receiver_(this, std::move(receiver)) {}

FydeosVncServiceImpl::~FydeosVncServiceImpl() = default;

void FydeosVncServiceImpl::BindFrameSinkCaptureService(
    mojo::PendingReceiver<::fydeos::vnc::mojom::FrameSinkCaptureService>
        receiver) {
  frame_sink_ =
      std::make_unique<FrameSinkCaptureServiceImpl>(std::move(receiver));
}

void FydeosVncServiceImpl::BindInputInjectionService(
    mojo::PendingReceiver<::fydeos::vnc::mojom::InputInjectionService>
        receiver) {
  input_ = std::make_unique<InputInjectionServiceImpl>(std::move(receiver));
}

}  // namespace fydeos::vnc
