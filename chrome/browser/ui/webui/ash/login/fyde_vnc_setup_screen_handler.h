// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_WEBUI_ASH_LOGIN_FYDE_VNC_SETUP_SCREEN_HANDLER_H_
#define CHROME_BROWSER_UI_WEBUI_ASH_LOGIN_FYDE_VNC_SETUP_SCREEN_HANDLER_H_

#include "base/memory/weak_ptr.h"
#include "chrome/browser/ui/webui/ash/login/base_screen_handler.h"

namespace ash {

// Interface for dependency injection between FydeVncSetupScreen and its
// WebUI representation.
class FydeVncSetupScreenView {
 public:
  inline constexpr static StaticOobeScreenId kScreenId{"fyde-vnc-setup",
                                                       "FydeVncSetupScreen"};

  virtual ~FydeVncSetupScreenView() = default;

  // Shows the contents of the screen.
  virtual void Show() = 0;

  virtual base::WeakPtr<FydeVncSetupScreenView> AsWeakPtr() = 0;
};

// The end-of-OOBE screen that lets a remotely connected VNC user decide
// whether the fydeos-vnc service stays enabled or gets disabled. A VNC
// password can be set later in chrome://os-settings.
class FydeVncSetupScreenHandler final : public FydeVncSetupScreenView,
                                        public BaseScreenHandler {
 public:
  using TView = FydeVncSetupScreenView;

  FydeVncSetupScreenHandler();
  ~FydeVncSetupScreenHandler() override;

  FydeVncSetupScreenHandler(const FydeVncSetupScreenHandler&) = delete;
  FydeVncSetupScreenHandler& operator=(const FydeVncSetupScreenHandler&) =
      delete;

  // FydeVncSetupScreenView:
  void Show() override;
  base::WeakPtr<FydeVncSetupScreenView> AsWeakPtr() override;

  // BaseScreenHandler:
  void DeclareLocalizedValues(
      ::login::LocalizedValuesBuilder* builder) override;

 private:
  base::WeakPtrFactory<FydeVncSetupScreenView> weak_ptr_factory_{this};
};

}  // namespace ash

#endif  // CHROME_BROWSER_UI_WEBUI_ASH_LOGIN_FYDE_VNC_SETUP_SCREEN_HANDLER_H_
