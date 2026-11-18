// Copyright (c) 2021 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROMEOS_FYDEOS_PREF_NAMES_H_
#define CHROMEOS_FYDEOS_PREF_NAMES_H_

#include "fydeos/build/config/buildflags.h"

namespace fydeos {
namespace prefs {


extern const char kPrefHideFydeOSStoreIcon[]; // registered in chrome/browser/ui/browser_ui_prefs.cc

extern const char kFydeOSImprovementPlanEnabled[];

// local state
extern const char kCurrentEnableArcIMEGlobally[];
extern const char kEnableArcIMEGlobally[];

extern const char kForceTpmFallbackNecessary[];
extern const char kCurrentForceTpmFallback[];
extern const char kForceTpmFallback[];

extern const char kShowSwitchTabletLaptopButton[];
// Tablet/laptop switch state persisted across reboots: 0 auto, 1 tablet,
// 2 laptop. Written and replayed by ash TabletModeController.
extern const char kTabletLaptopMode[];
extern const char kShowRebootButtonInTray[];
extern const char kShowRotateScreenButton[];

extern const char kOfflineAutoSigninAccountIdKey[];
extern const char kOfflineAutoSigninPassword[];
extern const char kOfflineAutoSigninPasswordFormat[];
extern const char kOfflineAutoSigninIsChromeLastSignout[];

// same with kFactoryResetRequested in chrome/common/pref_names.cc
// dep conflict issue
extern const char kFactoryResetRequested[];

extern const char kRebootRequiredForWidevine[];

extern const char kSkipRemoteAssistanceConfirmation[];

extern const char kFydeOSArcMediaAutoScanEnabled[];

#if BUILDFLAG(USE_FYDEOS_LICENSE)
extern const char kFydeLicenseShouldShowInSettings[];
extern const char kFydeLicenseStateType[];
extern const char kFydeLicenseEnforcementLevel[];
extern const char kFydeLicenseEnforcementLogOutInterval[];
#endif


#if BUILDFLAG(USE_FYDEOS_COM)
extern const char kCrostiniInstallerNotificationUserInteracted[];
#endif

extern const char kFydeAssistantEnabled[];
extern const char kFydeAssistantExtraAcceleratorEnabled[];

// fydeos-vnc. Local-state (per-device) boolean, the user's persisted
// choice; default OFF. When toggled on, the daemon (org.fydeos.VncManager)
// starts listening; when off it stops. Bridged in
// chrome/browser/ash/fydeos/vnc/vnc_pref_bridge.cc together with
// kFydeosVncOobeSetupActive.
extern const char kFydeosVncEnabled[];

// fydeos-vnc. Opt-in toggle to also advertise legacy VncAuth
// (RFB security type 2) so that RealVNC / UltraVNC / macOS Screen
// Sharing can connect. Implies plaintext RFB traffic and a DES
// challenge-response; default OFF. Local-state per-device boolean.
extern const char kFydeosVncAllowInsecure[];

// fydeos-vnc. Local-state (per-device) boolean, set once the user clicks
// "Don't show again" on the floating display-switcher explainer
// notification. Never reset from UI.
extern const char kFydeosVncSwitcherNoticeDismissed[];

// fydeos-vnc. Local-state (per-device) boolean, set once the end-of-OOBE
// VNC setup screen has run (either shown to the user or auto-resolved by
// silently disabling the service when no VNC client was connected). The
// screen never appears again once this is true.
extern const char kFydeosVncOobePromptHandled[];

// fydeos-vnc. Local-state (per-device) boolean marking the OOBE setup
// window: set by VncPrefBridge on the first Chrome start of a freshly
// installed device (OOBE not yet completed), which keeps the listener up
// so the device can be set up remotely without touching kFydeosVncEnabled.
// Cleared by FydeVncSetupScreen when the end-of-onboarding prompt is
// resolved. Persisted so a reboot between the pre-login screens and the
// prompt does not drop a remote setup.
extern const char kFydeosVncOobeSetupActive[];

} // prefs
} // fydeos

#endif
