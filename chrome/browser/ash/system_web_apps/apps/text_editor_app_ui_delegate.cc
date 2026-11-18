#include "chrome/browser/ash/system_web_apps/apps/text_editor_app_ui_delegate.h"

#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/ash/system_web_apps/system_web_app_ui_utils.h"
#include "chromeos/ash/components/system_web_apps/system_web_app_type.h"
#include "content/public/browser/web_ui.h"

ChromeTextEditorAppUIDelegate::ChromeTextEditorAppUIDelegate(
    content::WebUI* web_ui)
    : web_ui_(web_ui) {}

void ChromeTextEditorAppUIDelegate::LaunchNewWindow() {
  Profile* profile = Profile::FromWebUI(web_ui_);
  if (!profile) {
    return;
  }
  ash::LaunchSystemWebAppAsync(profile, ash::SystemWebAppType::TEXT_EDITOR);
}
