// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ash/fydeos/vnc/vnc_pref_bridge.h"

#include "ash/constants/ash_login_pref_names.h"
#include "base/functional/bind.h"
#include "base/logging.h"
#include "components/prefs/pref_service.h"
#include "dbus/message.h"
#include "dbus/object_path.h"
#include "dbus/object_proxy.h"
#include "fydeos/prefs/fydeos_pref_names.h"

namespace fydeos::vnc {

namespace {

constexpr char kVncManagerService[] = "org.fydeos.VncManager";
constexpr char kVncManagerPath[] = "/org/fydeos/VncManager";
constexpr char kVncManagerInterface[] = "org.fydeos.VncManager";
constexpr char kSetEnabledMethod[] = "SetEnabled";
constexpr int kReplyTimeoutMs = 5000;

}  // namespace

// static
bool VncPrefBridge::IsEffectivelyEnabled(const PrefService& local_state) {
  return local_state.GetBoolean(::fydeos::prefs::kFydeosVncEnabled) ||
         local_state.GetBoolean(::fydeos::prefs::kFydeosVncOobeSetupActive);
}

VncPrefBridge::VncPrefBridge(PrefService* local_state,
                              scoped_refptr<dbus::Bus> bus)
    : local_state_(local_state), bus_(std::move(bus)) {
  CHECK(local_state_);
  CHECK(bus_);
  MaybeOpenOobeSetupWindow();
  vnc_manager_proxy_ = bus_->GetObjectProxy(
      kVncManagerService, dbus::ObjectPath(kVncManagerPath));

  registrar_.Init(local_state_);
  registrar_.Add(::fydeos::prefs::kFydeosVncEnabled,
                 base::BindRepeating(&VncPrefBridge::OnPrefChanged,
                                     base::Unretained(this)));
  registrar_.Add(::fydeos::prefs::kFydeosVncOobeSetupActive,
                 base::BindRepeating(&VncPrefBridge::OnPrefChanged,
                                     base::Unretained(this)));

  // Re-push the pref every time the daemon's D-Bus name owner changes:
  // covers daemon crash + respawn (it auto-starts in Disabled state).
  vnc_manager_proxy_->SetNameOwnerChangedCallback(base::BindRepeating(
      &VncPrefBridge::OnNameOwnerChanged, weak_factory_.GetWeakPtr()));

  // Initial push once the daemon is available (covers boot — daemon may
  // not yet have claimed its name when this bridge constructs).
  vnc_manager_proxy_->WaitForServiceToBeAvailable(base::BindOnce(
      &VncPrefBridge::OnServiceAvailable, weak_factory_.GetWeakPtr()));
}

VncPrefBridge::~VncPrefBridge() = default;

void VncPrefBridge::MaybeOpenOobeSetupWindow() {
  // First boot of a freshly installed (or powerwashed) device: OOBE has
  // not completed and the end-of-onboarding prompt has not run. Bring the
  // listener up for the duration of the setup so the device can be set up
  // remotely, without touching the user's pref; FydeVncSetupScreen closes
  // the window once the user (or the absence of a viewer) has decided.
  // The marker is persisted so a reboot or Chrome restart between the
  // pre-login screens and the prompt does not drop a remote setup.
  // A device that reaches this build by OTA has already completed OOBE,
  // never gets the marker, and stays off.
  if (local_state_->GetBoolean(::ash::prefs::kOobeComplete)) {
    return;
  }
  if (local_state_->GetBoolean(::fydeos::prefs::kFydeosVncOobePromptHandled)) {
    return;
  }
  if (local_state_->GetBoolean(::fydeos::prefs::kFydeosVncOobeSetupActive)) {
    return;
  }
  local_state_->SetBoolean(::fydeos::prefs::kFydeosVncOobeSetupActive, true);
  LOG(INFO) << "fydeos-vnc: first boot, keeping the listener up for OOBE";
}

void VncPrefBridge::OnPrefChanged() {
  PushCurrent();
}

void VncPrefBridge::PushCurrent() {
  PushToDaemon(IsEffectivelyEnabled(*local_state_));
}

void VncPrefBridge::OnServiceAvailable(bool available) {
  if (available) {
    PushCurrent();
  }
}

void VncPrefBridge::OnNameOwnerChanged(const std::string& /*old_owner*/,
                                       const std::string& new_owner) {
  if (!new_owner.empty()) {
    PushCurrent();
  }
}

void VncPrefBridge::PushToDaemon(bool enabled) {
  if (!vnc_manager_proxy_) {
    return;
  }
  dbus::MethodCall call(kVncManagerInterface, kSetEnabledMethod);
  dbus::MessageWriter w(&call);
  w.AppendBool(enabled);
  vnc_manager_proxy_->CallMethod(
      &call, kReplyTimeoutMs,
      base::BindOnce(&VncPrefBridge::OnSetEnabledReply,
                     weak_factory_.GetWeakPtr()));
  LOG(INFO) << "fydeos-vnc pref → SetEnabled(" << enabled << ")";
}

void VncPrefBridge::OnSetEnabledReply(dbus::Response* response) {
  if (!response) {
    LOG(WARNING) << "fydeos-vnc daemon did not respond to SetEnabled "
                    "(daemon down?)";
  }
}

}  // namespace fydeos::vnc
