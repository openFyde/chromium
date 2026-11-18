// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_ASH_LOGIN_SCREENS_FYDE_VNC_SETUP_SCREEN_H_
#define CHROME_BROWSER_ASH_LOGIN_SCREENS_FYDE_VNC_SETUP_SCREEN_H_

#include <string>

#include "base/functional/callback.h"
#include "base/memory/weak_ptr.h"
#include "chrome/browser/ash/login/screens/base_screen.h"
#include "chrome/browser/ui/webui/ash/login/fyde_vnc_setup_screen_handler.h"

namespace ash {

// End-of-OOBE screen deciding the fate of the fydeos-vnc service. The
// service is enabled by default so that admins can set devices up remotely
// during OOBE. When onboarding finishes with a VNC client still connected,
// this screen asks the (remote) user whether to keep the service enabled or
// disable it; a VNC password can be set later in chrome://os-settings. When
// onboarding finishes with no client connected, the screen silently disables
// the service and skips itself. Either way it runs at most once per device
// (guarded by the fydeos.vnc.oobe_prompt_handled local-state pref).
class FydeVncSetupScreen : public BaseScreen {
 public:
  using TView = FydeVncSetupScreenView;

  enum class Result { kEnabled, kDisabled, kNotApplicable };

  static std::string GetResultString(Result result);

  using ScreenExitCallback = base::RepeatingCallback<void(Result result)>;
  FydeVncSetupScreen(base::WeakPtr<FydeVncSetupScreenView> view,
                     const ScreenExitCallback& exit_callback);
  ~FydeVncSetupScreen() override;

  FydeVncSetupScreen(const FydeVncSetupScreen&) = delete;
  FydeVncSetupScreen& operator=(const FydeVncSetupScreen&) = delete;

  // BaseScreen:
  bool MaybeSkip(WizardContext& context) override;

 protected:
  // BaseScreen:
  void ShowImpl() override;
  void HideImpl() override;
  void OnUserAction(const base::ListValue& args) override;

 private:
  base::WeakPtr<FydeVncSetupScreenView> view_;
  ScreenExitCallback exit_callback_;
};

}  // namespace ash

#endif  // CHROME_BROWSER_ASH_LOGIN_SCREENS_FYDE_VNC_SETUP_SCREEN_H_
