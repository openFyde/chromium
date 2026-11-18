#include "chrome/browser/ash/system_web_apps/apps/text_editor_app_info.h"

#include <memory>
#include <vector>

#include "ash/constants/ash_features.h"
#include "ash/webui/grit/ash_text_editor_resources.h"
#include "ash/webui/text_editor_ui/url_constants.h"
#include "base/containers/span.h"
#include "base/feature_list.h"
#include "base/strings/string_split.h"
#include "chrome/browser/ash/system_web_apps/apps/system_web_app_install_utils.h"
#include "chrome/browser/web_applications/mojom/user_display_mode.mojom.h"
#include "chrome/browser/web_applications/web_app_install_info.h"
#include "components/services/app_service/public/cpp/file_handler.h"
#include "third_party/blink/public/mojom/manifest/display_mode.mojom.h"
#include "url/gurl.h"

namespace {

using FileHandlerConfig = std::pair<const char*, const char*>;

constexpr FileHandlerConfig kTextFileHandlers[] = {
    {"text/plain",
     ".txt,.text,.log,.md,.markdown,.ini,.conf,.cfg,.csv,.tsv,.json,.xml,.yaml,"
     ".yml,.sh,.bashrc"},
};

std::vector<apps::FileHandler::AcceptEntry> MakeFileHandlerAccept(
    base::span<const FileHandlerConfig> config) {
  std::vector<apps::FileHandler::AcceptEntry> result;
  result.reserve(config.size());

  const std::string separator = ",";
  for (const auto& handler : config) {
    result.emplace_back();
    result.back().mime_type = handler.first;
    auto file_extensions =
        base::SplitString(handler.second, separator, base::KEEP_WHITESPACE,
                          base::SPLIT_WANT_ALL);
    result.back().file_extensions.insert(file_extensions.begin(),
                                         file_extensions.end());
  }
  return result;
}

}  // namespace

std::unique_ptr<web_app::WebAppInstallInfo> CreateWebAppInfoForTextEditorApp() {
  GURL start_url = GURL(ash::kChromeUITextEditorAppURL);
  auto info =
      web_app::CreateSystemWebAppInstallInfoWithStartUrlAsIdentity(start_url);
  info->scope = GURL(ash::kChromeUITextEditorAppURL);
  info->title = u"Writer";
  web_app::CreateIconInfoForSystemWebApp(
      info->start_url(),
      {{"app_icon_192.png", 192, IDR_ASH_TEXT_EDITOR_APP_ICON_192_PNG}},
      *info);
  info->display_mode = blink::mojom::DisplayMode::kStandalone;
  info->user_display_mode = web_app::mojom::UserDisplayMode::kStandalone;

  apps::FileHandler handler;
  handler.action = GURL(ash::kChromeUITextEditorAppURL);
  handler.accept = MakeFileHandlerAccept(kTextFileHandlers);
  handler.launch_type = apps::FileHandler::LaunchType::kMultipleClients;
  info->file_handlers.push_back(std::move(handler));

  return info;
}

TextEditorAppDelegate::TextEditorAppDelegate(Profile* profile)
    : ash::SystemWebAppDelegate(ash::SystemWebAppType::TEXT_EDITOR,
                                "TextEditor",
                                GURL(ash::kChromeUITextEditorAppURL),
                                profile) {}

std::unique_ptr<web_app::WebAppInstallInfo>
TextEditorAppDelegate::GetWebAppInfo() const {
  return CreateWebAppInfoForTextEditorApp();
}

bool TextEditorAppDelegate::ShouldCaptureNavigations() const {
  return true;
}

bool TextEditorAppDelegate::ShouldShowNewWindowMenuOption() const {
  return true;
}

bool TextEditorAppDelegate::ShouldHandleFileOpenIntents() const {
  return true;
}

bool TextEditorAppDelegate::IsAppEnabled() const {
  return base::FeatureList::IsEnabled(ash::features::kTextEditorApp);
}

ash::BrowserDelegate* TextEditorAppDelegate::GetWindowForLaunch(
    Profile* profile,
    const GURL& url) const {
  // Returning nullptr forces a new window on every launch instead of reusing
  // an existing one.
  return nullptr;
}
