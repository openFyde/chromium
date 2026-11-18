// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/webui/ash/login/fyde_vnc_setup_screen_handler.h"

#include "chrome/grit/generated_resources.h"
#include "components/login/localized_values_builder.h"

namespace ash {

FydeVncSetupScreenHandler::FydeVncSetupScreenHandler()
    : BaseScreenHandler(kScreenId) {}

FydeVncSetupScreenHandler::~FydeVncSetupScreenHandler() = default;

void FydeVncSetupScreenHandler::Show() {
  ShowInWebUI();
}

base::WeakPtr<FydeVncSetupScreenView> FydeVncSetupScreenHandler::AsWeakPtr() {
  return weak_ptr_factory_.GetWeakPtr();
}

void FydeVncSetupScreenHandler::DeclareLocalizedValues(
    ::login::LocalizedValuesBuilder* builder) {
  builder->Add("fydeosVncOobeTitle", IDS_FYDEOS_VNC_OOBE_TITLE);
  builder->Add("fydeosVncOobeSubtitle", IDS_FYDEOS_VNC_OOBE_SUBTITLE);
  builder->Add("fydeosVncOobeEnableButton", IDS_FYDEOS_VNC_OOBE_ENABLE_BUTTON);
  builder->Add("fydeosVncOobeDisableButton",
               IDS_FYDEOS_VNC_OOBE_DISABLE_BUTTON);
}

}  // namespace ash
