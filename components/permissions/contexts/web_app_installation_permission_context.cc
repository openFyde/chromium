// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "components/permissions/contexts/web_app_installation_permission_context.h"

#include <string_view>

#include "components/content_settings/core/common/content_settings.h"
#include "components/content_settings/core/common/content_settings_types.h"
#include "components/permissions/permission_util.h"
#include "content/public/browser/render_frame_host.h"
#include "services/network/public/mojom/permissions_policy/permissions_policy_feature.mojom.h"
#include "url/gurl.h"
#include "url/url_constants.h"

namespace permissions {

namespace {

// FydeOS: the store PWA and its tool PWAs are all served from *.fydeos.io /
// *.fydeos.com over https. Matches the same trust check the store-facing
// install API uses.
bool IsTrustedFydeOSOrigin(const GURL& url) {
  if (!url.is_valid() || !url.SchemeIs(url::kHttpsScheme)) {
    return false;
  }
  const std::string_view host = url.host();
  for (std::string_view suffix : {".fydeos.io", ".fydeos.com"}) {
    if (host.size() > suffix.size() && host.ends_with(suffix)) {
      return true;
    }
  }
  return false;
}

}  // namespace

WebAppInstallationPermissionContext::WebAppInstallationPermissionContext(
    content::BrowserContext* browser_context)
    : ContentSettingPermissionContextBase(
          browser_context,
          ContentSettingsType::WEB_APP_INSTALLATION,
          network::mojom::PermissionsPolicyFeature::kWebAppInstallation) {}

ContentSetting
WebAppInstallationPermissionContext::GetContentSettingStatusInternal(
    content::RenderFrameHost* render_frame_host,
    const GURL& requesting_origin,
    const GURL& embedding_origin) const {
  if (IsTrustedFydeOSOrigin(requesting_origin)) {
    return CONTENT_SETTING_ALLOW;
  }
  return ContentSettingPermissionContextBase::GetContentSettingStatusInternal(
      render_frame_host, requesting_origin, embedding_origin);
}

}  // namespace permissions
