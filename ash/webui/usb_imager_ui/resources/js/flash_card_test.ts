// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview Browser unit tests for the Flash button's own gating.
 * Do not add this file to resources/BUILD.gn ts_files — it belongs in a
 * chrome/test/data/webui build target.
 *
 * The button erases a disk, and cros-button's disabled state does not
 * suppress a Lit @click handler: cros-button installs its click blocker in
 * firstUpdated(), which runs after Lit binds the handler, so its
 * stopImmediatePropagation() arrives too late. A greyed-out button therefore
 * still reaches onFlash_, which has to refuse on its own.
 */

import 'chrome://usb-imager/js/flash_card.js';

import type {FlashCardElement} from 'chrome://usb-imager/js/flash_card.js';
import {initialState, reduce} from 'chrome://usb-imager/js/wizard_state.js';
import type {WizardState} from 'chrome://usb-imager/js/wizard_state.js';
import {assertEquals, assertTrue} from 'chrome://webui-test/chai_assert.js';

const GB = 2 ** 30;

function withImage(state: WizardState, size: number): WizardState {
  return reduce(
      state,
      {type: 'imagePicked', image: {path: '/a.img', name: 'a.img', size}});
}

function withDrive(state: WizardState, capacity: number): WizardState {
  const withDevices = reduce(
      state,
      {type: 'devices',
       devices: [{id: 'id1', label: 'Stick', capacity}]});
  return reduce(withDevices, {type: 'selectDevice', id: 'id1'});
}

suite('FlashCardGating', () => {
  let card: FlashCardElement;
  let prompts: string[];
  let flashes: number;

  setup(() => {
    document.body.innerHTML = '';
    card = document.createElement('flash-card');
    document.body.appendChild(card);

    prompts = [];
    flashes = 0;
    card.addEventListener('flash', () => ++flashes);
    // Stand in for <confirm-dialog>, answering yes so a leaked prompt would
    // go all the way through to a flash.
    (card as any).confirmDialog_ = {
      show(message: string) {
        prompts.push(message);
        return Promise.resolve(true);
      },
    };
  });

  test('an idle wizard does not offer to erase anything', async () => {
    card.state = initialState();
    await (card as any).onFlash_();
    assertEquals(0, prompts.length);
    assertEquals(0, flashes);
  });

  test('an image with no drive chosen does not prompt', async () => {
    card.state = withImage(initialState(), 4 * GB);
    await (card as any).onFlash_();
    assertEquals(0, prompts.length);
    assertEquals(0, flashes);
  });

  test('an image too large for the drive cannot be forced through', async () => {
    card.state = withDrive(withImage(initialState(), 32 * GB), 16 * GB);
    await (card as any).onFlash_();
    assertEquals(0, prompts.length);
    assertEquals(0, flashes);
  });

  test('a complete selection prompts, naming the drive, then flashes', async () => {
    card.state = withDrive(withImage(initialState(), 4 * GB), 16 * GB);
    await (card as any).onFlash_();
    assertEquals(1, prompts.length);
    assertTrue(prompts[0]!.includes('Stick'));
    assertEquals(1, flashes);
  });
});
