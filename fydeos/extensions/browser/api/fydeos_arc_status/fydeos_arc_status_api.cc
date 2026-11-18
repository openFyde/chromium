// Copyright 2023 Fyde Innovations. All rights reserved.

#include "fydeos/extensions/browser/api/fydeos_arc_status/fydeos_arc_status_api.h"

#include "base/files/file_util.h"
#include "chromeos/ash/experiences/arc/session/arc_bridge_service.h"
#include "chromeos/ash/experiences/arc/session/arc_service_manager.h"

namespace extensions {

namespace {

const char kArcImageBasePath[] = "/opt/google/containers/android";
const char kArcSystemImageName[] = "system.raw.img";
const char kArcVendorImageName[] = "vendor.raw.img";

const char kArcSupportedKey[] = "supported";
const char kArcHeroKey[] = "archero";
const char kArcRunningKey[] = "running";
const char kArcInstallableKey[] = "installable";

bool GetArcSupported() {
  bool system_img_exists = base::PathExists(
      base::FilePath(kArcImageBasePath).Append(kArcSystemImageName));
  bool vendor_img_exists = base::PathExists(
      base::FilePath(kArcImageBasePath).Append(kArcVendorImageName));
  return system_img_exists && vendor_img_exists;
}

// ARC is up and running well once its mojo bridge is connected. We watch the
// IntentHelper instance because that is what app installation depends on:
// arcAppsPrivate.installPackageFromPath sends a broadcast intent to the
// io.fydeos.arc.ArcGateway app through intent_helper(), so a connected
// IntentHelper bridge means the container is running and able to install apps.
// No dedicated installer daemon (e.g. /system/bin/arc_fydeos_service) is required.
bool IsArcBridgeConnected() {
  arc::ArcServiceManager* service_manager = arc::ArcServiceManager::Get();
  if (!service_manager) {
    return false;
  }
  arc::ArcBridgeService* bridge = service_manager->arc_bridge_service();
  return bridge && bridge->intent_helper()->IsConnected();
}

}  // namespace

ExtensionFunction::ResponseAction FydeosArcStatusGetFunction::Run() {
  const bool bridge_connected = IsArcBridgeConnected();

  base::DictValue result;
  result.Set(kArcSupportedKey, GetArcSupported());
  // The previous "archero" special case relied on scanning ARC processes; the
  // mojo bridge connection now covers the "running well" case for every build,
  // so it is no longer detected separately.
  result.Set(kArcHeroKey, false);
  result.Set(kArcRunningKey, bridge_connected);
  result.Set(kArcInstallableKey, bridge_connected);
  return RespondNow(WithArguments(std::move(result)));
}

}
