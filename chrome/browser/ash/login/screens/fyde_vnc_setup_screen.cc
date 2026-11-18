// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ash/login/screens/fyde_vnc_setup_screen.h"

#include "chrome/browser/ash/fydeos/vnc/display_switch_controller.h"
#include "chrome/browser/ash/login/wizard_context.h"
#include "chrome/browser/browser_process.h"
#include "components/prefs/pref_service.h"
#include "fydeos/prefs/fydeos_pref_names.h"

namespace ash {
namespace {

constexpr char kUserActionEnable[] = "enable";
constexpr char kUserActionDisable[] = "disable";

// Closes the OOBE setup window opened by VncPrefBridge on first boot and
// records that the prompt has been dealt with. With `enable` the user's
// pref is written first, so the daemon never sees a disabled state in
// between; otherwise the pref stays at its default (off) and clearing the
// window is what tears the listener down (VncPrefBridge observes both).
void ResolvePrompt(PrefService* local_state, bool enable) {
  if (enable) {
    local_state->SetBoolean(fydeos::prefs::kFydeosVncEnabled, true);
  }
  local_state->SetBoolean(fydeos::prefs::kFydeosVncOobeSetupActive, false);
  local_state->SetBoolean(fydeos::prefs::kFydeosVncOobePromptHandled, true);
}

}  // namespace

// static
std::string FydeVncSetupScreen::GetResultString(Result result) {
  switch (result) {
    case Result::kEnabled:
      return "Enabled";
    case Result::kDisabled:
      return "Disabled";
    case Result::kNotApplicable:
      return BaseScreen::kNotApplicable;
  }
}

FydeVncSetupScreen::FydeVncSetupScreen(
    base::WeakPtr<FydeVncSetupScreenView> view,
    const ScreenExitCallback& exit_callback)
    : BaseScreen(FydeVncSetupScreenView::kScreenId,
                 OobeScreenPriority::DEFAULT),
      view_(std::move(view)),
      exit_callback_(exit_callback) {}

FydeVncSetupScreen::~FydeVncSetupScreen() = default;

bool FydeVncSetupScreen::MaybeSkip(WizardContext& context) {
  if (context.skip_post_login_screens_for_tests) {
    exit_callback_.Run(Result::kNotApplicable);
    return true;
  }
  PrefService* local_state = g_browser_process->local_state();
  if (local_state->GetBoolean(fydeos::prefs::kFydeosVncOobePromptHandled)) {
    exit_callback_.Run(Result::kNotApplicable);
    return true;
  }
  if (!local_state->GetBoolean(fydeos::prefs::kFydeosVncOobeSetupActive)) {
    // The listener was never brought up for this setup, so there is
    // nothing to decide (the service is off unless the user already
    // turned it on).
    local_state->SetBoolean(fydeos::prefs::kFydeosVncOobePromptHandled, true);
    exit_callback_.Run(Result::kNotApplicable);
    return true;
  }
  if (!fydeos::vnc::DisplaySwitchController::Get()->vnc_clients_present()) {
    // OOBE was completed locally with no remote viewer attached, so nobody
    // needs the listener: close the setup window, which leaves the service
    // at its default (off). It can be enabled at any time in
    // chrome://os-settings.
    ResolvePrompt(local_state, /*enable=*/false);
    exit_callback_.Run(Result::kNotApplicable);
    return true;
  }
  return false;
}

void FydeVncSetupScreen::ShowImpl() {
  if (view_) {
    view_->Show();
  }
}

void FydeVncSetupScreen::HideImpl() {}

void FydeVncSetupScreen::OnUserAction(const base::ListValue& args) {
  const std::string& action_id = args[0].GetString();
  PrefService* local_state = g_browser_process->local_state();

  if (action_id == kUserActionDisable) {
    // Closing the setup window makes VncPrefBridge push SetEnabled(false)
    // to the daemon, which tears down the listener and any connected
    // session.
    ResolvePrompt(local_state, /*enable=*/false);
    exit_callback_.Run(Result::kDisabled);
    return;
  }

  if (action_id == kUserActionEnable) {
    // Persist the user's choice; the listener stays up across the window
    // closing. The user can set a VNC password and adjust options later in
    // chrome://os-settings.
    ResolvePrompt(local_state, /*enable=*/true);
    exit_callback_.Run(Result::kEnabled);
    return;
  }

  BaseScreen::OnUserAction(args);
}

}  // namespace ash
