// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ash/webui/text_editor_ui/url_constants.h"
#include "base/files/file_util.h"
#include "base/files/scoped_temp_dir.h"
#include "base/test/test_file_util.h"
#include "chrome/browser/ash/system_web_apps/system_web_app_manager.h"
#include "chrome/browser/ash/system_web_apps/test_support/system_web_app_integration_test.h"
#include "chrome/browser/web_applications/web_app_provider.h"
#include "chrome/browser/web_applications/web_app_registrar.h"
#include "chromeos/ash/components/system_web_apps/system_web_app_type.h"
#include "components/services/app_service/public/cpp/file_handler.h"
#include "content/public/browser/web_contents.h"
#include "content/public/test/browser_test.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "url/gurl.h"

namespace ash {

// Browser tests for the Text Editor System Web App integration. Mirrors the
// pattern used by other integration tests such as
// scanning_app_integration_browsertest.cc and
// diagnostics_app_integration_browsertest.cc.
class TextEditorAppIntegrationTest : public SystemWebAppIntegrationTest {};

// Test that the Text Editor App installs correctly and registers itself as a
// handler for text/plain files with .txt extensions.
IN_PROC_BROWSER_TEST_P(TextEditorAppIntegrationTest,
                       InstallsAndRegistersHandler) {
  WaitForTestSystemAppInstall();

  auto app_id =
      GetManager().GetAppIdForSystemApp(SystemWebAppType::TEXT_EDITOR);
  ASSERT_TRUE(app_id.has_value());

  auto* provider = web_app::WebAppProvider::GetForTest(profile());
  const web_app::WebAppRegistrar& registrar = provider->registrar_unsafe();

  EXPECT_EQ(GURL(kChromeUITextEditorAppURL),
            registrar.GetAppStartUrl(*app_id));

  const apps::FileHandlers* handlers =
      registrar.GetAppFileHandlers(*app_id);
  ASSERT_TRUE(handlers);
  ASSERT_FALSE(handlers->empty());

  bool has_text_plain = false;
  for (const apps::FileHandler::AcceptEntry& accept :
       (*handlers)[0].accept) {
    if (accept.mime_type == "text/plain") {
      has_text_plain = true;
      EXPECT_TRUE(accept.file_extensions.count(".txt"));
    }
  }
  EXPECT_TRUE(has_text_plain);
}

// Test that the Text Editor App launches correctly with a file argument, and
// that the loaded URL matches the app's start URL.
IN_PROC_BROWSER_TEST_P(TextEditorAppIntegrationTest, LaunchWithFile) {
  WaitForTestSystemAppInstall();

  base::ScopedTempDir temp_dir;
  ASSERT_TRUE(temp_dir.CreateUniqueTempDir());
  base::FilePath path = temp_dir.GetPath().AppendASCII("note.txt");
  {
    base::ScopedAllowBlockingForTesting allow_blocking;
    ASSERT_TRUE(base::WriteFile(path, "hello world"));
  }

  // LaunchAppWithFile is provided by SystemWebAppIntegrationTest and
  // internally calls LaunchParamsForApp + sets launch_files + calls LaunchApp.
  content::WebContents* web_contents =
      LaunchAppWithFile(SystemWebAppType::TEXT_EDITOR, path);
  ASSERT_TRUE(web_contents);
  EXPECT_EQ(GURL(kChromeUITextEditorAppURL),
            web_contents->GetVisibleURL().GetWithEmptyPath());
}

INSTANTIATE_SYSTEM_WEB_APP_MANAGER_TEST_SUITE_REGULAR_PROFILE_P(
    TextEditorAppIntegrationTest);

}  // namespace ash
