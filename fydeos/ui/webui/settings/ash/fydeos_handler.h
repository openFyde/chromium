// Copyright (c) 2021 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_WEBUI_SETTINGS_CHROMEOS_FYDEOS_HANDLER_H_
#define CHROME_BROWSER_UI_WEBUI_SETTINGS_CHROMEOS_FYDEOS_HANDLER_H_

#include "base/memory/weak_ptr.h"
#include "chrome/browser/ui/webui/settings/settings_page_ui_handler.h"
#include "components/account_id/account_id.h"
#include "components/prefs/pref_change_registrar.h"
#include "ash/public/cpp/tablet_mode_observer.h"
#include "ui/shell_dialogs/select_file_dialog.h"
#include "fydeos/ui/webui/settings/ash/fydeos_handler_backup_task_manager.h"
#include "chromeos/ash/components/dbus/cryptohome/UserDataAuth.pb.h"
#include "chromeos/ash/components/dbus/userdataauth/userdataauth_client.h"

class PrefService;
class Profile;

namespace base {
class ListValue;
class FilePath;
}

namespace ash::settings {

class FydeOsHandler :
    public ::settings::SettingsPageUIHandler,
    public ui::SelectFileDialog::Listener,
    public ash::TabletModeObserver {
 public:
  explicit FydeOsHandler(Profile* profile, PrefService* pref_service);
  ~FydeOsHandler() override;

  // SettingsPageUIHandler implementation.
  void RegisterMessages() override;
  void OnJavascriptAllowed() override;
  void OnJavascriptDisallowed() override;

  // TabletModeObserver:
  void OnTabletPhysicalStateChanged() override;
 private:
  enum class FileDialogType {
    kUnspecified,
    kLibwidevine,
    kBackup,
  };
  void OnSystemSaltObtained(const std::string& system_salt);
  void HandleGetIsOfflineAutoSigninEnabled(const base::ListValue& args);
  void HandleSaveOfflineLoginPassword(const base::ListValue& args);
  void HandleCleanOfflineLoginPassword(const base::ListValue& args);

  void OnShowRotateScreenButtonChanged();
  void HandleSetShowRotateScreenButton(const base::ListValue& args);
  void HandleGetShowRotateScreenButton(const base::ListValue& args);
  void HandleGetIsInTabletPhysicalState(const base::ListValue& args);

  void HandleGetVncEnabled(const base::ListValue& args);
  void HandleSetVncEnabled(const base::ListValue& args);
  void HandleSetVncPassword(const base::ListValue& args);
  void HandleClearVncPassword(const base::ListValue& args);
  void HandleSetVncInsecurePassword(const base::ListValue& args);
  void HandleClearVncInsecurePassword(const base::ListValue& args);
  void HandleSetVncAllowInsecure(const base::ListValue& args);
  void HandleGetVncAllowInsecure(const base::ListValue& args);
  void HandleGetVncStatus(const base::ListValue& args);
  void HandleRegenerateVncCertificate(const base::ListValue& args);

  void OnShowSwitchTabletLaptopButtonChanged();
  void HandleSetShowSwitchTabletLaptopButton(const base::ListValue& args);
  void HandleGetShowSwitchTabletLaptopButton(const base::ListValue& args);

  void HandleGetIsForceTpmFallback(const base::ListValue& args);
  void HandleSetForceTpmFallback(const base::ListValue& args);
  void OnForceTpmFallbackChanged();

  void HandleGetSkipRemoteAssistanceConfirmation(const base::ListValue& args);
  void HandleSetSkipRemoteAssistanceConfirmation(const base::ListValue& args);

  void HandleSelectLibwidevineFile(const base::ListValue& args);
  void HandleGetRebootRequiredForWidevine(const base::ListValue& args);
  void HandleToggleRebootRequiredForWidevine(const base::ListValue& args);


  void FileSelected(
      const ui::SelectedFileInfo& path, int index) override;
  void FileSelectionCanceled() override;

  void OnLibwidevineFileSelected(const base::FilePath& path);
  void OnLibwidevineFileSelectionCanceled();

  bool nextToggleRebootRequiredForWidevine_ = false;
  bool lastToggleRebootRequiredForce_ = false;

  void HandleFydeOSBackupSupported(const base::ListValue& args);
  void HandleFydeOSBackupSelectFile(const base::ListValue& args);
  void HandleFydeOSBackupStarted(const base::ListValue& args);
  void HandleGetFydeOSBackupState(const base::ListValue& args);

  void OnFydeOSBackupScriptChecked(const std::string& callback_id,
                                   bool supported);

  void OnBackupFileSelected(const base::FilePath& path);
  void OnBackupFileSelectionCanceled();

  void OnBackupTaskFinished(BackupTaskManager::TaskState state);

  void HandleGetArcMediaAutoScanState(const base::ListValue& args);
  void OnArcMediaAutoScanIndicatorFileExistenceChecked(const std::string& callback_id, bool result);
  void HandleSetArcMediaAutoScanState(const base::ListValue& args);
  void OnEnableArcMediaAutoScan(bool result);
  void OnDisableArcMediaAutoScan(bool result);
  void RefreshArcMediaAutoScanState();
  void NotifyArcMediaAutoScanState(bool enabled);

  void HandleSetArcMediaAutoScanStateForCurrentSession(const base::ListValue& args);

  void HandleSetDevMode(const base::ListValue& args);
  void OnSetDevMode(const std::string& callback_id, bool result);
  void HandleGetDevModeSwitchSupported(const base::ListValue& args);
  void OnDevModeSwitchSupportedChecked(const std::string& callback_id, bool result);

  void ListAuthFactors(const AccountId& account_id, const std::string& callback_id);
  void OnListAuthFactors(const std::string& callback_id, std::optional<user_data_auth::ListAuthFactorsReply> reply);

  std::string system_salt_;
  bool auth_factor_has_password_ = false;
  Profile* profile_;
  PrefService* const prefs_;

  scoped_refptr<ui::SelectFileDialog> select_file_dialog_;
  FileDialogType file_dialog_type_ = FileDialogType::kUnspecified;

  PrefChangeRegistrar pref_change_registrar_;
  PrefChangeRegistrar local_state_pref_change_registrar_;

  base::WeakPtrFactory<FydeOsHandler> weak_ptr_factory_{this};
};

}  // namespace ash::settings

#endif
