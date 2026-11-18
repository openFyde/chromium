#include "ash/webui/usb_imager_ui/usb_imager_ui.h"

#include <memory>
#include <utility>

#include "ash/webui/common/trusted_types_util.h"
#include "ash/webui/grit/ash_usb_imager_resources.h"
#include "ash/webui/grit/ash_usb_imager_resources_map.h"
#include "ash/webui/usb_imager_ui/url_constants.h"
#include "base/strings/strcat.h"
#include "chrome/browser/ash/usb_imager/usb_imager_page_handler.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_data_source.h"
#include "services/network/public/mojom/content_security_policy.mojom.h"

namespace ash {

UsbImagerUI::UsbImagerUI(content::WebUI* web_ui)
    : ui::MojoWebUIController(web_ui) {
  auto* browser_context = web_ui->GetWebContents()->GetBrowserContext();
  content::WebUIDataSource* source = content::WebUIDataSource::CreateAndAdd(
      browser_context, kChromeUIUsbImagerHost);

  source->OverrideContentSecurityPolicy(
      network::mojom::CSPDirectiveName::ScriptSrc,
      "script-src chrome://resources 'self';");
  // CrOS design tokens are served as stylesheets/fonts from chrome://theme
  // (colors.css?sets=legacy,sys, typography.css). Allow those origins.
  source->OverrideContentSecurityPolicy(
      network::mojom::CSPDirectiveName::StyleSrc,
      "style-src chrome://resources chrome://theme 'self' 'unsafe-inline';");
  source->OverrideContentSecurityPolicy(
      network::mojom::CSPDirectiveName::FontSrc,
      "font-src chrome://resources chrome://theme;");
  source->OverrideContentSecurityPolicy(
      network::mojom::CSPDirectiveName::ImgSrc,
      "img-src chrome://resources chrome://theme blob: data:;");
  // The Lit bundle (chrome://resources/lit/v3_0/lit.rollup.js) creates a
  // "lit-html-desktop" Trusted Types policy to render. Allow it alongside the
  // standard CrOS policies, otherwise the default empty `trusted-types`
  // directive blocks Lit and the app renders blank.
  source->OverrideContentSecurityPolicy(
      network::mojom::CSPDirectiveName::RequireTrustedTypesFor,
      "require-trusted-types-for 'script';");
  source->OverrideContentSecurityPolicy(
      network::mojom::CSPDirectiveName::TrustedTypes,
      base::StrCat({kDefaultTrustedTypesPolicies, " lit-html-desktop;"}));

  source->AddResourcePath("", IDR_ASH_USB_IMAGER_INDEX_HTML);
  source->AddResourcePaths(base::span(kAshUsbImagerResources));
  source->SetDefaultResource(IDR_ASH_USB_IMAGER_INDEX_HTML);
}

UsbImagerUI::~UsbImagerUI() = default;

void UsbImagerUI::BindInterface(
    mojo::PendingReceiver<usb_imager::mojom::PageHandlerFactory> receiver) {
  if (page_factory_receiver_.is_bound()) {
    page_factory_receiver_.reset();
  }
  page_factory_receiver_.Bind(std::move(receiver));
}

void UsbImagerUI::CreatePageHandler(
    mojo::PendingRemote<usb_imager::mojom::Page> page,
    mojo::PendingReceiver<usb_imager::mojom::PageHandler> handler) {
  page_handler_ = std::make_unique<UsbImagerPageHandler>(
      std::move(handler), std::move(page), web_ui()->GetWebContents());
}

WEB_UI_CONTROLLER_TYPE_IMPL(UsbImagerUI)

}  // namespace ash
