// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview
 * Formatting utilities for the USB Imager SWA.
 */

/**
 * Formats a byte count as a GiB-derived value labelled "GB", one decimal
 * place.  Example: 32_000_000_000 bytes → "29.8 GB".
 */
export function formatCapacity(bytes: number): string {
  return (bytes / 2 ** 30).toFixed(1) + ' GB';
}

/**
 * Formats an image file size. Drops to MB below 1 GiB so a small image reads
 * as "640 MB" rather than collapsing to "0.6 GB".
 */
export function formatSize(bytes: number): string {
  const gib = bytes / 2 ** 30;
  return gib < 1 ? (bytes / 2 ** 20).toFixed(0) + ' MB' : gib.toFixed(1) + ' GB';
}
