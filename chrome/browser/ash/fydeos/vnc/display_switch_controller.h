// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_ASH_FYDEOS_VNC_DISPLAY_SWITCH_CONTROLLER_H_
#define CHROME_BROWSER_ASH_FYDEOS_VNC_DISPLAY_SWITCH_CONTROLLER_H_

#include <memory>
#include <optional>

#include "base/containers/flat_map.h"
#include "base/memory/raw_ptr.h"
#include "base/no_destructor.h"
#include "base/scoped_observation.h"
#include "base/timer/timer.h"
#include "components/session_manager/core/session_manager.h"
#include "components/session_manager/core/session_manager_observer.h"
#include "ui/display/display_observer.h"
#include "ui/gfx/geometry/size.h"

namespace views {
class Widget;
}

namespace fydeos::vnc {

class DisplaySwitchView;

// Owns the floating "switch captured display" widget. Shown on the
// currently captured display while the VNC daemon is FrameSink-capturing
// AND at least two displays are connected; hidden otherwise. The widget is
// composited into the captured frame, so every VNC client sees it and can
// operate it through injected input — client-independent by design.
//
// UI-thread singleton, deliberately independent of the per-connection
// FrameSinkCaptureServiceImpl instances (which are self-owned and die with
// their mojo pipe). Capture services report start/stop with `this` as an
// opaque source token so a stale stop from a dying old connection cannot
// hide the widget a new connection just showed.
class DisplaySwitchController
    : public display::DisplayObserver,
      public session_manager::SessionManagerObserver {
 public:
  static DisplaySwitchController* Get();

  DisplaySwitchController(const DisplaySwitchController&) = delete;
  DisplaySwitchController& operator=(const DisplaySwitchController&) = delete;

  // |source| is an opaque identity token (never dereferenced).
  // |display_id| is the RESOLVED captured display id (not 0).
  void OnCaptureStarted(const void* source, int64_t display_id);
  void OnCaptureStopped(const void* source, int64_t display_id);
  // Daemon-reported: whether at least one VNC client is viewing. The
  // widget is only shown while true.
  void SetClientsPresent(const void* source, bool present);

  // Whether the daemon currently reports >=1 connected VNC client (on the
  // connection driving capture). Consumed by the end-of-OOBE VNC setup
  // screen to decide whether to prompt the user.
  bool vnc_clients_present() const { return clients_present_; }

  // The exact pixel size of the last frame the capture service produced for
  // |display_id| — i.e. the coordinate space the daemon's injected pointer
  // events are expressed in. This is NOT derivable from any display property
  // or the compositor size: at a non-native "display size"/zoom the viz
  // capturer emits a downscaled frame (e.g. 1000x1600 for a 1600x2560
  // display), and only the capture pipeline knows the actual size. Recorded
  // per frame by FrameSinkCaptureServiceImpl; read by InputInjectionService
  // to map frame px -> DIP. Empty until the first frame of a stream.
  void SetCapturedFrameSize(int64_t display_id, const gfx::Size& size);
  std::optional<gfx::Size> GetCapturedFrameSize(int64_t display_id) const;

  // display::DisplayObserver:
  void OnDisplayAdded(const display::Display& new_display) override;
  void OnDisplaysRemoved(const display::Displays& removed_displays) override;
  void OnDisplayMetricsChanged(const display::Display& display,
                               uint32_t changed_metrics) override;

  // session_manager::SessionManagerObserver:
  void OnSessionStateChanged() override;

 private:
  friend class base::NoDestructor<DisplaySwitchController>;
  DisplaySwitchController();
  ~DisplaySwitchController() override;

  // Re-evaluates visibility / placement / view state from current facts.
  void Refresh();
  void HideNow();
  void SwitchToDisplay(int64_t display_id);
  // One-time explainer notification ("what is this floating button"),
  // shown whenever the widget appears until the user clicks its
  // "Don't show again" button (persisted in local state).
  void MaybeShowNotice();

  const void* active_source_ = nullptr;
  std::optional<int64_t> captured_display_id_;
  bool clients_present_ = false;
  // display_id -> last produced capture frame size (see SetCapturedFrameSize).
  base::flat_map<int64_t, gfx::Size> captured_frame_sizes_;
  // Debounces the daemon's StopCapture(old) → StartCapture(new) sequence
  // during a display switch so the widget repositions instead of
  // flickering through destroy/recreate.
  base::OneShotTimer hide_timer_;

  std::unique_ptr<views::Widget> widget_;
  raw_ptr<DisplaySwitchView> view_ = nullptr;

  display::ScopedDisplayObserver display_observer_{this};
  base::ScopedObservation<session_manager::SessionManager,
                          session_manager::SessionManagerObserver>
      session_observation_{this};
};

}  // namespace fydeos::vnc

#endif  // CHROME_BROWSER_ASH_FYDEOS_VNC_DISPLAY_SWITCH_CONTROLLER_H_
