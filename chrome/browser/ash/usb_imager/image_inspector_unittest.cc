// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ash/usb_imager/image_inspector.h"

#include <cstdint>
#include <string_view>
#include <vector>

#include "ash/webui/usb_imager_ui/mojom/usb_imager.mojom.h"
#include "base/containers/span.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/files/scoped_temp_dir.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace ash {

namespace {

using usb_imager::mojom::PartitionTable;

constexpr size_t kMiB = 1024 * 1024;

class ImageInspectorTest : public testing::Test {
 protected:
  void SetUp() override { ASSERT_TRUE(temp_dir_.CreateUniqueTempDir()); }

  base::FilePath Write(const std::vector<uint8_t>& data) {
    base::FilePath path = temp_dir_.GetPath().AppendASCII("image.bin");
    EXPECT_TRUE(base::WriteFile(path, data));
    return path;
  }

  base::ScopedTempDir temp_dir_;
};

TEST_F(ImageInspectorTest, MbrSignatureIsPresent) {
  std::vector<uint8_t> data(kMiB, 0);
  data[510] = 0x55;
  data[511] = 0xAA;
  ImageInfo info = InspectImage(Write(data));
  EXPECT_EQ(info.partition_table, PartitionTable::kPresent);
  EXPECT_EQ(info.size, static_cast<int64_t>(kMiB));
}

TEST_F(ImageInspectorTest, GptHeaderIsPresent) {
  std::vector<uint8_t> data(4096, 0);
  constexpr std::string_view kGptSignature = "EFI PART";
  base::span(data)
      .subspan(512u, kGptSignature.size())
      .copy_from(base::as_byte_span(kGptSignature));
  EXPECT_EQ(InspectImage(Write(data)).partition_table,
            PartitionTable::kPresent);
}

TEST_F(ImageInspectorTest, AllZerosIsAbsent) {
  std::vector<uint8_t> data(64 * 1024, 0);
  EXPECT_EQ(InspectImage(Write(data)).partition_table, PartitionTable::kAbsent);
}

TEST_F(ImageInspectorTest, XzMagicIsUnknown) {
  std::vector<uint8_t> data(4096, 0);
  constexpr uint8_t kXzMagic[] = {0xFD, '7', 'z', 'X', 'Z', 0x00};
  base::span(data).first(sizeof(kXzMagic)).copy_from(kXzMagic);
  EXPECT_EQ(InspectImage(Write(data)).partition_table,
            PartitionTable::kUnknown);
}

TEST_F(ImageInspectorTest, GzipMagicIsUnknown) {
  std::vector<uint8_t> data(4096, 0);
  data[0] = 0x1F;
  data[1] = 0x8B;
  EXPECT_EQ(InspectImage(Write(data)).partition_table,
            PartitionTable::kUnknown);
}

TEST_F(ImageInspectorTest, MissingFileHasNoSize) {
  ImageInfo info =
      InspectImage(temp_dir_.GetPath().AppendASCII("does-not-exist.img"));
  EXPECT_FALSE(info.size.has_value());
  EXPECT_EQ(info.partition_table, PartitionTable::kUnknown);
}

}  // namespace

}  // namespace ash
