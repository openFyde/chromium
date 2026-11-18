// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview
 * Pure wizard state machine for the USB Imager SWA.
 * Imports from the generated Mojo bindings are type-only, apart from the
 * PartitionTable enum — no DOM or Mojo runtime dependencies so the reducer
 * can be unit-tested in isolation.
 */

import {PartitionTable} from './usb_imager.mojom-webui.js';
import type {FlashError, Progress, RemovableDevice} from './usb_imager.mojom-webui.js';

export type WizardPhase =
    'idle'|'imagePicked'|'ready'|'flashing'|'cancelling'|'done'|'cancelled'|
    'error';

/** Phases in which the device is (or may still be) being written to. */
export function isWriting(phase: WizardPhase): boolean {
  return phase === 'flashing' || phase === 'cancelling';
}

/** Picked image. |size| is 0 when the file size could not be determined. */
export interface PickedImage {
  path: string;
  name: string;
  size: number;
  partitionTable: PartitionTable;
}

export interface WizardState {
  phase: WizardPhase;
  image: PickedImage|null;
  deviceId: string|null;
  devices: RemovableDevice[];
  progress: Progress|null;
  error: FlashError|null;
}

export type WizardAction =
    {type: 'devices', devices: RemovableDevice[]}|
    {type: 'imagePicked', image: PickedImage}|
    {type: 'selectDevice', id: string}|
    {type: 'flashStart'}|
    {type: 'progress', progress: Progress}|
    {type: 'complete'}|
    {type: 'cancelRequested'}|
    {type: 'cancelled'}|
    {type: 'error', error: FlashError}|
    {type: 'reset'};

export function initialState(): WizardState {
  return {
    phase: 'idle',
    image: null,
    deviceId: null,
    devices: [],
    progress: null,
    error: null,
  };
}

/**
 * Compute the stable phase for the selection cards (idle/imagePicked/ready).
 * Does not apply to active phases (flashing/cancelling/done/cancelled/error).
 */
function selectionPhase(
    image: PickedImage|null, deviceId: string|null): WizardPhase {
  if (image !== null && deviceId !== null) return 'ready';
  if (image !== null) return 'imagePicked';
  return 'idle';
}

export function reduce(state: WizardState, action: WizardAction): WizardState {
  switch (action.type) {
    case 'devices': {
      const stillPresent =
          action.devices.some((d: RemovableDevice) => d.id === state.deviceId);
      const newDeviceId = stillPresent ? state.deviceId : null;
      // Only recompute phase outside of active flash phases.
      const activePhase = isWriting(state.phase) || state.phase === 'done' ||
          state.phase === 'cancelled' || state.phase === 'error';
      const newPhase =
          activePhase ? state.phase : selectionPhase(state.image, newDeviceId);
      return {
        ...state,
        devices: action.devices,
        deviceId: newDeviceId,
        phase: newPhase,
      };
    }

    case 'imagePicked':
      return {
        ...state,
        image: action.image,
        phase: selectionPhase(action.image, state.deviceId),
      };

    case 'selectDevice':
      return {
        ...state,
        deviceId: action.id,
        phase: selectionPhase(state.image, action.id),
      };

    case 'flashStart':
      return {...state, phase: 'flashing', progress: null};

    case 'progress':
      return {...state, progress: action.progress};

    case 'complete':
      return {...state, phase: 'done', progress: null};

    // The write cannot be aborted mid-flight; keep showing progress until the
    // daemon confirms it stopped.
    case 'cancelRequested':
      return {...state, phase: 'cancelling'};

    case 'cancelled':
      return {...state, phase: 'cancelled', progress: null, error: null};

    case 'error':
      return {
        ...state,
        phase: 'error',
        error: action.error,
        progress: null,
      };

    case 'reset':
      return {
        ...state,
        phase: selectionPhase(state.image, state.deviceId),
        progress: null,
        error: null,
      };

    default:
      return state;
  }
}

/**
 * True when the picked image cannot fit on the selected drive. A size of 0
 * means "unknown" (the file could not be stat'ed) and is never reported as
 * too large.
 */
export function imageTooLarge(state: WizardState): boolean {
  const device = state.devices.find(d => d.id === state.deviceId);
  if (!state.image || !device || state.image.size <= 0) {
    return false;
  }
  return state.image.size > device.capacity;
}

export type ImageWarning = 'none'|'noPartitionTable'|'windowsImage';

const WINDOWS_IMAGE_NAME = /windows|win7|win8|win10|win11|winxp/i;

/**
 * Warning for a picked image with no partition table, which will not boot
 * after a raw write. Flashing stays allowed; the warning is advisory.
 */
export function imageWarning(state: WizardState): ImageWarning {
  if (!state.image || state.image.partitionTable !== PartitionTable.kAbsent) {
    return 'none';
  }
  return WINDOWS_IMAGE_NAME.test(state.image.name) ? 'windowsImage' :
                                                     'noPartitionTable';
}

/**
 * True when the drive currently being flashed has disappeared from |devices|.
 * Kept as a predicate (rather than a transition inside reduce) so this module
 * never has to name a FlashError value; the caller owns it.
 */
export function flashDeviceLost(
    state: WizardState, devices: RemovableDevice[]): boolean {
  return isWriting(state.phase) && state.deviceId !== null &&
      !devices.some((d: RemovableDevice) => d.id === state.deviceId);
}

/** True only when both image and device are selected and ready to flash. */
export function canFlash(state: WizardState): boolean {
  return state.phase === 'ready' && !imageTooLarge(state);
}
