#ifndef ASH_WEBUI_TEXT_EDITOR_UI_TEXT_EDITOR_UI_H_
#define ASH_WEBUI_TEXT_EDITOR_UI_TEXT_EDITOR_UI_H_

#include <memory>

#include "ash/webui/system_apps/public/system_web_app_ui_config.h"
#include "chromeos/ash/components/system_web_apps/system_web_app_type.h"
#include "ash/webui/text_editor_ui/text_editor_app_ui_delegate.h"
#include "ash/webui/text_editor_ui/url_constants.h"
#include "content/public/browser/web_ui_controller.h"

namespace ash {

class TextEditorUI;

class TextEditorUIConfig : public SystemWebAppUIConfig<TextEditorUI> {
 public:
  explicit TextEditorUIConfig(
      SystemWebAppUIConfig::CreateWebUIControllerFunc create_controller_func)
      : SystemWebAppUIConfig(kChromeUITextEditorAppHost,
                             SystemWebAppType::TEXT_EDITOR,
                             create_controller_func) {}
};

class TextEditorUI : public content::WebUIController {
 public:
  TextEditorUI(content::WebUI* web_ui,
               std::unique_ptr<TextEditorAppUIDelegate> delegate);
  TextEditorUI(const TextEditorUI&) = delete;
  TextEditorUI& operator=(const TextEditorUI&) = delete;
  ~TextEditorUI() override;

  TextEditorAppUIDelegate* delegate() { return delegate_.get(); }

 private:
  std::unique_ptr<TextEditorAppUIDelegate> delegate_;
  WEB_UI_CONTROLLER_TYPE_DECL();
};

}  // namespace ash

#endif  // ASH_WEBUI_TEXT_EDITOR_UI_TEXT_EDITOR_UI_H_
