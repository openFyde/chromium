#ifndef ASH_WEBUI_TEXT_EDITOR_UI_TEXT_EDITOR_APP_UI_DELEGATE_H_
#define ASH_WEBUI_TEXT_EDITOR_UI_TEXT_EDITOR_APP_UI_DELEGATE_H_

namespace ash {

class TextEditorAppUIDelegate {
 public:
  virtual ~TextEditorAppUIDelegate() = default;

  // Launches a new standalone Text editor app window.
  virtual void LaunchNewWindow() = 0;
};

}  // namespace ash

#endif  // ASH_WEBUI_TEXT_EDITOR_UI_TEXT_EDITOR_APP_UI_DELEGATE_H_
