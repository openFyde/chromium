#include "ash/webui/text_editor_ui/text_editor_ui.h"

#include "ash/webui/common/trusted_types_util.h"
#include "ash/webui/text_editor_ui/text_editor_app_webui_handler.h"
#include "content/public/browser/web_ui_message_handler.h"
#include "ash/webui/grit/ash_text_editor_resources.h"
#include "ash/webui/grit/ash_text_editor_resources_map.h"
#include "ash/webui/text_editor_ui/url_constants.h"
#include "base/strings/strcat.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_data_source.h"
#include "services/network/public/mojom/content_security_policy.mojom.h"

namespace ash {

TextEditorUI::TextEditorUI(content::WebUI* web_ui,
                           std::unique_ptr<TextEditorAppUIDelegate> delegate)
    : content::WebUIController(web_ui), delegate_(std::move(delegate)) {
  auto* browser_context = web_ui->GetWebContents()->GetBrowserContext();
  content::WebUIDataSource* source = content::WebUIDataSource::CreateAndAdd(
      browser_context, kChromeUITextEditorAppHost);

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
  source->AddResourcePath("", IDR_ASH_TEXT_EDITOR_INDEX_HTML);
  source->AddResourcePaths(base::span(kAshTextEditorResources));
  source->SetDefaultResource(IDR_ASH_TEXT_EDITOR_INDEX_HTML);
  web_ui->AddMessageHandler(std::make_unique<TextEditorWebUIHandler>(this));
}

TextEditorUI::~TextEditorUI() = default;

WEB_UI_CONTROLLER_TYPE_IMPL(TextEditorUI)

}  // namespace ash
