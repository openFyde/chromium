// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef COMPONENTS_PERMISSIONS_CONTEXTS_WEB_APP_INSTALLATION_PERMISSION_CONTEXT_H_
#define COMPONENTS_PERMISSIONS_CONTEXTS_WEB_APP_INSTALLATION_PERMISSION_CONTEXT_H_

#include "components/permissions/content_setting_permission_context_base.h"
#include "components/permissions/permission_context_base.h"

namespace permissions {

class WebAppInstallationPermissionContext
    : public permissions::ContentSettingPermissionContextBase {
 public:
  explicit WebAppInstallationPermissionContext(
      content::BrowserContext* browser_context);
  ~WebAppInstallationPermissionContext() override = default;

  WebAppInstallationPermissionContext(
      const WebAppInstallationPermissionContext&) = delete;
  WebAppInstallationPermissionContext& operator=(
      const WebAppInstallationPermissionContext&) = delete;

 protected:
  // ContentSettingPermissionContextBase:
  // FydeOS: auto-grant the web-app-installation permission to trusted FydeOS
  // origins so the store can install its tool PWAs on demand without a
  // separate permission prompt (the native install dialog is still shown).
  ContentSetting GetContentSettingStatusInternal(
      content::RenderFrameHost* render_frame_host,
      const GURL& requesting_origin,
      const GURL& embedding_origin) const override;
};
}  // namespace permissions

#endif  // COMPONENTS_PERMISSIONS_CONTEXTS_WEB_APP_INSTALLATION_PERMISSION_CONTEXT_H_
