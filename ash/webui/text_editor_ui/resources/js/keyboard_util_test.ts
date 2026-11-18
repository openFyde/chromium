// Copyright 2026 The FydeOS Authors
import {isIndentTabKey} from 'chrome://text-editor/js/keyboard_util.js';
import {assertFalse, assertTrue} from 'chrome://webui-test/chai_assert.js';

function key(overrides: Partial<KeyboardEvent> = {}): KeyboardEvent {
  return new KeyboardEvent('keydown', {key: 'Tab', ...overrides});
}

suite('KeyboardUtil', () => {
  test('plain Tab (and Shift+Tab outdent) are indentation keys', () => {
    assertTrue(isIndentTabKey(key()));
    assertTrue(isIndentTabKey(key({shiftKey: true})));
  });

  test('non-Tab keys are not indentation keys', () => {
    assertFalse(isIndentTabKey(key({key: 'a'})));
    assertFalse(isIndentTabKey(key({key: 'Enter'})));
  });

  test('modified Tab never edits the document', () => {
    assertFalse(isIndentTabKey(key({ctrlKey: true})));
    assertFalse(isIndentTabKey(key({ctrlKey: true, shiftKey: true})));
    assertFalse(isIndentTabKey(key({altKey: true})));
    assertFalse(isIndentTabKey(key({metaKey: true})));
  });
});
