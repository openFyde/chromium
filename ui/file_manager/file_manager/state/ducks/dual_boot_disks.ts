// Copyright 2024 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import {ICON_TYPES} from '../../foreground/js/constants.js';
import {Slice} from '../../lib/base_store.js';
import type {DualBootDisk, FileData, State} from '../../state/state.js';
import {EntryType} from '../../state/state.js';

/**
 * @fileoverview Dual-boot disks slice of the store.
 *
 * Tracks FydeOS dual-boot host disk partitions detected by cros-disks.
 * These partitions are not auto-mounted but can be manually mounted by the
 * user from the Files app sidebar. Once mounted, they stay in the sidebar
 * with an eject button for unmounting.
 */

const slice = new Slice<State, State['dualBootDisks']>('dualBootDisks');
export {slice as dualBootDisksSlice};

/** Returns the navigation key for a dual-boot disk partition. */
export function dualBootDiskKey(devicePath: string): string {
  return `dual-boot://${devicePath}`;
}

/** Creates FileData for a dual-boot disk sidebar item. */
function makeDualBootFileData(
    devicePath: string, label: string, mounted: boolean): FileData {
  return {
    key: dualBootDiskKey(devicePath),
    fullPath: devicePath,
    icon: ICON_TYPES.USB,
    label: label || 'Windows Disk',
    volumeId: null,
    rootType: null,
    metadata: {} as any,
    isDirectory: true,
    type: EntryType.DUAL_BOOT_DISK,
    isRootEntry: true,
    isEjectable: mounted,
    canExpand: false,
    children: [],
    expanded: false,
    disabled: false,
  };
}

/** Action: record that a dual-boot disk partition was detected (unmounted). */
export const addDualBootDisk =
    slice.addReducer('add', addDualBootDiskReducer);

function addDualBootDiskReducer(
    currentState: State,
    payload: {devicePath: string, filePath: string, label: string}): State {
  // If already exists and mounted, don't overwrite mount state.
  const existing = currentState.dualBootDisks[payload.devicePath];
  if (existing?.volumeId) {
    return currentState;
  }
  // Preserve existing label if the new one is empty.
  const label = payload.label || existing?.label || 'Windows Disk';
  const disk: DualBootDisk = {
    devicePath: payload.devicePath,
    filePath: payload.filePath || payload.devicePath,
    label,
  };
  const key = dualBootDiskKey(payload.devicePath);
  const fileData = makeDualBootFileData(payload.devicePath, disk.label, false);
  return {
    ...currentState,
    dualBootDisks: {
      ...currentState.dualBootDisks,
      [payload.devicePath]: disk,
    },
    allEntries: {
      ...currentState.allEntries,
      [key]: fileData,
    },
  };
}

/** Action: remove a dual-boot disk partition entirely. */
export const removeDualBootDisk =
    slice.addReducer('remove', removeDualBootDiskReducer);

function removeDualBootDiskReducer(
    currentState: State, payload: {devicePath: string}): State {
  const next = {...currentState.dualBootDisks};
  delete next[payload.devicePath];
  const nextAllEntries = {...currentState.allEntries};
  delete nextAllEntries[dualBootDiskKey(payload.devicePath)];
  return {
    ...currentState,
    dualBootDisks: next,
    allEntries: nextAllEntries,
  };
}

/** Action: mark a dual-boot disk as mounted. */
export const mountDualBootDisk =
    slice.addReducer('mount', mountDualBootDiskReducer);

function mountDualBootDiskReducer(
    currentState: State,
    payload: {devicePath: string, volumeId: string, mountPath: string}): State {
  const existing = currentState.dualBootDisks[payload.devicePath];
  if (!existing) {
    return currentState;
  }
  const updated: DualBootDisk = {
    ...existing,
    volumeId: payload.volumeId,
    mountPath: payload.mountPath,
  };
  const key = dualBootDiskKey(payload.devicePath);
  const fileData = makeDualBootFileData(
      payload.devicePath, existing.label, true);
  return {
    ...currentState,
    dualBootDisks: {
      ...currentState.dualBootDisks,
      [payload.devicePath]: updated,
    },
    allEntries: {
      ...currentState.allEntries,
      [key]: fileData,
    },
  };
}

/** Action: mark a dual-boot disk as unmounted. */
export const unmountDualBootDisk =
    slice.addReducer('unmount', unmountDualBootDiskReducer);

function unmountDualBootDiskReducer(
    currentState: State, payload: {devicePath: string}): State {
  const existing = currentState.dualBootDisks[payload.devicePath];
  if (!existing) {
    return currentState;
  }
  const updated: DualBootDisk = {
    ...existing,
    volumeId: undefined,
    mountPath: undefined,
  };
  const key = dualBootDiskKey(payload.devicePath);
  const fileData = makeDualBootFileData(
      payload.devicePath, existing.label, false);
  return {
    ...currentState,
    dualBootDisks: {
      ...currentState.dualBootDisks,
      [payload.devicePath]: updated,
    },
    allEntries: {
      ...currentState.allEntries,
      [key]: fileData,
    },
  };
}
