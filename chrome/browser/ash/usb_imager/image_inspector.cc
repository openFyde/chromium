// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ash/usb_imager/image_inspector.h"

#include <array>
#include <string_view>

#include "base/containers/span.h"
#include "base/files/file.h"
#include "base/files/file_path.h"

namespace ash {

namespace {

constexpr uint8_t kXzMagic[] = {0xFD, '7', 'z', 'X', 'Z', 0x00};
constexpr uint8_t kGzipMagic[] = {0x1F, 0x8B};
constexpr std::string_view kGptSignature = "EFI PART";

bool StartsWith(base::span<const uint8_t> data,
                base::span<const uint8_t> prefix) {
  return data.size() >= prefix.size() && data.first(prefix.size()) == prefix;
}

}  // namespace

ImageInfo InspectImage(const base::FilePath& path) {
  ImageInfo info;
  base::File file(path, base::File::FLAG_OPEN | base::File::FLAG_READ);
  if (!file.IsValid()) {
    return info;
  }

  int64_t length = file.GetLength();
  if (length >= 0) {
    info.size = length;
  }

  std::array<uint8_t, 1024> buffer;
  std::optional<size_t> bytes_read = file.Read(0, buffer);
  if (!bytes_read) {
    return info;
  }
  base::span<const uint8_t> data = base::span(buffer).first(*bytes_read);

  if (StartsWith(data, kXzMagic) || StartsWith(data, kGzipMagic)) {
    return info;
  }

  // MBR boot signature at 510, or a GPT header in LBA 1.
  if (data.size() >= 520 && ((data[510] == 0x55 && data[511] == 0xAA) ||
                             data.subspan(512u, kGptSignature.size()) ==
                                 base::as_byte_span(kGptSignature))) {
    info.partition_table = usb_imager::mojom::PartitionTable::kPresent;
  } else {
    info.partition_table = usb_imager::mojom::PartitionTable::kAbsent;
  }
  return info;
}

}  // namespace ash
