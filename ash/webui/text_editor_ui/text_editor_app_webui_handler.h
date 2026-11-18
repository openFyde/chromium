#ifndef ASH_WEBUI_TEXT_EDITOR_UI_TEXT_EDITOR_APP_WEBUI_HANDLER_H_
#define ASH_WEBUI_TEXT_EDITOR_UI_TEXT_EDITOR_APP_WEBUI_HANDLER_H_

#include "base/memory/raw_ptr.h"
#include "base/values.h"
#include "content/public/browser/web_ui_message_handler.h"

namespace ash {

class TextEditorUI;

class TextEditorWebUIHandler : public content::WebUIMessageHandler {
 public:
  explicit TextEditorWebUIHandler(TextEditorUI* app_ui);
  TextEditorWebUIHandler(const TextEditorWebUIHandler&) = delete;
  TextEditorWebUIHandler& operator=(const TextEditorWebUIHandler&) = delete;
  ~TextEditorWebUIHandler() override;

  // content::WebUIMessageHandler:
  void RegisterMessages() override;

 private:
  void OnNewWindow(const base::ListValue& args);

  raw_ptr<TextEditorUI> app_ui_;
};

}  // namespace ash

#endif  // ASH_WEBUI_TEXT_EDITOR_UI_TEXT_EDITOR_APP_WEBUI_HANDLER_H_
