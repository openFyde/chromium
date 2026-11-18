#ifndef ASH_WEBUI_FYDE_ASSISTANT_APP_UI_FYDE_ASSISTANT_APP_WEBUI_HANDLER_H_
#define ASH_WEBUI_FYDE_ASSISTANT_APP_UI_FYDE_ASSISTANT_APP_WEBUI_HANDLER_H_

#include "content/public/browser/web_ui_message_handler.h"
#include "ash/webui/fyde_assistant_app_ui/fyde_assistant_app_ui.h"
#include "base/scoped_observation.h"
#include "ui/native_theme/native_theme.h"
#include "ui/native_theme/native_theme_observer.h"
#include "ash/fydeos_ai/fydeos_ai_view.h"
#include "services/network/public/cpp/network_connection_tracker.h"

namespace ash {

class FydeAssistantWebUIHandler
    : public content::WebUIMessageHandler,
      public network::NetworkConnectionTracker::NetworkConnectionObserver,
      public ui::NativeThemeObserver,
      public FydeAssistantViewObserver {

 public:
  explicit FydeAssistantWebUIHandler(FydeAssistantAppUI* fydeAsisstantAppUi);

  FydeAssistantWebUIHandler(const FydeAssistantWebUIHandler&) = delete;
  FydeAssistantWebUIHandler& operator=(const FydeAssistantWebUIHandler&) =
      delete;

  ~FydeAssistantWebUIHandler() override;

  // content::WebUIMessageHandler:
  void RegisterMessages() override;

  // ui::NativeThemeObserver:
  void OnNativeThemeUpdated(ui::NativeTheme* observed_theme) override;

  // network::NetworkConnectionTracker::NetworkConnectionObserver:
  void OnConnectionChanged(
      net::NetworkChangeNotifier::ConnectionType type) override;

  void OnBubbleQueryChanged(const FydeAssistantViewObserver::ClipboardItemForAssistant& item) override;
  void OnBubbleVisibilityChanged(bool visible) override;
 private:
  void OnFydeAssistantSwaInit(const base::ListValue& args);
  void OnRequestCloseAssistant(const base::ListValue& args);

  void OnFydeAssistantOpenUrl(const base::ListValue& args);
  void HandleSetAssistantBubbleRect(const base::ListValue& args);
  void HandleCenterAssistantBubbleRect(const base::ListValue& args);

  raw_ptr<FydeAssistantAppUI> fyde_assistant_app_ui_;

  base::ScopedObservation<ui::NativeTheme, ui::NativeThemeObserver>
      theme_observation_{this};
};

} // namespace ash

#endif // !#ifndef ASH_WEBUI_FYDE_ASSISTANT_APP_UI_FYDE_ASSISTANT_APP_WEBUI_HANDLER_H_
