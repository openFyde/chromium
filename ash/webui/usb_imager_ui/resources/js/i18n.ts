// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview
 * Minimal in-bundle i18n for the USB Imager SWA, mirroring
 * ash/webui/text_editor_ui/resources/js/i18n.ts: strings live in the bundle
 * and the language is picked once from the browser/system UI locale
 * (zh -> Chinese, else English).  No build-time grit plumbing; auto-follows
 * the FydeOS UI language.
 *
 * Strings with runtime values use $1/$2 placeholders and are resolved with
 * tf() rather than t().
 */

type Lang = 'en'|'zh';

const EN = {
  appName: 'Imager',

  stepImage: 'Image',
  chooseImage: 'Choose image',
  changeImage: 'Change',
  imagePlaceholder: 'Choose an image',

  stepDevice: 'Device',
  insertDrive: 'Insert a USB drive',

  btnFlash: 'Flash',
  btnCancel: 'Cancel',
  btnContinue: 'Continue',
  btnFlashAnother: 'Flash another',

  writing: 'Writing…',
  verifying: 'Verifying…',
  stopping: 'Stopping…',
  stoppingHint: 'The write is stopping. Don\'t remove the drive yet.',
  // $1 = phase label (already ends with an ellipsis), $2 = percent
  progressLine: '$1 $2%',
  successMsg: 'Image flashed successfully!',

  // $1 = device label, $2 = capacity
  confirmErase: 'This will erase everything on $1 ($2). Continue?',
  unknownDevice: 'this device',
  unknownSize: 'unknown size',

  // $1 = image size, $2 = drive capacity
  imageTooLarge:
      'This image ($1) is larger than the selected drive ($2). Choose a ' +
      'bigger drive or a smaller image.',

  // Shown under the picked image when its first sectors have no partition
  // table.
  warnWindowsImage:
      'This looks like a Windows installer ISO. Windows ISOs have no ' +
      'partition table, so a drive flashed from one will not boot. Use ' +
      'Rufus or Ventoy to make Windows install media.',
  warnNoPartitionTable:
      'This image has no partition table, so the drive may not be ' +
      'recognised or bootable.',

  cancelledMsg:
      'Cancelled. The drive is safe to remove, but needs flashing again ' +
      'before use.',

  errUnmountFailed:
      'Couldn\'t unmount the drive. Close apps using it and try again.',
  errDeviceGone: 'The drive was removed.',
  errBadImage: 'The image file couldn\'t be read.',
  errBurnFailed: 'Flashing failed.',
  errGeneric: 'An error occurred.',
} as const;

export type StringKey = keyof typeof EN;

const ZH: Record<StringKey, string> = {
  appName: 'Imager',

  stepImage: '镜像',
  chooseImage: '选择镜像',
  changeImage: '更改',
  imagePlaceholder: '请选择镜像文件',

  stepDevice: '设备',
  insertDrive: '请插入 U 盘',

  btnFlash: '开始烧录',
  btnCancel: '取消',
  btnContinue: '继续',
  btnFlashAnother: '再烧录一个',

  writing: '正在写入…',
  verifying: '正在校验…',
  stopping: '正在停止…',
  stoppingHint: '写入即将停止，请勿拔出驱动器。',
  progressLine: '$1 $2%',
  successMsg: '镜像烧录成功！',

  confirmErase: '这将清除 $1（$2）上的所有数据。是否继续？',
  unknownDevice: '该设备',
  unknownSize: '容量未知',

  imageTooLarge: '该镜像（$1）大于所选驱动器（$2）。请换用容量更大的驱动器，' +
      '或选择更小的镜像。',

  warnWindowsImage: '这似乎是 Windows 安装 ISO。Windows ISO 没有分区表，烧录后的 U 盘无法启动。' +
      '请使用 Rufus 或 Ventoy 制作 Windows 安装盘。',
  warnNoPartitionTable: '该镜像没有分区表，烧录后的 U 盘可能无法被识别或启动。',

  cancelledMsg: '已取消。驱动器可以安全拔出，但需重新烧录后才能使用。',

  errUnmountFailed: '无法卸载该驱动器。请关闭正在使用它的应用后重试。',
  errDeviceGone: '驱动器已被移除。',
  errBadImage: '无法读取该镜像文件。',
  errBurnFailed: '烧录失败。',
  errGeneric: '发生错误。',
};

function detectLang(): Lang {
  const loc = (navigator.language || 'en').toLowerCase();
  return loc.startsWith('zh') ? 'zh' : 'en';
}

const STRINGS: Record<Lang, Record<StringKey, string>> = {en: EN, zh: ZH};
const LANG: Lang = detectLang();

export function t(key: StringKey): string {
  return STRINGS[LANG][key];
}

/** Resolves a string containing $1/$2/... placeholders with |args|. */
export function tf(key: StringKey, ...args: string[]): string {
  return t(key).replace(/\$(\d)/g, (match, index) => {
    const arg = args[Number(index) - 1];
    return arg === undefined ? match : arg;
  });
}
