// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_ASH_USB_IMAGER_IMAGE_INSPECTOR_H_
#define CHROME_BROWSER_ASH_USB_IMAGER_IMAGE_INSPECTOR_H_

#include <cstdint>
#include <optional>

#include "ash/webui/usb_imager_ui/mojom/usb_imager.mojom.h"

namespace base {
class FilePath;
}  // namespace base

namespace ash {

struct ImageInfo {
  // Nullopt when the file could not be opened or sized.
  std::optional<int64_t> size;
  usb_imager::mojom::PartitionTable partition_table =
      usb_imager::mojom::PartitionTable::kUnknown;
};

// Blocking; run on a MayBlock sequence. Reads the first 1 KiB of |path|.
ImageInfo InspectImage(const base::FilePath& path);

}  // namespace ash

#endif  // CHROME_BROWSER_ASH_USB_IMAGER_IMAGE_INSPECTOR_H_
