// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_ASH_FYDEOS_VNC_VNC_PREF_BRIDGE_H_
#define CHROME_BROWSER_ASH_FYDEOS_VNC_VNC_PREF_BRIDGE_H_

#include <string>

#include "base/memory/scoped_refptr.h"
#include "base/memory/weak_ptr.h"
#include "components/prefs/pref_change_registrar.h"
#include "dbus/bus.h"

class PrefService;

namespace dbus {
class ObjectProxy;
class Response;
}

namespace fydeos::vnc {

// Bridges the local-state prefs `fydeos.vnc.enabled` (the user's persisted
// choice, default off) and `fydeos.vnc.oobe_setup_active` (the temporary
// OOBE setup window) to the daemon's org.fydeos.VncManager.SetEnabled
// D-Bus method: the daemon is enabled when either is true. Owned by
// ChromeBrowserMainPartsAsh; created after local_state is initialised but
// before any user session. Single instance per browser process.
//
// On construction: opens the OOBE setup window if this is the first boot
// of a freshly installed device (see MaybeOpenOobeSetupWindow), then sends
// the effective value to the daemon (covers boot, where the daemon has
// already auto-started but is in Disabled state). On every change of
// either pref: forwards the new effective value.
class VncPrefBridge {
 public:
  VncPrefBridge(PrefService* local_state, scoped_refptr<dbus::Bus> bus);
  VncPrefBridge(const VncPrefBridge&) = delete;
  VncPrefBridge& operator=(const VncPrefBridge&) = delete;
  ~VncPrefBridge();

  // Effective daemon state for `local_state`: the user's choice OR the
  // OOBE setup window.
  static bool IsEffectivelyEnabled(const PrefService& local_state);

 private:
  void MaybeOpenOobeSetupWindow();
  void OnPrefChanged();
  void PushCurrent();
  void PushToDaemon(bool enabled);
  void OnSetEnabledReply(dbus::Response* response);
  void OnServiceAvailable(bool available);
  void OnNameOwnerChanged(const std::string& old_owner,
                          const std::string& new_owner);

  PrefService* const local_state_;
  scoped_refptr<dbus::Bus> bus_;
  dbus::ObjectProxy* vnc_manager_proxy_ = nullptr;  // owned by |bus_|
  PrefChangeRegistrar registrar_;
  base::WeakPtrFactory<VncPrefBridge> weak_factory_{this};
};

}  // namespace fydeos::vnc

#endif  // CHROME_BROWSER_ASH_FYDEOS_VNC_VNC_PREF_BRIDGE_H_
