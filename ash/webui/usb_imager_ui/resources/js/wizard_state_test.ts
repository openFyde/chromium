// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview Browser unit tests for the USB Imager wizard state machine.
 * Runs as a WebUI browser test; execution is deferred until the test suite
 * is wired in a future task.  Do not add this file to resources/BUILD.gn
 * ts_files — it belongs in a chrome/test/data/webui build target.
 */

import {canFlash, flashDeviceLost, imageTooLarge, imageWarning, initialState, isWriting, reduce} from 'chrome://usb-imager/js/wizard_state.js';
import {FlashError, PartitionTable, Stage} from 'chrome://usb-imager/js/usb_imager.mojom-webui.js';
import type {RemovableDevice} from 'chrome://usb-imager/js/usb_imager.mojom-webui.js';
import type {WizardState} from 'chrome://usb-imager/js/wizard_state.js';
import {assertEquals, assertFalse, assertTrue} from 'chrome://webui-test/chai_assert.js';

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

const GB = 2 ** 30;

function dev(id: string, capacity: number = 16 * GB): RemovableDevice {
  return {id, label: 'Test Device', capacity};
}

function ready(imageSize: number = 4 * GB, capacity: number = 16 * GB):
    WizardState {
  let s = initialState();
  s = reduce(
      s,
      {type: 'imagePicked', image: {path: '/a.img', name: 'a.img',
                                    size: imageSize,
                                    partitionTable: PartitionTable.kPresent}});
  s = reduce(s, {type: 'devices', devices: [dev('id1', capacity)]});
  s = reduce(s, {type: 'selectDevice', id: 'id1'});
  return s;
}

function withImage(name: string, partitionTable: PartitionTable):
    WizardState {
  return reduce(
      ready(),
      {type: 'imagePicked',
       image: {path: '/' + name, name, size: 4 * GB, partitionTable}});
}

function flashing(): WizardState {
  return reduce(ready(), {type: 'flashStart'});
}

// ---------------------------------------------------------------------------
// Suite
// ---------------------------------------------------------------------------

suite('WizardState', () => {
  test('image then device reaches ready', () => {
    let s = initialState();
    s = reduce(
        s,
        {type: 'imagePicked',
         image: {path: '/a.img', name: 'a.img', size: 4 * GB,
                 partitionTable: PartitionTable.kPresent}});
    assertEquals(s.phase, 'imagePicked');
    s = reduce(s, {type: 'devices', devices: [dev('id1')]});
    s = reduce(s, {type: 'selectDevice', id: 'id1'});
    assertEquals(s.phase, 'ready');
    assertTrue(canFlash(s));
  });

  test('flashStart locks then progress then complete', () => {
    let s = ready();
    s = reduce(s, {type: 'flashStart'});
    assertEquals(s.phase, 'flashing');
    assertFalse(canFlash(s));
    s = reduce(s, {type: 'progress', progress: {stage: Stage.kWrite, percent: 50}});
    assertEquals(s.progress!.percent, 50);
    s = reduce(s, {type: 'complete'});
    assertEquals(s.phase, 'done');
  });

  test('error then reset returns to a usable state', () => {
    let s = reduce(flashing(), {type: 'error', error: FlashError.kBurnFailed});
    assertEquals(s.phase, 'error');
    s = reduce(s, {type: 'reset'});
    assertTrue(s.phase === 'idle' || s.phase === 'ready');
  });

  test('removing selected device during ready drops selection', () => {
    let s = ready();  // deviceId 'id1' selected
    s = reduce(s, {type: 'devices', devices: []});  // unplugged
    assertEquals(s.deviceId, null);
    assertFalse(canFlash(s));
  });

  test('an image larger than the drive blocks flashing', () => {
    const s = ready(/*imageSize=*/ 32 * GB, /*capacity=*/ 16 * GB);
    assertTrue(imageTooLarge(s));
    assertFalse(canFlash(s));
  });

  test('an image that fits does not block flashing', () => {
    const s = ready(/*imageSize=*/ 4 * GB, /*capacity=*/ 16 * GB);
    assertFalse(imageTooLarge(s));
    assertTrue(canFlash(s));
  });

  test('an unknown image size is never reported as too large', () => {
    const s = ready(/*imageSize=*/ 0, /*capacity=*/ 16 * GB);
    assertFalse(imageTooLarge(s));
  });

  test('a Windows ISO without a partition table warns but can flash', () => {
    const s = withImage('Win11_24H2_English_x64.iso', PartitionTable.kAbsent);
    assertEquals(imageWarning(s), 'windowsImage');
    assertTrue(canFlash(s));
  });

  test('another image without a partition table warns generically', () => {
    const s = withImage('data.img', PartitionTable.kAbsent);
    assertEquals(imageWarning(s), 'noPartitionTable');
  });

  test('a Windows-named image with a partition table does not warn', () => {
    const s = withImage('windows-to-go.img', PartitionTable.kPresent);
    assertEquals(imageWarning(s), 'none');
  });

  test('an uninspected (compressed) image does not warn', () => {
    const s = withImage('win10.img.xz', PartitionTable.kUnknown);
    assertEquals(imageWarning(s), 'none');
  });

  // The burn cannot be aborted mid-flight, so a cancel request first enters
  // 'cancelling' (still writing, progress still moving) and only reaches
  // 'cancelled' when the daemon confirms the write stopped.
  test('cancel request enters cancelling and keeps progress', () => {
    let s = reduce(flashing(),
                   {type: 'progress', progress: {stage: Stage.kWrite,
                                                 percent: 42}});
    s = reduce(s, {type: 'cancelRequested'});
    assertEquals(s.phase, 'cancelling');
    assertEquals(s.progress!.percent, 42);
    assertTrue(isWriting(s.phase));
    assertFalse(canFlash(s));
  });

  test('progress keeps updating while cancelling', () => {
    let s = reduce(flashing(), {type: 'cancelRequested'});
    s = reduce(s, {type: 'progress', progress: {stage: Stage.kWrite,
                                                percent: 90}});
    assertEquals(s.phase, 'cancelling');
    assertEquals(s.progress!.percent, 90);
  });

  test('cancelled marks the write stopped and the drive removable', () => {
    const s = reduce(reduce(flashing(), {type: 'cancelRequested'}),
                     {type: 'cancelled'});
    assertEquals(s.phase, 'cancelled');
    assertEquals(s.progress, null);
    assertEquals(s.error, null);
    assertFalse(isWriting(s.phase));
  });

  test('reset after cancel returns to ready', () => {
    let s = reduce(reduce(flashing(), {type: 'cancelRequested'}),
                   {type: 'cancelled'});
    s = reduce(s, {type: 'reset'});
    assertEquals(s.phase, 'ready');
  });

  test('losing the flashed drive is detected while flashing', () => {
    assertTrue(flashDeviceLost(flashing(), []));
  });

  test('losing the drive while cancelling is still detected', () => {
    assertTrue(flashDeviceLost(reduce(flashing(), {type: 'cancelRequested'}),
                               []));
  });

  test('an unrelated device change during flash is not a loss', () => {
    assertFalse(flashDeviceLost(flashing(), [dev('id1'), dev('id2')]));
  });

  test('device changes while idle are never reported as a loss', () => {
    assertFalse(flashDeviceLost(ready(), []));
  });
});
