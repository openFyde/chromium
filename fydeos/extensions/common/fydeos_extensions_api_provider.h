// Copyright 2018 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef FYDEOS_EXTENSIONS_API_PROVIDER_H_
#define FYDEOS_EXTENSIONS_API_PROVIDER_H_

#include "fydeos/extensions/common/fydeos_api_permissions.h"
#include "extensions/common/extensions_api_provider.h"

namespace extensions {

class FydeOSExtensionsAPIProvider : public ExtensionsAPIProvider {
 public:
  FydeOSExtensionsAPIProvider();
  ~FydeOSExtensionsAPIProvider() override;

  // ExtensionsAPIProvider:
  void AddAPIFeatures(FeatureProvider* provider) override;
  void AddManifestFeatures(FeatureProvider* provider) override;
  void AddPermissionFeatures(FeatureProvider* provider) override;
  void AddBehaviorFeatures(FeatureProvider* provider) override;
  void AddAPIJSONSources(JSONFeatureProviderSource* json_source) override;
  bool IsAPISchemaGenerated(const std::string& name) override;
  std::string_view GetAPISchema(const std::string& name) override;
  void RegisterPermissions(PermissionsInfo* permissions_info) override;
  void RegisterManifestHandlers(ManifestHandlerRegistry* registry) override;
};

}  // namespace extensions

#endif  // FYDEOS_EXTENSIONS_API_PROVIDER_H_
