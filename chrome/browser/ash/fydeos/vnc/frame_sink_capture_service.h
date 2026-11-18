// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_ASH_FYDEOS_VNC_FRAME_SINK_CAPTURE_SERVICE_H_
#define CHROME_BROWSER_ASH_FYDEOS_VNC_FRAME_SINK_CAPTURE_SERVICE_H_

#include <map>
#include <memory>
#include <vector>

#include "chrome/browser/ash/fydeos/vnc/public/mojom/fydeos_vnc.mojom.h"
#include "components/viz/host/client_frame_sink_video_capturer.h"
#include "mojo/public/cpp/bindings/pending_receiver.h"
#include "mojo/public/cpp/bindings/pending_remote.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "mojo/public/cpp/bindings/remote.h"
#include "mojo/public/cpp/bindings/remote_set.h"
#include "services/viz/privileged/mojom/compositing/frame_sink_video_capture.mojom.h"
#include "ui/aura/scoped_window_capture_request.h"
#include "ui/display/display_observer.h"

namespace fydeos::vnc {

// Browser-process implementation of FrameSinkCaptureService.
//
// Per display, owns a viz::ClientFrameSinkVideoCapturer that streams BGRA
// frames; the internal FrameConsumer impl copies pixels into a
// daemon-bound shmem and forwards via the FrameConsumer remote.
class FrameSinkCaptureServiceImpl
    : public ::fydeos::vnc::mojom::FrameSinkCaptureService,
      public display::DisplayObserver {
 public:
  explicit FrameSinkCaptureServiceImpl(
      mojo::PendingReceiver<::fydeos::vnc::mojom::FrameSinkCaptureService>
          receiver);
  FrameSinkCaptureServiceImpl(const FrameSinkCaptureServiceImpl&) = delete;
  FrameSinkCaptureServiceImpl& operator=(const FrameSinkCaptureServiceImpl&) =
      delete;
  ~FrameSinkCaptureServiceImpl() override;

  // mojom::FrameSinkCaptureService:
  void GetDisplays(GetDisplaysCallback callback) override;
  void StartCapture(int64_t display_id,
                    mojo::PendingRemote<::fydeos::vnc::mojom::FrameConsumer>
                        consumer,
                    StartCaptureCallback callback) override;
  void StopCapture(int64_t display_id) override;
  void AddDisplayObserver(
      mojo::PendingRemote<::fydeos::vnc::mojom::DisplayObserver> observer)
      override;
  void SetVncClientsPresent(bool present) override;

  // display::DisplayObserver:
  void OnDisplayAdded(const display::Display& new_display) override;
  void OnDisplaysRemoved(const display::Displays& removed_displays) override;
  void OnDisplayMetricsChanged(const display::Display& display,
                               uint32_t changed_metrics) override;

 private:
  // One viz consumer per active stream. Forwards each viz frame to our
  // daemon-side FrameConsumer via flat OnFrameCaptured params.
  class VizConsumer;

  void OnConsumerDisconnect(int64_t display_id);
  std::vector<::fydeos::vnc::mojom::DisplayInfoPtr> BuildDisplayList() const;
  void PushDisplaysToObservers();

  mojo::Receiver<::fydeos::vnc::mojom::FrameSinkCaptureService> receiver_;
  std::map<int64_t, std::unique_ptr<VizConsumer>> streams_;
  // Daemon-reported; new and existing streams get the idle rate cap while
  // false (see kIdleFrameRate).
  bool vnc_clients_present_ = false;
  mojo::RemoteSet<::fydeos::vnc::mojom::DisplayObserver> observers_;
  display::ScopedDisplayObserver display_observer_{this};
};

}  // namespace fydeos::vnc

#endif  // CHROME_BROWSER_ASH_FYDEOS_VNC_FRAME_SINK_CAPTURE_SERVICE_H_
