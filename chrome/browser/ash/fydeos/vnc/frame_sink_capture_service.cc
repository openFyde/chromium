// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ash/fydeos/vnc/frame_sink_capture_service.h"

#include "chrome/browser/ash/fydeos/vnc/display_switch_controller.h"

#include <utility>
#include <vector>

#include "ash/shell.h"
#include "base/functional/bind.h"
#include "base/logging.h"
#include "base/memory/weak_ptr.h"
#include "base/task/sequenced_task_runner.h"
#include "base/time/time.h"
#include "components/viz/common/surfaces/video_capture_target.h"
#include "components/viz/host/host_frame_sink_manager.h"
#include "media/base/video_types.h"
#include "media/capture/mojom/video_capture_buffer.mojom.h"
#include "mojo/public/cpp/system/buffer.h"
#include "services/viz/privileged/mojom/compositing/frame_sink_video_capture.mojom.h"
#include "ui/aura/env.h"
#include "ui/aura/window.h"
#include "ui/compositor/compositor.h"
#include "ui/display/display.h"
#include "ui/display/screen.h"
#include "ui/gfx/geometry/rect.h"

namespace fydeos::vnc {

namespace {

// Capture is damage-driven, so these are rate CAPS, not floors. While at
// least one VNC client is viewing we allow full rate. With no viewers the
// capturer is detached entirely (see VizConsumer::MaybeIdleStop): even an
// idling 1 fps stream makes viz attach a CopyOutputRequest to whichever
// frame follows a damage burst, toggling overlay/scanout optimizations off
// and back on around exactly the frames a window switch produces — a state
// flap some display hardware (rk3588 vop2) renders as a visible flash.
// kIdleFrameRate only caps the short probe window between StartCapture and
// the first delivered frame when no client is connected yet.
constexpr int kActiveFrameRate = 30;
constexpr int kIdleFrameRate = 1;
constexpr auto kPixelFormat = media::VideoPixelFormat::PIXEL_FORMAT_ARGB;

}  // namespace

// Internal viz consumer. Owns its `viz::ClientFrameSinkVideoCapturer` and
// the FrameConsumer remote handed in by the daemon. One per display being
// captured.
class FrameSinkCaptureServiceImpl::VizConsumer
    : public viz::mojom::FrameSinkVideoConsumer {
 public:
  VizConsumer(int64_t display_id,
              mojo::PendingRemote<::fydeos::vnc::mojom::FrameConsumer>
                  daemon_consumer,
              base::OnceCallback<void(int64_t)> disconnect_cb,
              bool clients_present)
      : display_id_(display_id),
        disconnect_cb_(std::move(disconnect_cb)),
        clients_present_(clients_present) {
    daemon_consumer_.Bind(std::move(daemon_consumer));
    daemon_consumer_.set_disconnect_handler(base::BindOnce(
        &VizConsumer::OnDaemonDisconnect, base::Unretained(this)));
  }
  VizConsumer(const VizConsumer&) = delete;
  VizConsumer& operator=(const VizConsumer&) = delete;
  ~VizConsumer() override {
    if (capturer_) {
      capturer_->Stop();
    }
  }

  bool Start(int frame_rate) {
    capturer_.emplace(base::BindRepeating(
        &VizConsumer::BindRemoteToViz, base::Unretained(this)));
    capturer_->SetFormat(kPixelFormat);
    capturer_->SetMinCapturePeriod(base::Hertz(frame_rate));
    capturer_->SetMinSizeChangePeriod(base::Seconds(0));
    capturer_->SetAutoThrottlingEnabled(false);

    aura::Window* root =
        ash::Shell::Get()->GetRootWindowForDisplayId(display_id_);
    if (!root) {
      LOG(ERROR) << "fydeos-vnc: no root window for display " << display_id_;
      return false;
    }
    scoped_capture_request_ = root->IsRootWindow()
                                  ? aura::ScopedWindowCaptureRequest()
                                  : root->MakeWindowCapturable();
    const display::Display* display = nullptr;
    if (auto* screen = display::Screen::Get()) {
      for (const auto& d : screen->GetAllDisplays()) {
        if (d.id() == display_id_) {
          display = &d;
          break;
        }
      }
    }
    if (!display) {
      LOG(ERROR) << "fydeos-vnc: display " << display_id_ << " not found";
      return false;
    }
    const gfx::Size size = display->GetSizeInPixel();
    capturer_->SetResolutionConstraints(size, size,
                                         /*use_fixed_aspect_ratio=*/false);
    capturer_->ChangeTarget(
        viz::VideoCaptureTarget(root->GetFrameSinkId(),
                                scoped_capture_request_.GetCaptureId()),
        /*sub_capture_target_version=*/0);
    capturer_->Start(this, viz::mojom::BufferFormatPreference::kDefault);
    return true;
  }

  // viz::mojom::FrameSinkVideoConsumer:
  void OnFrameCaptured(
      media::mojom::VideoBufferHandlePtr data,
      media::mojom::VideoFrameInfoPtr info,
      const gfx::Rect& content_rect,
      mojo::PendingRemote<viz::mojom::FrameSinkVideoConsumerFrameCallbacks>
          callbacks) override {
    mojo::Remote<viz::mojom::FrameSinkVideoConsumerFrameCallbacks>
        viz_done(std::move(callbacks));

    if (!data->is_read_only_shmem_region() || !daemon_consumer_.is_bound()) {
      viz_done->Done();
      return;
    }
    base::ReadOnlySharedMemoryRegion& src_region =
        data->get_read_only_shmem_region();
    base::ReadOnlySharedMemoryMapping src_map = src_region.Map();
    if (!src_map.IsValid()) {
      LOG(WARNING) << "fydeos-vnc: viz shmem map failed";
      viz_done->Done();
      return;
    }

    // Copy the BGRA pixels for |content_rect| out of the viz buffer (whose
    // coded_size may include padding) into a tightly-packed shmem.
    const gfx::Size size = content_rect.size();
    const uint32_t w = static_cast<uint32_t>(size.width());
    const uint32_t h = static_cast<uint32_t>(size.height());
    const uint32_t src_stride =
        static_cast<uint32_t>(info->coded_size.width()) * 4u;
    const uint32_t dst_stride = w * 4u;
    const size_t dst_bytes = static_cast<size_t>(dst_stride) * h;

    mojo::ScopedSharedBufferHandle out_shmem =
        mojo::SharedBufferHandle::Create(dst_bytes);
    if (!out_shmem.is_valid()) {
      viz_done->Done();
      return;
    }
    mojo::ScopedSharedBufferMapping out_map = out_shmem->Map(dst_bytes);
    if (!out_map) {
      viz_done->Done();
      return;
    }
    const uint8_t* src_base = src_map.GetMemoryAs<uint8_t>();
    if (!src_base) {
      viz_done->Done();
      return;
    }
    uint8_t* dst = static_cast<uint8_t*>(out_map.get());
    const uint32_t src_x = static_cast<uint32_t>(content_rect.x());
    const uint32_t src_y = static_cast<uint32_t>(content_rect.y());
    for (uint32_t y = 0; y < h; ++y) {
      memcpy(dst + y * dst_stride,
             src_base + (src_y + y) * src_stride + src_x * 4u, dst_stride);
    }

    // Damage: use viz's capture_update_rect if present, else full content.
    // Translate into content-local coordinates and clip to the content
    // bounds first — an update rect poking outside |content_rect| would
    // otherwise wrap around in the unsigned mojom fields.
    std::vector<::fydeos::vnc::mojom::DamageRectPtr> damage;
    if (info->metadata.capture_update_rect.has_value()) {
      gfx::Rect r = info->metadata.capture_update_rect.value();
      r.Offset(-content_rect.x(), -content_rect.y());
      r.Intersect(gfx::Rect(size));
      if (!r.IsEmpty()) {
        auto d = ::fydeos::vnc::mojom::DamageRect::New();
        d->x = static_cast<uint32_t>(r.x());
        d->y = static_cast<uint32_t>(r.y());
        d->w = static_cast<uint32_t>(r.width());
        d->h = static_cast<uint32_t>(r.height());
        damage.push_back(std::move(d));
      }
    }

    // Record the exact size the daemon's coordinate space now uses, so
    // InputInjectionService can map injected pointer coordinates back to DIP.
    // The frame can be smaller than the display's pixel size (non-native
    // "display size"/zoom downscales the captured surface), and that size is
    // known only here.
    DisplaySwitchController::Get()->SetCapturedFrameSize(display_id_,
                                                         gfx::Size(w, h));

    daemon_consumer_->OnFrameCaptured(
        std::move(out_shmem), dst_bytes, w, h, dst_stride,
        base::TimeTicks::Now().since_origin().InMicroseconds(),
        std::move(damage));
    viz_done->Done();

    // The daemon's FrameSink probe is confirmed by the first frame; from
    // here on an idle (no clients) stream may detach from viz. Posted, not
    // inline: this runs inside the consumer receiver's message dispatch and
    // MaybeIdleStop resets that receiver.
    if (!first_frame_delivered_) {
      first_frame_delivered_ = true;
    }
    if (!clients_present_ && !idle_stop_pending_) {
      idle_stop_pending_ = true;
      base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
          FROM_HERE, base::BindOnce(&VizConsumer::MaybeIdleStop,
                                    weak_factory_.GetWeakPtr()));
    }
  }
  void OnStopped() override {
    // Never reached for intentional idle stops (StopAndResetConsumer drops
    // the consumer first) — this is a real viz-side stop, e.g. the target
    // frame sink went away. Forward so the daemon can fall back to KMS.
    if (daemon_consumer_.is_bound()) {
      daemon_consumer_->OnStopped();
    }
  }
  // Applies the daemon-reported client presence: full rate + (re)attached
  // capturer while clients are viewing; fully detached from viz while idle
  // so a clientless stream costs the compositor nothing. The stream is only
  // detached after its first frame — the daemon's probe needs that frame.
  void SetClientsPresent(bool present) {
    clients_present_ = present;
    if (!capturer_) {
      return;
    }
    if (present) {
      capturer_->SetMinCapturePeriod(base::Hertz(kActiveFrameRate));
      if (idle_stopped_) {
        idle_stopped_ = false;
        capturer_->Start(this, viz::mojom::BufferFormatPreference::kDefault);
        // Damage-driven streams produce nothing on a static screen; ask for
        // one refresh so the new viewer doesn't stare at a stale frame.
        capturer_->RequestRefreshFrame();
        LOG(INFO) << "fydeos-vnc capture resumed (client connected) display="
                  << display_id_;
      }
    } else {
      capturer_->SetMinCapturePeriod(base::Hertz(kIdleFrameRate));
      MaybeIdleStop();
    }
  }

  void OnFrameWithEmptyRegionCapture() override {}
  void OnLog(const std::string& message) override {
    VLOG(2) << "fydeos-vnc viz log: " << message;
  }
  void OnNewCaptureVersion(const media::CaptureVersion&) override {}

 private:
  void MaybeIdleStop() {
    idle_stop_pending_ = false;
    if (clients_present_ || idle_stopped_ || !first_frame_delivered_ ||
        !capturer_) {
      return;
    }
    idle_stopped_ = true;
    // StopAndResetConsumer (not Stop): the viz-side stop must not surface
    // as OnStopped here, or the daemon would treat the healthy idle stream
    // as dead and fall back to KMS capture.
    capturer_->StopAndResetConsumer();
    LOG(INFO) << "fydeos-vnc capture detached (no clients) display="
              << display_id_;
  }

  void BindRemoteToViz(
      mojo::PendingReceiver<viz::mojom::FrameSinkVideoCapturer> r) {
    aura::Env::GetInstance()
        ->context_factory()
        ->GetHostFrameSinkManager()
        ->CreateVideoCapturer(std::move(r));
  }

  void OnDaemonDisconnect() {
    LOG(INFO) << "fydeos-vnc daemon FrameConsumer disconnected display="
              << display_id_;
    if (disconnect_cb_) {
      std::move(disconnect_cb_).Run(display_id_);
    }
  }

  const int64_t display_id_;
  base::OnceCallback<void(int64_t)> disconnect_cb_;
  std::optional<viz::ClientFrameSinkVideoCapturer> capturer_;
  aura::ScopedWindowCaptureRequest scoped_capture_request_;
  mojo::Remote<::fydeos::vnc::mojom::FrameConsumer> daemon_consumer_;
  bool clients_present_ = false;
  bool first_frame_delivered_ = false;
  bool idle_stopped_ = false;
  bool idle_stop_pending_ = false;
  base::WeakPtrFactory<VizConsumer> weak_factory_{this};
};

FrameSinkCaptureServiceImpl::FrameSinkCaptureServiceImpl(
    mojo::PendingReceiver<::fydeos::vnc::mojom::FrameSinkCaptureService>
        receiver)
    : receiver_(this, std::move(receiver)) {}

FrameSinkCaptureServiceImpl::~FrameSinkCaptureServiceImpl() {
  // The aggregator can delete this service with live streams (daemon pipe
  // drop) — no StopCapture/OnConsumerDisconnect fires for those.
  for (const auto& entry : streams_) {
    DisplaySwitchController::Get()->OnCaptureStopped(this, entry.first);
  }
}

std::vector<::fydeos::vnc::mojom::DisplayInfoPtr>
FrameSinkCaptureServiceImpl::BuildDisplayList() const {
  std::vector<::fydeos::vnc::mojom::DisplayInfoPtr> out;
  auto* screen = display::Screen::Get();
  if (screen) {
    const auto primary_id = screen->GetPrimaryDisplay().id();
    for (const auto& d : screen->GetAllDisplays()) {
      auto info = ::fydeos::vnc::mojom::DisplayInfo::New();
      info->id = d.id();
      info->name = d.label();
      const gfx::Size sz = d.GetSizeInPixel();
      info->width = static_cast<uint32_t>(sz.width());
      info->height = static_cast<uint32_t>(sz.height());
      info->is_primary = (d.id() == primary_id);
      out.push_back(std::move(info));
    }
  }
  return out;
}

void FrameSinkCaptureServiceImpl::GetDisplays(GetDisplaysCallback callback) {
  std::move(callback).Run(BuildDisplayList());
}

void FrameSinkCaptureServiceImpl::AddDisplayObserver(
    mojo::PendingRemote<::fydeos::vnc::mojom::DisplayObserver> observer) {
  const auto id = observers_.Add(std::move(observer));
  // Seed the new observer with the current list right away so the daemon
  // never has to pair AddDisplayObserver with a GetDisplays round trip.
  observers_.Get(id)->OnDisplaysChanged(BuildDisplayList());
}

void FrameSinkCaptureServiceImpl::SetVncClientsPresent(bool present) {
  vnc_clients_present_ = present;
  LOG(INFO) << "fydeos-vnc clients_present=" << present << " ("
            << streams_.size() << " streams)";
  for (auto& entry : streams_) {
    entry.second->SetClientsPresent(present);
  }
  DisplaySwitchController::Get()->SetClientsPresent(this, present);
}

void FrameSinkCaptureServiceImpl::PushDisplaysToObservers() {
  if (observers_.empty()) {
    return;
  }
  for (auto& observer : observers_) {
    observer->OnDisplaysChanged(BuildDisplayList());
  }
}

void FrameSinkCaptureServiceImpl::OnDisplayAdded(
    const display::Display& new_display) {
  PushDisplaysToObservers();
}

void FrameSinkCaptureServiceImpl::OnDisplaysRemoved(
    const display::Displays& removed_displays) {
  PushDisplaysToObservers();
}

void FrameSinkCaptureServiceImpl::OnDisplayMetricsChanged(
    const display::Display& display,
    uint32_t changed_metrics) {
  constexpr uint32_t kRelevant = DISPLAY_METRIC_BOUNDS |
                                 DISPLAY_METRIC_ROTATION |
                                 DISPLAY_METRIC_PRIMARY |
                                 DISPLAY_METRIC_DEVICE_SCALE_FACTOR;
  if (changed_metrics & kRelevant) {
    PushDisplaysToObservers();
  }
}

void FrameSinkCaptureServiceImpl::StartCapture(
    int64_t display_id,
    mojo::PendingRemote<::fydeos::vnc::mojom::FrameConsumer> consumer,
    StartCaptureCallback callback) {
  // 0 means "primary".
  int64_t target_id = display_id;
  if (target_id == 0) {
    if (auto* screen = display::Screen::Get()) {
      target_id = screen->GetPrimaryDisplay().id();
    }
  }
  LOG(INFO) << "fydeos-vnc StartCapture display_id=" << display_id
            << " (resolved=" << target_id << ")";
  auto& slot = streams_[target_id];
  slot = std::make_unique<VizConsumer>(
      target_id, std::move(consumer),
      base::BindOnce(&FrameSinkCaptureServiceImpl::OnConsumerDisconnect,
                     base::Unretained(this)),
      vnc_clients_present_);
  if (!slot->Start(vnc_clients_present_ ? kActiveFrameRate
                                        : kIdleFrameRate)) {
    streams_.erase(target_id);
    std::move(callback).Run(
        ::fydeos::vnc::mojom::StartCaptureResult::kDisplayNotFound);
    return;
  }
  DisplaySwitchController::Get()->OnCaptureStarted(this, target_id);
  std::move(callback).Run(::fydeos::vnc::mojom::StartCaptureResult::kOk);
}

void FrameSinkCaptureServiceImpl::StopCapture(int64_t display_id) {
  int64_t target_id = display_id;
  if (target_id == 0) {
    if (auto* screen = display::Screen::Get()) {
      target_id = screen->GetPrimaryDisplay().id();
    }
  }
  DisplaySwitchController::Get()->OnCaptureStopped(this, target_id);
  streams_.erase(target_id);
}

void FrameSinkCaptureServiceImpl::OnConsumerDisconnect(int64_t display_id) {
  DisplaySwitchController::Get()->OnCaptureStopped(this, display_id);
  streams_.erase(display_id);
}

}  // namespace fydeos::vnc
