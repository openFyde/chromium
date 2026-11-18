// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ash/fydeos/vnc/display_switch_controller.h"

#include <algorithm>
#include <optional>
#include <vector>

#include "ash/constants/notifier_catalogs.h"
#include "ash/public/cpp/notification_utils.h"
#include "ash/public/cpp/shell_window_ids.h"
#include "ash/shell.h"
#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/logging.h"
#include "chrome/browser/ash/fydeos/vnc/display_switch_view.h"
#include "chrome/browser/browser_process.h"
#include "chrome/grit/generated_resources.h"
#include "chromeos/ash/components/dbus/dbus_thread_manager.h"
#include "components/prefs/pref_service.h"
#include "components/vector_icons/vector_icons.h"
#include "fydeos/prefs/fydeos_pref_names.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/message_center/message_center.h"
#include "ui/message_center/public/cpp/notification.h"
#include "ui/message_center/public/cpp/notification_delegate.h"
#include "ui/message_center/public/cpp/notifier_id.h"
#include "dbus/bus.h"
#include "dbus/message.h"
#include "dbus/object_path.h"
#include "dbus/object_proxy.h"
#include "ui/aura/window.h"
#include "ui/display/screen.h"
#include "ui/views/widget/widget.h"
#include "url/gurl.h"

namespace fydeos::vnc {

namespace {

constexpr base::TimeDelta kHideDebounce = base::Seconds(1);
constexpr int kWorkAreaMarginDip = 16;
constexpr char kNoticeNotificationId[] = "fydeos_vnc_display_switcher";
constexpr char kNoticeNotifierId[] = "fydeos_vnc";

void OnNoticeClicked(std::optional<int> button_index) {
  if (!button_index) {
    return;  // body click: leave the notification alone
  }
  // Single button: "Don't show again".
  if (auto* local_state = g_browser_process->local_state()) {
    local_state->SetBoolean(
        fydeos::prefs::kFydeosVncSwitcherNoticeDismissed, true);
  }
  message_center::MessageCenter::Get()->RemoveNotification(
      kNoticeNotificationId, /*by_user=*/true);
}

std::vector<display::Display> GetSortedDisplays() {
  std::vector<display::Display> displays =
      display::Screen::Get()->GetAllDisplays();
  std::sort(displays.begin(), displays.end(),
            [](const display::Display& a, const display::Display& b) {
              return a.id() < b.id();
            });
  return displays;
}

}  // namespace

// static
DisplaySwitchController* DisplaySwitchController::Get() {
  static base::NoDestructor<DisplaySwitchController> instance;
  return instance.get();
}

DisplaySwitchController::DisplaySwitchController() {
  // The singleton is first constructed from a capture callback, well after
  // SessionManager exists; the null check is defensive for tests.
  if (auto* session_manager = session_manager::SessionManager::Get()) {
    session_observation_.Observe(session_manager);
  }
}

DisplaySwitchController::~DisplaySwitchController() = default;

void DisplaySwitchController::OnSessionStateChanged() {
  Refresh();
}

void DisplaySwitchController::OnCaptureStarted(const void* source,
                                               int64_t display_id) {
  hide_timer_.Stop();
  active_source_ = source;
  captured_display_id_ = display_id;
  Refresh();
}

void DisplaySwitchController::OnCaptureStopped(const void* source,
                                               int64_t display_id) {
  // Ignore stops from connections (or streams) that are not the one
  // currently driving the widget — e.g. an old daemon connection dying
  // after its replacement already started capturing.
  if (source != active_source_ || !captured_display_id_ ||
      *captured_display_id_ != display_id) {
    return;
  }
  // Debounce: during a display switch the daemon stops the old stream and
  // starts the new one moments later; only a stop that STAYS unpaired
  // hides the widget.
  hide_timer_.Start(FROM_HERE, kHideDebounce,
                    base::BindOnce(&DisplaySwitchController::HideNow,
                                   base::Unretained(this)));
}

void DisplaySwitchController::SetCapturedFrameSize(int64_t display_id,
                                                   const gfx::Size& size) {
  if (size.IsEmpty()) {
    return;
  }
  captured_frame_sizes_[display_id] = size;
}

std::optional<gfx::Size> DisplaySwitchController::GetCapturedFrameSize(
    int64_t display_id) const {
  auto it = captured_frame_sizes_.find(display_id);
  if (it == captured_frame_sizes_.end()) {
    return std::nullopt;
  }
  return it->second;
}

void DisplaySwitchController::HideNow() {
  active_source_ = nullptr;
  captured_display_id_.reset();
  clients_present_ = false;
  view_ = nullptr;
  widget_.reset();
  if (auto* message_center = message_center::MessageCenter::Get()) {
    message_center->RemoveNotification(kNoticeNotificationId,
                                       /*by_user=*/false);
  }
}

void DisplaySwitchController::MaybeShowNotice() {
  auto* local_state =
      g_browser_process ? g_browser_process->local_state() : nullptr;
  if (!local_state ||
      local_state->GetBoolean(
          fydeos::prefs::kFydeosVncSwitcherNoticeDismissed)) {
    return;
  }
  auto* message_center = message_center::MessageCenter::Get();
  if (!message_center) {
    return;
  }
  message_center::RichNotificationData rich;
  rich.buttons.emplace_back(l10n_util::GetStringUTF16(
      IDS_FYDEOS_VNC_SWITCHER_NOTICE_DONT_SHOW_AGAIN));
  message_center::NotifierId notifier_id(
      message_center::NotifierType::SYSTEM_COMPONENT, kNoticeNotifierId,
      ash::NotificationCatalogName::kFydeOSVncSwitcher);
  auto notification = ash::CreateSystemNotificationPtr(
      message_center::NOTIFICATION_TYPE_SIMPLE, kNoticeNotificationId,
      l10n_util::GetStringUTF16(IDS_FYDEOS_VNC_SWITCHER_NOTICE_TITLE),
      l10n_util::GetStringUTF16(IDS_FYDEOS_VNC_SWITCHER_NOTICE_MESSAGE),
      l10n_util::GetStringUTF16(IDS_FYDEOS_VNC_NOTICE_DISPLAY_SOURCE),
      GURL(), notifier_id, rich,
      base::MakeRefCounted<message_center::HandleNotificationClickDelegate>(
          base::BindRepeating(&OnNoticeClicked)),
      vector_icons::kDesktopWindowsIcon,
      message_center::SystemNotificationWarningLevel::NORMAL);
  message_center->AddNotification(std::move(notification));
}

void DisplaySwitchController::SetClientsPresent(const void* source,
                                                bool present) {
  // Ignore a stale old connection once a newer one is driving the widget.
  // Presence is sent on the same pipe after StartCapture, so the common
  // orderings all resolve to |source == active_source_| here.
  if (active_source_ && source != active_source_) {
    return;
  }
  if (clients_present_ == present) {
    return;
  }
  clients_present_ = present;
  Refresh();
}

void DisplaySwitchController::Refresh() {
  if (!ash::Shell::HasInstance()) {
    return;
  }
  const bool was_shown = !!widget_;
  // Only inside a user session (or on the lock screen mid-session). The
  // login screen also runs FrameSink capture, but exposing a switch
  // control to a not-yet-logged-in screen is unwanted.
  bool session_ok = false;
  if (auto* session_manager = session_manager::SessionManager::Get()) {
    const session_manager::SessionState state =
        session_manager->session_state();
    session_ok = state == session_manager::SessionState::ACTIVE ||
                 state == session_manager::SessionState::LOCKED;
  }
  const std::vector<display::Display> displays = GetSortedDisplays();
  const bool show = session_ok && clients_present_ &&
                    captured_display_id_.has_value() && displays.size() >= 2;
  if (!show) {
    view_ = nullptr;
    widget_.reset();
    return;
  }

  aura::Window* root =
      ash::Shell::Get()->GetRootWindowForDisplayId(*captured_display_id_);
  if (!root) {
    // Display list and capture state can disagree transiently around
    // hotplug; the daemon will restart capture on primary and call
    // OnCaptureStarted again.
    view_ = nullptr;
    widget_.reset();
    return;
  }

  const bool needs_create =
      !widget_ || widget_->GetNativeWindow()->GetRootWindow() != root;
  if (needs_create) {
    if (view_) {
      view_->CloseMenu();
    }
    view_ = nullptr;
    widget_.reset();

    auto view = std::make_unique<DisplaySwitchView>(
        base::BindRepeating(&DisplaySwitchController::SwitchToDisplay,
                            base::Unretained(this)));
    view_ = view.get();

    views::Widget::InitParams params(
        views::Widget::InitParams::CLIENT_OWNS_WIDGET,
        views::Widget::InitParams::TYPE_WINDOW_FRAMELESS);
    params.opacity = views::Widget::InitParams::WindowOpacity::kTranslucent;
    params.activatable = views::Widget::InitParams::Activatable::kNo;
    params.accept_events = true;
    params.parent = ash::Shell::GetContainer(
        root, ash::kShellWindowId_AccessibilityBubbleContainer);
    params.name = "FydeosVncDisplaySwitcher";
    widget_ = std::make_unique<views::Widget>();
    widget_->Init(std::move(params));
    widget_->SetContentsView(std::move(view));
  }

  view_->CloseMenu();
  view_->SetState(displays, *captured_display_id_);

  if (needs_create) {
    // Default position: bottom-right of the captured display's work area.
    const display::Display* captured = nullptr;
    for (const auto& d : displays) {
      if (d.id() == *captured_display_id_) {
        captured = &d;
        break;
      }
    }
    if (captured) {
      const gfx::Size size = widget_->GetContentsView()->GetPreferredSize();
      const gfx::Rect area = captured->work_area();
      widget_->SetBounds(
          gfx::Rect(area.right() - size.width() - kWorkAreaMarginDip,
                    area.bottom() - size.height() - kWorkAreaMarginDip,
                    size.width(), size.height()));
    }
    widget_->ShowInactive();
  }
  if (!was_shown) {
    // The widget just transitioned hidden → shown; explain it until the
    // user opts out.
    MaybeShowNotice();
  }
}

void DisplaySwitchController::SwitchToDisplay(int64_t display_id) {
  // Fire-and-forget, mirroring fydeos_handler.cc's
  // CallFydeosVncManagerMethod. The daemon's StopCapture/StartCapture
  // round-trip drives the widget afterwards — no optimistic local update,
  // so the indicator never lies about what is actually captured.
  ::dbus::Bus* bus = ::ash::DBusThreadManager::Get()->GetSystemBus();
  if (!bus) {
    LOG(WARNING) << "fydeos-vnc switcher: no system bus";
    return;
  }
  ::dbus::ObjectProxy* proxy = bus->GetObjectProxy(
      "org.fydeos.VncManager", ::dbus::ObjectPath("/org/fydeos/VncManager"));
  ::dbus::MethodCall call("org.fydeos.VncManager", "SetCaptureDisplay");
  ::dbus::MessageWriter writer(&call);
  writer.AppendInt64(display_id);
  proxy->CallMethod(&call, ::dbus::ObjectProxy::TIMEOUT_USE_DEFAULT,
                    base::DoNothing());
}

void DisplaySwitchController::OnDisplayAdded(
    const display::Display& new_display) {
  Refresh();
}

void DisplaySwitchController::OnDisplaysRemoved(
    const display::Displays& removed_displays) {
  Refresh();
}

void DisplaySwitchController::OnDisplayMetricsChanged(
    const display::Display& display,
    uint32_t changed_metrics) {
  constexpr uint32_t kRelevant =
      DISPLAY_METRIC_BOUNDS | DISPLAY_METRIC_WORK_AREA |
      DISPLAY_METRIC_ROTATION | DISPLAY_METRIC_DEVICE_SCALE_FACTOR;
  if (!(changed_metrics & kRelevant) || !widget_ ||
      !captured_display_id_ || display.id() != *captured_display_id_) {
    return;
  }
  // Re-clamp into the (possibly changed) work area.
  gfx::Rect bounds = widget_->GetWindowBoundsInScreen();
  const gfx::Rect area = display.work_area();
  bounds.set_x(std::clamp(bounds.x(), area.x(),
                          std::max(area.x(), area.right() - bounds.width())));
  bounds.set_y(std::clamp(bounds.y(), area.y(),
                          std::max(area.y(),
                                   area.bottom() - bounds.height())));
  widget_->SetBounds(bounds);
}

}  // namespace fydeos::vnc
