// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_ASH_FYDEOS_VNC_FYDEOS_VNC_SERVICE_H_
#define CHROME_BROWSER_ASH_FYDEOS_VNC_FYDEOS_VNC_SERVICE_H_

#include <memory>

#include "chrome/browser/ash/fydeos/vnc/frame_sink_capture_service.h"
#include "chrome/browser/ash/fydeos/vnc/input_injection_service.h"
#include "chrome/browser/ash/fydeos/vnc/public/mojom/fydeos_vnc.mojom.h"
#include "mojo/public/cpp/bindings/pending_receiver.h"
#include "mojo/public/cpp/bindings/receiver.h"

namespace fydeos::vnc {

// Top-level aggregator. The daemon receives a Remote<FydeosVncService> via
// the BootstrapMojoConnectionForFydeosVnc D-Bus method and uses it to bind
// sub-interfaces. One instance per daemon connection.
class FydeosVncServiceImpl : public ::fydeos::vnc::mojom::FydeosVncService {
 public:
  explicit FydeosVncServiceImpl(
      mojo::PendingReceiver<::fydeos::vnc::mojom::FydeosVncService> receiver);
  FydeosVncServiceImpl(const FydeosVncServiceImpl&) = delete;
  FydeosVncServiceImpl& operator=(const FydeosVncServiceImpl&) = delete;
  ~FydeosVncServiceImpl() override;

  // mojom::FydeosVncService:
  void BindFrameSinkCaptureService(
      mojo::PendingReceiver<::fydeos::vnc::mojom::FrameSinkCaptureService>
          receiver) override;
  void BindInputInjectionService(
      mojo::PendingReceiver<::fydeos::vnc::mojom::InputInjectionService>
          receiver) override;

 private:
  mojo::Receiver<::fydeos::vnc::mojom::FydeosVncService> receiver_;
  std::unique_ptr<FrameSinkCaptureServiceImpl> frame_sink_;
  std::unique_ptr<InputInjectionServiceImpl> input_;
};

}  // namespace fydeos::vnc

#endif  // CHROME_BROWSER_ASH_FYDEOS_VNC_FYDEOS_VNC_SERVICE_H_
