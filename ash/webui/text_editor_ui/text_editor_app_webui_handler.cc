#include "ash/webui/text_editor_ui/text_editor_app_webui_handler.h"

#include "ash/webui/text_editor_ui/text_editor_app_ui_delegate.h"
#include "ash/webui/text_editor_ui/text_editor_ui.h"
#include "base/functional/bind.h"
#include "content/public/browser/web_ui.h"

namespace ash {

TextEditorWebUIHandler::TextEditorWebUIHandler(TextEditorUI* app_ui)
    : app_ui_(app_ui) {}

TextEditorWebUIHandler::~TextEditorWebUIHandler() = default;

void TextEditorWebUIHandler::RegisterMessages() {
  web_ui()->RegisterMessageCallback(
      "newWindow",
      base::BindRepeating(&TextEditorWebUIHandler::OnNewWindow,
                          base::Unretained(this)));
}

void TextEditorWebUIHandler::OnNewWindow(const base::ListValue& args) {
  app_ui_->delegate()->LaunchNewWindow();
}

}  // namespace ash
