#include "chrome/browser/ash/system_web_apps/apps/usb_imager_system_web_app_info.h"

#include <memory>

#include "ash/constants/ash_features.h"
#include "ash/webui/grit/ash_usb_imager_resources.h"
#include "ash/webui/usb_imager_ui/url_constants.h"
#include "base/feature_list.h"
#include "chrome/browser/ash/system_web_apps/apps/system_web_app_install_utils.h"
#include "chrome/browser/web_applications/mojom/user_display_mode.mojom.h"
#include "chrome/browser/web_applications/web_app_install_info.h"
#include "chromeos/ash/components/system_web_apps/system_web_app_type.h"
#include "third_party/blink/public/mojom/manifest/display_mode.mojom.h"
#include "ui/display/screen.h"
#include "url/gurl.h"

namespace {
constexpr int kUsbImagerAppDefaultWidth = 800;
constexpr int kUsbImagerAppDefaultHeight = 600;
}  // namespace

UsbImagerSystemAppDelegate::UsbImagerSystemAppDelegate(Profile* profile)
    : ash::SystemWebAppDelegate(ash::SystemWebAppType::kUsbImager,
                                "UsbImager",
                                GURL(ash::kChromeUIUsbImagerURL),
                                profile) {}

std::unique_ptr<web_app::WebAppInstallInfo>
UsbImagerSystemAppDelegate::GetWebAppInfo() const {
  GURL start_url(ash::kChromeUIUsbImagerURL);
  auto info =
      web_app::CreateSystemWebAppInstallInfoWithStartUrlAsIdentity(start_url);
  info->scope = GURL(ash::kChromeUIUsbImagerURL);
  info->title = u"Imager";
  web_app::CreateIconInfoForSystemWebApp(
      info->start_url(),
      {{"app_icon_192.png", 192, IDR_ASH_USB_IMAGER_APP_ICON_192_PNG}},
      *info);
  info->display_mode = blink::mojom::DisplayMode::kStandalone;
  info->user_display_mode = web_app::mojom::UserDisplayMode::kStandalone;
  return info;
}

bool UsbImagerSystemAppDelegate::ShouldShowInLauncher() const {
  return true;
}

bool UsbImagerSystemAppDelegate::ShouldShowInSearchAndShelf() const {
  return true;
}

bool UsbImagerSystemAppDelegate::ShouldCaptureNavigations() const {
  return true;
}

bool UsbImagerSystemAppDelegate::ShouldAllowResize() const {
  return true;
}

bool UsbImagerSystemAppDelegate::ShouldAllowMaximize() const {
  return true;
}

bool UsbImagerSystemAppDelegate::IsAppEnabled() const {
  return base::FeatureList::IsEnabled(ash::features::kUsbImagerApp);
}

gfx::Rect UsbImagerSystemAppDelegate::GetDefaultBounds(
    ash::BrowserDelegate*) const {
  gfx::Rect bounds =
      display::Screen::Get()->GetDisplayForNewWindows().work_area();
  bounds.ClampToCenteredSize(
      {kUsbImagerAppDefaultWidth, kUsbImagerAppDefaultHeight});
  return bounds;
}
