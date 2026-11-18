// Copyright 2026 The FydeOS Authors

#include "chrome/browser/ash/fydeos_ai/ask_fydeos_ai_launcher.h"

#include "ash/constants/ash_features.h"
#include "ash/webui/fyde_assistant_app_ui/url_constants.h"
#include "base/strings/escape.h"
#include "base/strings/strcat.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/ash/system_web_apps/system_web_app_ui_utils.h"
#include "chromeos/ash/components/system_web_apps/system_web_app_type.h"
#include "components/prefs/pref_service.h"
#include "fydeos/prefs/fydeos_pref_names.h"
#include "url/gurl.h"

namespace ash {

bool IsAskFydeOSAIAvailable(Profile* profile) {
  if (!features::IsFydeAssistantEnabled()) {
    return false;
  }
  if (!profile) {
    return false;
  }
  PrefService* prefs = profile->GetPrefs();
  if (!prefs || !prefs->FindPreference(fydeos::prefs::kFydeAssistantEnabled)) {
    return false;
  }
  return prefs->GetBoolean(fydeos::prefs::kFydeAssistantEnabled);
}

void LaunchAskFydeOSAI(Profile* profile, const std::u16string& selection_text) {
  if (!IsAskFydeOSAIAvailable(profile) || selection_text.empty()) {
    return;
  }

  const std::string encoded_text = base::EscapeQueryParamValue(
      base::UTF16ToUTF8(selection_text), /*use_plus=*/false);

  // The wrapper at chrome://fydeos-ai forwards the query string into the
  // inner chat webview at ai.fydeos.io/chat. The `message` parameter there
  // prefills the composer with the given text in a new conversation without
  // submitting, so the user can edit and send the question themselves.
  SystemAppLaunchParams params;
  params.url = GURL(base::StrCat(
      {kChromeUIFydeAssistantAppURL, "/?message=", encoded_text}));
  params.launch_source = apps::LaunchSource::kFromChromeInternal;

  LaunchSystemWebAppAsync(profile, SystemWebAppType::FYDE_ASSISTANT, params);
}

}  // namespace ash
