// Copyright 2026 The FydeOS Authors

#include "chrome/browser/ash/app_list/search/ask_fydeos_ai_provider.h"

#include <memory>
#include <string>

#include "ash/public/cpp/app_list/app_list_metrics.h"
#include "ash/public/cpp/app_list/app_list_types.h"
#include "ash/webui/grit/ash_fyde_assistant_app_resources.h"
#include "base/strings/strcat.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/browser/ash/app_list/search/common/icon_constants.h"
#include "chrome/browser/ash/fydeos_ai/ask_fydeos_ai_launcher.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/grit/generated_resources.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/models/image_model.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/gfx/image/image_skia.h"

namespace app_list {
namespace {

// Stable id prefix; the user's query is appended so each result instance is
// distinct and ranking metrics line up.
constexpr char kIdPrefix[] = "ask-fydeos-ai://";

// Show the entry only once the user has typed at least this many characters,
// matching the threshold used by other "free-text" providers (e.g. help app).
constexpr size_t kMinQueryLength = 2u;

}  // namespace

AskFydeOSAIResult::AskFydeOSAIResult(Profile* profile,
                                     const std::u16string& query,
                                     const ui::ImageModel& icon)
    : profile_(profile), query_(query) {
  set_id(base::StrCat({kIdPrefix, base::UTF16ToUTF8(query)}));
  // High relevance so the entry shows up at the top of its category. The
  // launcher's category mixer still gates how prominently it appears.
  set_relevance(1.0);
  SetTitle(query);
  SetDetails(l10n_util::GetStringUTF16(IDS_CONTENT_CONTEXT_ASK_FYDEOS_AI));
  SetCategory(Category::kSearchAndAssistant);
  SetResultType(ResultType::kAssistantText);
  SetDisplayType(DisplayType::kList);
  SetMetricsType(ash::ASSISTANT_OMNIBOX_RESULT);
  if (!icon.IsEmpty()) {
    SetIcon(IconInfo(icon, kAppIconDimension));
  }
}

AskFydeOSAIResult::~AskFydeOSAIResult() = default;

void AskFydeOSAIResult::Open(int /*event_flags*/) {
  ash::LaunchAskFydeOSAI(profile_, query_);
}

AskFydeOSAIProvider::AskFydeOSAIProvider(Profile* profile)
    : SearchProvider(SearchCategory::kAssistant), profile_(profile) {
  // Reuse the SWA's app icon resource so the launcher entry visually matches
  // the FydeOS AI app.
  const gfx::ImageSkia* image =
      ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(
          IDR_ASH_FYDE_ASSISTANT_APP_APP_ICON_192_PNG);
  if (image) {
    icon_ = ui::ImageModel::FromImageSkia(*image);
  }
}

AskFydeOSAIProvider::~AskFydeOSAIProvider() = default;

void AskFydeOSAIProvider::Start(const std::u16string& query) {
  if (query.size() < kMinQueryLength) {
    return;
  }
  if (!ash::IsAskFydeOSAIAvailable(profile_)) {
    return;
  }

  SearchProvider::Results results;
  results.push_back(std::make_unique<AskFydeOSAIResult>(profile_, query, icon_));
  SwapResults(&results);
}

void AskFydeOSAIProvider::StopQuery() {
  SearchProvider::Results empty;
  SwapResults(&empty);
}

ash::AppListSearchResultType AskFydeOSAIProvider::ResultType() const {
  return ash::AppListSearchResultType::kAssistantText;
}

}  // namespace app_list
