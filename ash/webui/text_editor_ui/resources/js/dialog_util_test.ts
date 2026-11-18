// Copyright 2026 The FydeOS Authors
import {clampFontSize, parseLine} from 'chrome://text-editor/js/dialog_util.js';
import {assertEquals, assertTrue} from 'chrome://webui-test/chai_assert.js';

suite('dialog_util', () => {
  test('clampFontSize clamps and rounds', () => {
    assertEquals(8, clampFontSize(2));
    assertEquals(48, clampFontSize(999));
    assertEquals(13, clampFontSize(13.4));
    assertEquals(8, clampFontSize(NaN));
  });
  test('parseLine returns positive ints or null', () => {
    assertEquals(42, parseLine('42'));
    assertEquals(null, parseLine('0'));
    assertEquals(null, parseLine('-3'));
    assertEquals(null, parseLine('abc'));
    assertTrue(parseLine('') === null);
  });
});
