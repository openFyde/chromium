// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_ASH_FYDEOS_VNC_INPUT_INJECTION_SERVICE_H_
#define CHROME_BROWSER_ASH_FYDEOS_VNC_INPUT_INJECTION_SERVICE_H_

#include <memory>
#include <string>

#include "base/memory/weak_ptr.h"
#include "chrome/browser/ash/fydeos/vnc/public/mojom/fydeos_vnc.mojom.h"
#include "mojo/public/cpp/bindings/pending_receiver.h"
#include "mojo/public/cpp/bindings/pending_remote.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "mojo/public/cpp/bindings/remote_set.h"
#include "ui/base/clipboard/clipboard_observer.h"
#include "ui/ozone/public/system_input_injector.h"

namespace fydeos::vnc {

// Browser-process implementation of InputInjectionService.
//
// Routes pointer/key events into Ash via ozone SystemInputInjector (real
// mouse, wheel and layout-aware key events for Chrome and ARC); InjectText
// commits UTF-8 text through the IME path into the focused text field.
// Also watches the Ash clipboard (ui::ClipboardMonitor) and pushes text
// changes to daemon-registered ClipboardObservers (device → viewer).
class InputInjectionServiceImpl
    : public ::fydeos::vnc::mojom::InputInjectionService,
      public ui::ClipboardObserver {
 public:
  explicit InputInjectionServiceImpl(
      mojo::PendingReceiver<::fydeos::vnc::mojom::InputInjectionService>
          receiver);
  InputInjectionServiceImpl(const InputInjectionServiceImpl&) = delete;
  InputInjectionServiceImpl& operator=(const InputInjectionServiceImpl&) =
      delete;
  ~InputInjectionServiceImpl() override;

  // mojom::InputInjectionService:
  void InjectKey(uint32_t evdev_code, bool down) override;
  void InjectPointer(int32_t x,
                     int32_t y,
                     uint8_t button_mask,
                     int8_t wheel_delta,
                     int64_t display_id) override;
  void InjectText(const std::string& utf8) override;
  void AddClipboardObserver(
      mojo::PendingRemote<::fydeos::vnc::mojom::ClipboardObserver> observer)
      override;

  // ui::ClipboardObserver:
  void OnClipboardDataChanged() override;

 private:
  // Debounced continuation of OnClipboardDataChanged: reads the
  // clipboard text and pushes it to the registered observers.
  void ReadAndPushClipboard();
  void OnClipboardTextRead(std::u16string text);

  mojo::Receiver<::fydeos::vnc::mojom::InputInjectionService> receiver_;
  std::unique_ptr<ui::SystemInputInjector> injector_;
  uint8_t last_button_mask_ = 0;
  mojo::RemoteSet<::fydeos::vnc::mojom::ClipboardObserver>
      clipboard_observers_;
  // True once we registered with ui::ClipboardMonitor (lazily, on the
  // first AddClipboardObserver, so an idle daemon costs nothing).
  bool clipboard_monitor_registered_ = false;
  std::string last_pushed_clipboard_;
  base::WeakPtrFactory<InputInjectionServiceImpl> clipboard_weak_factory_{
      this};
};

}  // namespace fydeos::vnc

#endif  // CHROME_BROWSER_ASH_FYDEOS_VNC_INPUT_INJECTION_SERVICE_H_
