// Copyright 2026 The FydeOS Authors
import {buildRegExp, findMatches, pickMatch} from 'chrome://text-editor/js/search.js';
import {assertEquals} from 'chrome://webui-test/chai_assert.js';

suite('search', () => {
  test('plain query is escaped and case-insensitive by default', () => {
    const re = buildRegExp(
        'a.b', {caseSensitive: false, wholeWord: false, regex: false})!;
    // "a.b" is literal, so the regex "." must not match "axb".
    assertEquals(1, findMatches('axb a.b', re).length);
  });

  test('caseSensitive drops the i flag', () => {
    const re = buildRegExp(
        'ab', {caseSensitive: true, wholeWord: false, regex: false})!;
    assertEquals(1, findMatches('AB ab', re).length);
  });

  test('wholeWord wraps the pattern in word boundaries', () => {
    const re = buildRegExp(
        'cat', {caseSensitive: false, wholeWord: true, regex: false})!;
    assertEquals(1, findMatches('cat category', re).length);
  });

  test('regex mode uses the pattern verbatim; invalid → null', () => {
    const re = buildRegExp(
        '\\d', {caseSensitive: false, wholeWord: false, regex: true})!;
    assertEquals(2, findMatches('a1b2', re).length);
    assertEquals(null, buildRegExp(
        '(', {caseSensitive: false, wholeWord: false, regex: true}));
  });

  test('empty query → null', () => {
    assertEquals(null, buildRegExp(
        '', {caseSensitive: false, wholeWord: false, regex: false}));
  });

  test('pickMatch finds next/prev with wrap-around', () => {
    const m = [{start: 0, end: 1}, {start: 5, end: 6}, {start: 9, end: 10}];
    assertEquals(2, pickMatch(m, 5, true));    // next at/after caret 5
    assertEquals(0, pickMatch(m, 9, true));    // wrap forward
    assertEquals(0, pickMatch(m, 5, false));   // prev before caret 5
    assertEquals(2, pickMatch(m, 0, false));   // wrap backward
    assertEquals(-1, pickMatch([], 0, true));
  });
});
