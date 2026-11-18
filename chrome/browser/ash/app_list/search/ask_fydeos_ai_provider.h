// Copyright 2026 The FydeOS Authors

#ifndef CHROME_BROWSER_ASH_APP_LIST_SEARCH_ASK_FYDEOS_AI_PROVIDER_H_
#define CHROME_BROWSER_ASH_APP_LIST_SEARCH_ASK_FYDEOS_AI_PROVIDER_H_

#include <string>

#include "base/memory/raw_ptr.h"
#include "chrome/browser/ash/app_list/search/chrome_search_result.h"
#include "chrome/browser/ash/app_list/search/search_provider.h"
#include "ui/base/models/image_model.h"

class Profile;

namespace app_list {

// A single launcher search result that, when opened, launches the FydeOS AI
// SWA with the user's query prefilled in the composer (no auto-submit).
class AskFydeOSAIResult : public ChromeSearchResult {
 public:
  AskFydeOSAIResult(Profile* profile,
                    const std::u16string& query,
                    const ui::ImageModel& icon);

  AskFydeOSAIResult(const AskFydeOSAIResult&) = delete;
  AskFydeOSAIResult& operator=(const AskFydeOSAIResult&) = delete;

  ~AskFydeOSAIResult() override;

  // ChromeSearchResult:
  void Open(int event_flags) override;

 private:
  const raw_ptr<Profile> profile_;
  const std::u16string query_;
};

// Surfaces an "Ask FydeOS AI" entry in the launcher search list, mirroring
// the browser context-menu entry point of the same name.
class AskFydeOSAIProvider : public SearchProvider {
 public:
  explicit AskFydeOSAIProvider(Profile* profile);

  AskFydeOSAIProvider(const AskFydeOSAIProvider&) = delete;
  AskFydeOSAIProvider& operator=(const AskFydeOSAIProvider&) = delete;

  ~AskFydeOSAIProvider() override;

  // SearchProvider:
  void Start(const std::u16string& query) override;
  void StopQuery() override;
  ash::AppListSearchResultType ResultType() const override;

 private:
  const raw_ptr<Profile> profile_;
  ui::ImageModel icon_;
};

}  // namespace app_list

#endif  // CHROME_BROWSER_ASH_APP_LIST_SEARCH_ASK_FYDEOS_AI_PROVIDER_H_
