// Copyright 2026 The FydeOS Authors
import {looksBinary} from 'chrome://text-editor/js/binary.js';
import {assertEquals} from 'chrome://webui-test/chai_assert.js';

function bytes(...values: number[]): Uint8Array {
  return new Uint8Array(values);
}

/** The ASCII bytes of `s`. */
function ascii(s: string): Uint8Array {
  return new Uint8Array(Array.from(s, c => c.charCodeAt(0)));
}

function concat(...parts: Uint8Array[]): Uint8Array {
  const out = new Uint8Array(parts.reduce((n, p) => n + p.length, 0));
  let at = 0;
  for (const part of parts) {
    out.set(part, at);
    at += part.length;
  }
  return out;
}

suite('binary', () => {
  test('plain text is not binary', () => {
    assertEquals(false, looksBinary(ascii('hello world\nsecond line\n')));
  });

  test('tabs and CRLF are text', () => {
    assertEquals(false, looksBinary(ascii('a\tb\r\nc\r\n')));
  });

  test('a NUL byte marks content as binary', () => {
    assertEquals(true, looksBinary(concat(ascii('text'), bytes(0), ascii('more'))));
  });

  test('dense control bytes are binary even without a NUL', () => {
    assertEquals(true, looksBinary(bytes(0x01, 0x02, 0x03, 0x04, 0x05, 0x06)));
  });

  test('a stray control byte in real text is tolerated', () => {
    // One 0x01 in a long ASCII line stays under the 10% threshold.
    assertEquals(
        false, looksBinary(concat(ascii('a normal sentence'), bytes(0x01))));
  });

  // Regression: text in a legacy encoding is still text. Judging the UTF-8
  // decoding used to call these binary, which locked users out of the very
  // files the encoding picker exists to rescue.
  test('Big5 Chinese is not binary', () => {
    // 中文測試 in Big5.
    assertEquals(
        false, looksBinary(bytes(0xA4, 0xA4, 0xA4, 0xE5, 0xB4, 0xFA, 0xB8, 0xD5)));
  });

  test('Shift-JIS is not binary', () => {
    // 日本語 in Shift-JIS.
    assertEquals(false, looksBinary(bytes(0x93, 0xFA, 0x96, 0x7B, 0x8C, 0xEA)));
  });

  test('high bytes alone never make a file binary', () => {
    const highBytes = new Uint8Array(256).fill(0xA4);
    assertEquals(false, looksBinary(highBytes));
  });

  // Regression: UTF-16 spells ASCII with a NUL in every other byte, so the
  // BOM has to be honoured before the NUL rule or these never open.
  test('UTF-16LE with a BOM is not binary', () => {
    assertEquals(
        false,
        looksBinary(concat(bytes(0xFF, 0xFE), bytes(0x68, 0x00, 0x69, 0x00))));
  });

  test('UTF-16BE with a BOM is not binary', () => {
    assertEquals(
        false,
        looksBinary(concat(bytes(0xFE, 0xFF), bytes(0x00, 0x68, 0x00, 0x69))));
  });

  test('UTF-8 BOM is not binary', () => {
    assertEquals(
        false, looksBinary(concat(bytes(0xEF, 0xBB, 0xBF), ascii('hello'))));
  });

  test('empty content is not binary', () => {
    assertEquals(false, looksBinary(new Uint8Array()));
  });

  test('only the prefix is sampled', () => {
    // A NUL past the 8KB sample window is not detected (acceptable: the prefix
    // classifies; this keeps the check cheap on huge files).
    const long = concat(new Uint8Array(8000).fill(0x61), bytes(0));
    assertEquals(false, looksBinary(long));
  });
});
