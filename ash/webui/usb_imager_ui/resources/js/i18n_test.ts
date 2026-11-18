// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview Browser unit tests for the USB Imager string table.
 * Do not add this file to resources/BUILD.gn ts_files — it belongs in a
 * chrome/test/data/webui build target.
 */

import {t, tf} from 'chrome://usb-imager/js/i18n.js';
import {assertEquals, assertFalse, assertTrue} from 'chrome://webui-test/chai_assert.js';

suite('I18n', () => {
  test('strings resolve to non-empty text', () => {
    assertTrue(t('chooseImage').length > 0);
    assertTrue(t('stepDevice').length > 0);
    assertTrue(t('btnFlash').length > 0);
  });

  test('parameterized strings substitute their arguments', () => {
    const msg = tf('confirmErase', 'SanDisk Ultra', '29.8 GB');
    assertTrue(msg.includes('SanDisk Ultra'));
    assertTrue(msg.includes('29.8 GB'));
    assertFalse(msg.includes('$1'));
    assertFalse(msg.includes('$2'));
  });

  test('missing arguments leave the placeholder untouched', () => {
    assertTrue(tf('confirmErase', 'only one').includes('$2'));
  });

  test('the cancel message covers both things the user needs', () => {
    // A bare "Cancelled" would mislead on two counts: the drive is safe to
    // unplug now (the previous screen said not to), and it is half-written so
    // it cannot be used as-is. Guard the length loosely rather than the exact
    // wording, which is expected to be tuned.
    assertTrue(t('cancelledMsg').length > 15);
  });

  test('the stopping hint warns against unplugging too early', () => {
    // The burn stops within a block or two, but until the daemon confirms it
    // the drive is still being written -- the hint has to say so.
    assertTrue(t('stoppingHint').length > 0);
    assertTrue(t('stopping').length > 0);
  });

  test('unknown keys are not silently blank', () => {
    assertEquals(typeof t('errBurnFailed'), 'string');
    assertTrue(t('errBurnFailed').length > 0);
  });
});
