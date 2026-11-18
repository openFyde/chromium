// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview Browser unit tests for the USB Imager confirm dialog.
 * Do not add this file to resources/BUILD.gn ts_files — it belongs in a
 * chrome/test/data/webui build target.
 */

import 'chrome://usb-imager/js/confirm_dialog.js';

import type {ConfirmDialogElement} from 'chrome://usb-imager/js/confirm_dialog.js';
import {assertEquals, assertFalse, assertTrue} from 'chrome://webui-test/chai_assert.js';

suite('ConfirmDialog', () => {
  let dialog: ConfirmDialogElement;

  setup(() => {
    document.body.innerHTML = '';
    dialog = document.createElement('confirm-dialog');
    document.body.appendChild(dialog);
  });

  test('Continue resolves true and Cancel resolves false', async () => {
    const confirmed = dialog.show('erase?');
    (dialog as any).choose_(true);
    assertTrue(await confirmed);

    const cancelled = dialog.show('erase?');
    (dialog as any).choose_(false);
    assertFalse(await cancelled);
  });

  test('Escape dismisses the prompt as a cancel', async () => {
    const result = dialog.show('erase?');
    document.dispatchEvent(new KeyboardEvent('keydown', {key: 'Escape'}));
    assertFalse(await result);
  });

  test('clicking the backdrop dismisses the prompt as a cancel', async () => {
    const result = dialog.show('erase?');
    await dialog.updateComplete;
    dialog.shadowRoot!.querySelector<HTMLElement>('.backdrop')!.click();
    assertFalse(await result);
  });

  test('clicking inside the card does not dismiss the prompt', async () => {
    let settled = false;
    const result = dialog.show('erase?');
    result.then(() => settled = true);
    await dialog.updateComplete;
    dialog.shadowRoot!.querySelector<HTMLElement>('.card')!.click();
    await new Promise(resolve => setTimeout(resolve, 0));
    assertFalse(settled);
    (dialog as any).choose_(true);
    assertTrue(await result);
  });

  test('a second show supersedes the pending prompt', async () => {
    const first = dialog.show('first?');
    const second = dialog.show('second?');
    // The superseded prompt resolves as a cancel so its caller never hangs.
    assertFalse(await first);
    (dialog as any).choose_(true);
    assertTrue(await second);
  });

  test('Escape before any prompt is harmless', () => {
    document.dispatchEvent(new KeyboardEvent('keydown', {key: 'Escape'}));
    assertEquals(dialog.hasAttribute('open'), false);
  });
});
