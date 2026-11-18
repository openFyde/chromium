#include "ash/webui/fyde_assistant_app_ui/fyde_assistant_app_webui_handler.h"
#include "ash/public/cpp/new_window_delegate.h"
#include "ash/app_list/app_list_controller_impl.h"
#include "ash/shell.h"
#include "chrome/browser/ash/system_web_apps/color_helpers.h"
#include "content/public/browser/network_service_instance.h"
#include "ui/color/color_provider_utils.h"

namespace ash {

FydeAssistantWebUIHandler::FydeAssistantWebUIHandler(FydeAssistantAppUI* app_ui):fyde_assistant_app_ui_(app_ui) {
  theme_observation_.Observe(ui::NativeTheme::GetInstanceForNativeUi());
  content::GetNetworkConnectionTracker()->AddNetworkConnectionObserver(this);
  Shelf* shelf = Shelf::ForWindow(Shell::GetPrimaryRootWindow());
  if  (shelf && shelf->fyde_assistant_view()) {
    shelf->fyde_assistant_view()->AddObserver(this);
  }
}

FydeAssistantWebUIHandler::~FydeAssistantWebUIHandler() {
  content::GetNetworkConnectionTracker()->RemoveNetworkConnectionObserver(this);
  Shelf* shelf = Shelf::ForWindow(Shell::GetPrimaryRootWindow());
  if  (shelf && shelf->fyde_assistant_view()) {
    shelf->fyde_assistant_view()->RemoveObserver(this);
  }
}

void FydeAssistantWebUIHandler::RegisterMessages() {
  web_ui()->RegisterMessageCallback(
      "onFydeAssistantSwaInit",
      base::BindRepeating(&FydeAssistantWebUIHandler::OnFydeAssistantSwaInit,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "onCloseAssistant",
      base::BindRepeating(&FydeAssistantWebUIHandler::OnRequestCloseAssistant,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "onOpenAssistantUrl",
      base::BindRepeating(&FydeAssistantWebUIHandler::OnFydeAssistantOpenUrl,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "setAssistantBubbleRect",
      base::BindRepeating(&FydeAssistantWebUIHandler::HandleSetAssistantBubbleRect,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "centerAssistantBubble",
      base::BindRepeating(&FydeAssistantWebUIHandler::HandleCenterAssistantBubbleRect,
                          base::Unretained(this)));
}

void FydeAssistantWebUIHandler::OnFydeAssistantSwaInit(const base::ListValue& args) {
  AllowJavascript();
}

void FydeAssistantWebUIHandler::OnRequestCloseAssistant(const base::ListValue& args) {
  CHECK_EQ(1u, args.size());
  const std::string source = args[0].GetString();
#if 0
  if (source == "launcher") {
    auto* const app_list_controller = Shell::Get()->app_list_controller();
    if (app_list_controller) {
      app_list_controller->CloseFydeAssistant();
    }
    return;
  }
#endif

  if (source == "bubble") {
    Shelf* shelf = Shelf::ForWindow(Shell::GetPrimaryRootWindow());
    if  (shelf && shelf->fyde_assistant_view()) {
      shelf->fyde_assistant_view()->HideBubble();
    }
  }
}

void FydeAssistantWebUIHandler::OnFydeAssistantOpenUrl(const base::ListValue& args) {
  CHECK_EQ(1u, args.size());
  const std::string url = args[0].GetString();
  VLOG(3) << "OnFydeAssistantOpenUrl, url: " << url;
  ash::NewWindowDelegate::GetInstance()->OpenUrl(
    GURL(url), ash::NewWindowDelegate::OpenUrlFrom::kUserInteraction,
    ash::NewWindowDelegate::Disposition::kNewWindow);
}

void FydeAssistantWebUIHandler::HandleSetAssistantBubbleRect(const base::ListValue& args) {
  CHECK_EQ(4u, args.size());
  const int x = args[0].GetInt();
  const int y = args[1].GetInt();
  const int width = args[2].GetInt();
  const int height = args[3].GetInt();
  VLOG(3) << "HandleSetAssistantBubbleRect: " << x << ", " << y << ", " << width << ", " << height;
  Shelf* shelf = Shelf::ForWindow(Shell::GetPrimaryRootWindow());
  if  (shelf && shelf->fyde_assistant_view()) {
    shelf->fyde_assistant_view()->SetBubbleRect(x, y, width, height);
  }
}

void FydeAssistantWebUIHandler::OnNativeThemeUpdated(ui::NativeTheme* observed_theme) {
  if (!IsJavascriptAllowed()) {
    return;
  }
  auto colors = fyde_assistant_app_ui_->delegate()->GetSystemColorInfo();
  base::DictValue value;
  value.Set("base", ui::ConvertSkColorToCSSColor(colors.base));
  value.Set("shaded", ui::ConvertSkColorToCSSColor(colors.shaded));
  value.Set("header", ui::ConvertSkColorToCSSColor(colors.header));
  value.Set("primary", ui::ConvertSkColorToCSSColor(colors.primary));
  FireWebUIListener("system-color-changed", value);
}

void FydeAssistantWebUIHandler::OnConnectionChanged(
    net::NetworkChangeNotifier::ConnectionType type) {
  if (!IsJavascriptAllowed()) {
    return;
  }
  FireWebUIListener("network-connection-changed", base::Value(static_cast<int>(type)));
}

void FydeAssistantWebUIHandler::OnBubbleQueryChanged(const FydeAssistantViewObserver::ClipboardItemForAssistant& item) {
  if (!IsJavascriptAllowed()) {
    return;
  }
  if (item.display_text.size() > 0) {
    base::DictValue value;
    value.Set("query", item.display_text);
    value.Set("format", item.display_format);
    FireWebUIListener("query-from-bubble", value);
  }
}

void FydeAssistantWebUIHandler::OnBubbleVisibilityChanged(bool visible)  {
  if (!IsJavascriptAllowed()) {
    return;
  }
  FireWebUIListener("bubble-visibility-changed", base::Value(visible));
}

void FydeAssistantWebUIHandler::HandleCenterAssistantBubbleRect(const base::ListValue& args) {
  CHECK_EQ(2u, args.size());
  const int width = args[0].GetInt();
  const int height = args[1].GetInt();
  VLOG(3) << "HandleCenterAssistantBubbleRect: " << width << ", " << height;
  Shelf* shelf = Shelf::ForWindow(Shell::GetPrimaryRootWindow());
  if  (shelf && shelf->fyde_assistant_view()) {
    shelf->fyde_assistant_view()->CenterBubble(width, height);
  }
}

} // namespace ash
