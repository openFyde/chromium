#ifndef CHROME_BROWSER_ASH_SYSTEM_WEB_APPS_APPS_TEXT_EDITOR_APP_INFO_H_
#define CHROME_BROWSER_ASH_SYSTEM_WEB_APPS_APPS_TEXT_EDITOR_APP_INFO_H_

#include <memory>

#include "chromeos/ash/experiences/system_web_apps/types/system_web_app_delegate.h"

class GURL;
class Profile;

namespace web_app {
struct WebAppInstallInfo;
}  // namespace web_app

std::unique_ptr<web_app::WebAppInstallInfo> CreateWebAppInfoForTextEditorApp();

class TextEditorAppDelegate : public ash::SystemWebAppDelegate {
 public:
  explicit TextEditorAppDelegate(Profile* profile);

  // ash::SystemWebAppDelegate:
  std::unique_ptr<web_app::WebAppInstallInfo> GetWebAppInfo() const override;
  bool ShouldCaptureNavigations() const override;
  bool ShouldShowNewWindowMenuOption() const override;
  bool ShouldHandleFileOpenIntents() const override;
  bool IsAppEnabled() const override;
  // Always launch a new window (don't reuse an existing one) so "New Window"
  // and launch-with-file open distinct Text editor windows.
  ash::BrowserDelegate* GetWindowForLaunch(Profile* profile,
                                           const GURL& url) const override;
};

#endif  // CHROME_BROWSER_ASH_SYSTEM_WEB_APPS_APPS_TEXT_EDITOR_APP_INFO_H_
