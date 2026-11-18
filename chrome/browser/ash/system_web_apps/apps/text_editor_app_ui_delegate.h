#ifndef CHROME_BROWSER_ASH_SYSTEM_WEB_APPS_APPS_TEXT_EDITOR_APP_UI_DELEGATE_H_
#define CHROME_BROWSER_ASH_SYSTEM_WEB_APPS_APPS_TEXT_EDITOR_APP_UI_DELEGATE_H_

#include "ash/webui/text_editor_ui/text_editor_app_ui_delegate.h"
#include "base/memory/raw_ptr.h"

namespace content {
class WebUI;
}

class ChromeTextEditorAppUIDelegate : public ash::TextEditorAppUIDelegate {
 public:
  explicit ChromeTextEditorAppUIDelegate(content::WebUI* web_ui);
  ChromeTextEditorAppUIDelegate(const ChromeTextEditorAppUIDelegate&) = delete;
  ChromeTextEditorAppUIDelegate& operator=(
      const ChromeTextEditorAppUIDelegate&) = delete;

  // ash::TextEditorAppUIDelegate:
  void LaunchNewWindow() override;

 private:
  raw_ptr<content::WebUI> web_ui_;  // Owns |this|.
};

#endif  // CHROME_BROWSER_ASH_SYSTEM_WEB_APPS_APPS_TEXT_EDITOR_APP_UI_DELEGATE_H_
