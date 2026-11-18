// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview
 * Unit tests for formatCapacity(). Not compiled into the resources target
 * (not in ts_files) — reviewable as RED/GREEN documentation.
 *
 * RED (before format.ts): formatCapacity is not defined → test fails.
 * GREEN (after format.ts): assertions pass.
 */

import {assertEquals} from 'chrome://webui-test/chai_assert.js';

import {formatCapacity, formatSize} from './format.js';

suite('formatCapacity', () => {
  test('formats GB with one decimal', () => {
    assertEquals(formatCapacity(32_000_000_000), '29.8 GB');
    assertEquals(formatCapacity(0), '0.0 GB');
  });

  test('rounds correctly for mid-range sizes', () => {
    // 8 GiB exactly = 8.0 GB
    assertEquals(formatCapacity(8 * 2 ** 30), '8.0 GB');
  });
});

suite('formatSize', () => {
  test('uses GB at or above 1 GiB', () => {
    assertEquals(formatSize(8 * 2 ** 30), '8.0 GB');
    assertEquals(formatSize(2 ** 30), '1.0 GB');
  });

  test('drops to MB below 1 GiB so small images stay readable', () => {
    // Would render as "0.6 GB" if it reused formatCapacity.
    assertEquals(formatSize(640 * 2 ** 20), '640 MB');
    assertEquals(formatSize(0), '0 MB');
  });
});
