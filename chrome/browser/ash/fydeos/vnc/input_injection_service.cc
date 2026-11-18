// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ash/fydeos/vnc/input_injection_service.h"

#include <optional>
#include <utility>

#include "ash/shell.h"
#include "base/functional/bind.h"
#include "base/logging.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/sequenced_task_runner.h"
#include "chrome/browser/ash/fydeos/vnc/display_switch_controller.h"
#include "content/public/browser/browser_thread.h"
#include "ui/base/clipboard/clipboard.h"
#include "ui/base/clipboard/clipboard_buffer.h"
#include "ui/base/clipboard/clipboard_monitor.h"
#include "ui/aura/window.h"
#include "ui/aura/window_tree_host.h"
#include "ui/base/ime/input_method.h"
#include "ui/base/ime/text_input_client.h"
#include "ui/base/ime/text_input_type.h"
#include "ui/compositor/compositor.h"
#include "ui/display/manager/display_manager.h"
#include "ui/display/screen.h"
#include "ui/events/event_constants.h"
#include "ui/events/keycodes/dom/dom_code.h"
#include "ui/events/keycodes/dom/keycode_converter.h"
#include "ui/gfx/geometry/point_f.h"
#include "ui/gfx/geometry/vector2d_f.h"
#include "ui/ozone/public/ozone_platform.h"
#include "ui/wm/public/activation_client.h"

namespace fydeos::vnc {

namespace {

// RFB button-mask bit layout (mirror of the daemon's InputSink contract).
constexpr uint8_t kBtnLeftBit = 1 << 0;
constexpr uint8_t kBtnMiddleBit = 1 << 1;
constexpr uint8_t kBtnRightBit = 1 << 2;

}  // namespace

InputInjectionServiceImpl::InputInjectionServiceImpl(
    mojo::PendingReceiver<::fydeos::vnc::mojom::InputInjectionService>
        receiver)
    : receiver_(this, std::move(receiver)) {
  if (auto* op = ui::OzonePlatform::GetInstance()) {
    injector_ = op->CreateSystemInputInjector();
  }
  if (!injector_) {
    LOG(WARNING) << "fydeos-vnc: no SystemInputInjector available; pointer "
                    "events will be dropped";
  }
}

InputInjectionServiceImpl::~InputInjectionServiceImpl() {
  if (clipboard_monitor_registered_) {
    ui::ClipboardMonitor::GetInstance()->RemoveObserver(this);
  }
}

void InputInjectionServiceImpl::InjectKey(uint32_t evdev_code, bool down) {
  if (!injector_) {
    return;
  }
  // Convert Linux evdev code → ui::DomCode via the KeycodeConverter table.
  // |evdev_code| follows <linux/input-event-codes.h>; the daemon's
  // KeysymMap (libxkbcommon) maps RFB X11 keysyms to these codes before
  // sending. SystemInputInjector then maps DomCode → ui::DomKey using the
  // currently active Ash keyboard layout, so layout/IME selection in
  // chrome://os-settings is honored automatically.
  ui::DomCode dom_code =
      ui::KeycodeConverter::EvdevCodeToDomCode(evdev_code);
  if (dom_code == ui::DomCode::NONE) {
    VLOG(1) << "fydeos-vnc InjectKey unknown evdev=" << evdev_code;
    return;
  }
  injector_->InjectKeyEvent(dom_code, down, /*suppress_auto_repeat=*/false);
}

void InputInjectionServiceImpl::InjectPointer(int32_t x,
                                              int32_t y,
                                              uint8_t button_mask,
                                              int8_t wheel_delta,
                                              int64_t display_id) {
  if (!injector_) {
    return;
  }
  // |x|,|y| are pixels in the captured-frame space — the display's
  // compositor render surface, which viz FrameSink capture delivers verbatim.
  // SystemInputInjector wants global native-pixel scanout coordinates
  // (DrmCursor subtracts the display's bounds_in_native origin again). Two
  // corrections are needed to bridge the spaces:
  //
  //  1. Scale: frame px per DIP is |frame_size / DIP|, which is NOT the device
  //     scale factor in general. At a non-native "display size"/zoom the viz
  //     capturer emits a downscaled frame (e.g. 1000x1600 for a 1600x2560
  //     portrait display), so we scale by the actual produced frame size,
  //     which the capture service records per display.
  //  2. Rotation: a rotated display (portrait-native tablet running a
  //     landscape UI, or a user-set orientation) maps DIP → native scanout
  //     through the host root transform.
  //
  // So: frame px → DIP (× DIP/frame_size) → host root transform
  // (rotation ∘ dsf) → display-local native px. Both corrections collapse to
  // identity on an unrotated 1:1 display, leaving prior behavior unchanged.
  gfx::PointF global(x, y);
  if (ash::Shell::HasInstance()) {
    auto* dm = ash::Shell::Get()->display_manager();
    int64_t target_id = display_id;
    if (target_id == 0) {
      if (auto* screen = display::Screen::Get()) {
        target_id = screen->GetPrimaryDisplay().id();
      }
    }
    // GetDisplayInfo() CHECK-crashes on unknown ids; a stale id from the
    // daemon (display just unplugged) must degrade to primary behavior.
    if (target_id != 0 && dm->IsActiveDisplayId(target_id)) {
      if (aura::Window* root =
              ash::Shell::Get()->GetRootWindowForDisplayId(target_id)) {
        if (aura::WindowTreeHost* host = root->GetHost()) {
          display::Display disp;
          display::Screen::Get()->GetDisplayWithDisplayId(target_id, &disp);
          // Frame size = the exact size the capture pipeline produced, which
          // the daemon's coordinates are relative to. It is not the compositor
          // size nor any display property: at a non-native display zoom the
          // captured surface is downscaled (e.g. 1000x1600 for a 1600x2560
          // portrait display), so only the capture service knows it. Fall back
          // to the compositor size before the first frame is recorded.
          gfx::Size frame =
              DisplaySwitchController::Get()
                  ->GetCapturedFrameSize(target_id)
                  .value_or(host->compositor()->size());
          const gfx::Size dip = disp.size();
          if (frame.width() > 0 && frame.height() > 0 && dip.width() > 0 &&
              dip.height() > 0) {
            const gfx::PointF in_dip(
                x * static_cast<float>(dip.width()) / frame.width(),
                y * static_cast<float>(dip.height()) / frame.height());
            global = host->GetRootTransform().MapPoint(in_dip);
          }
        }
      }
      global += gfx::Vector2dF(dm->GetDisplayInfo(target_id)
                                   .bounds_in_native()
                                   .OffsetFromOrigin());
    }
  }
  injector_->MoveCursorTo(global);

  // Button edges.
  const uint8_t changed = button_mask ^ last_button_mask_;
  auto edge = [&](uint8_t bit, ui::EventFlags flag) {
    if (changed & bit) {
      injector_->InjectMouseButton(flag, (button_mask & bit) != 0);
    }
  };
  edge(kBtnLeftBit, ui::EF_LEFT_MOUSE_BUTTON);
  edge(kBtnMiddleBit, ui::EF_MIDDLE_MOUSE_BUTTON);
  edge(kBtnRightBit, ui::EF_RIGHT_MOUSE_BUTTON);
  last_button_mask_ = button_mask;

  if (wheel_delta != 0) {
    // SystemInputInjector wheel units are physical pixels; treat each daemon
    // tick as 120 px (one notch).
    injector_->InjectMouseWheel(0, wheel_delta * 120);
  }
}

namespace {

// Runs on the UI thread. Routes UTF-8 text into the focused text input
// via the same path IME uses to commit composition. Drops silently
// when no editable field is focused.
void DoInsertTextOnUi(std::string utf8) {
  DCHECK_CURRENTLY_ON(content::BrowserThread::UI);
  ash::Shell* shell = ash::Shell::Get();
  if (!shell) {
    return;
  }
  aura::Window* root = shell->GetPrimaryRootWindow();
  if (!root) {
    return;
  }
  auto* activation = wm::GetActivationClient(root);
  aura::Window* active = activation ? activation->GetActiveWindow() : nullptr;
  if (!active) {
    VLOG(1) << "fydeos-vnc InjectText: no active window";
    return;
  }
  aura::WindowTreeHost* host = active->GetHost();
  ui::InputMethod* im = host ? host->GetInputMethod() : nullptr;
  ui::TextInputClient* client = im ? im->GetTextInputClient() : nullptr;
  if (!client) {
    VLOG(1) << "fydeos-vnc InjectText: no focused TextInputClient";
    return;
  }
  // Crucial: a DummyTextInputClient (or a real one in unfocused state)
  // reports TEXT_INPUT_TYPE_NONE. Calling InsertText() on it can crash
  // — guard explicitly.
  if (client->GetTextInputType() == ui::TEXT_INPUT_TYPE_NONE) {
    VLOG(1) << "fydeos-vnc InjectText: input type is NONE";
    return;
  }
  std::u16string text;
  if (!base::UTF8ToUTF16(utf8.data(), utf8.size(), &text)) {
    VLOG(1) << "fydeos-vnc InjectText: invalid UTF-8";
    return;
  }
  client->InsertText(
      text,
      ui::TextInputClient::InsertTextCursorBehavior::kMoveCursorAfterText);
}

}  // namespace

void InputInjectionServiceImpl::InjectText(const std::string& utf8) {
  // The Mojo receiver may dispatch this on a thread other than UI.
  // ash::Shell + InputMethod + TextInputClient all require UI thread,
  // so always hop. PostTask is cheap; the bottleneck would be the IME
  // insertion itself.
  content::GetUIThreadTaskRunner({})->PostTask(
      FROM_HERE, base::BindOnce(&DoInsertTextOnUi, utf8));
}

void InputInjectionServiceImpl::AddClipboardObserver(
    mojo::PendingRemote<::fydeos::vnc::mojom::ClipboardObserver> observer) {
  clipboard_observers_.Add(std::move(observer));
  if (!clipboard_monitor_registered_) {
    // This object is created on the UI thread (D-Bus bootstrap), which
    // is also where clipboard change notifications fire.
    ui::ClipboardMonitor::GetInstance()->AddObserver(this);
    clipboard_monitor_registered_ = true;
  }
  // Seed the fresh observer with the current clipboard content so a
  // viewer connecting after a copy still receives the text. The dedupe
  // cache is cleared so the read is not swallowed as "already pushed".
  last_pushed_clipboard_.clear();
  OnClipboardDataChanged();
}

void InputInjectionServiceImpl::OnClipboardDataChanged() {
  // Debounce: one copy operation can write the clipboard several times
  // in a single task sequence (the omnibox writes a short and then a
  // long form of the URL). Re-posting after invalidation means only
  // the final state gets read and pushed.
  clipboard_weak_factory_.InvalidateWeakPtrs();
  base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE,
      base::BindOnce(&InputInjectionServiceImpl::ReadAndPushClipboard,
                     clipboard_weak_factory_.GetWeakPtr()));
}

void InputInjectionServiceImpl::ReadAndPushClipboard() {
  if (clipboard_observers_.empty()) {
    return;
  }
  auto* clipboard = ui::Clipboard::GetForCurrentThread();
  if (!clipboard) {
    return;
  }
  // Never leak password-manager copies to the viewer.
  if (clipboard->IsMarkedByOriginatorAsConfidential()) {
    return;
  }
  clipboard->ReadText(
      ui::ClipboardBuffer::kCopyPaste, /*data_dst=*/std::nullopt,
      base::BindOnce(&InputInjectionServiceImpl::OnClipboardTextRead,
                     clipboard_weak_factory_.GetWeakPtr()));
}

void InputInjectionServiceImpl::OnClipboardTextRead(std::u16string text) {
  if (text.empty()) {
    return;
  }
  std::string utf8 = base::UTF16ToUTF8(text);
  if (utf8 == last_pushed_clipboard_) {
    return;
  }
  last_pushed_clipboard_ = utf8;
  for (auto& observer : clipboard_observers_) {
    observer->OnClipboardChanged(utf8);
  }
  VLOG(1) << "fydeos-vnc: clipboard pushed to "
          << clipboard_observers_.size() << " observer(s), " << utf8.size()
          << " bytes";
}

}  // namespace fydeos::vnc
