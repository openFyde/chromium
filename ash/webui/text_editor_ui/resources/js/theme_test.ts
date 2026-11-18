// Copyright 2026 The FydeOS Authors
import {ThemeController} from 'chrome://text-editor/js/theme.js';
import {assertEquals} from 'chrome://webui-test/chai_assert.js';

// The stylesheet keys the app chrome off data-theme-mode and the editor
// surface off data-theme, so both attributes have to be right: pinning a theme
// repaints the whole window, while "system" leaves the CrOS dynamic colours
// alone. data-theme alone cannot express that -- in system mode it already
// resolves to light or dark.
suite('theme', () => {
  const root = document.documentElement;
  let saved: {theme: string|null, mode: string|null, scheme: string};

  setup(() => {
    saved = {
      theme: root.getAttribute('data-theme'),
      mode: root.getAttribute('data-theme-mode'),
      scheme: root.style.colorScheme,
    };
  });

  teardown(() => {
    if (saved.theme === null) {
      root.removeAttribute('data-theme');
    } else {
      root.setAttribute('data-theme', saved.theme);
    }
    if (saved.mode === null) {
      root.removeAttribute('data-theme-mode');
    } else {
      root.setAttribute('data-theme-mode', saved.mode);
    }
    root.style.colorScheme = saved.scheme;
  });

  test('pinning light marks the mode as well as the theme', () => {
    const controller = new ThemeController();
    controller.setMode('light');
    assertEquals('light', root.getAttribute('data-theme'));
    assertEquals('light', root.getAttribute('data-theme-mode'));
    assertEquals('light', root.style.colorScheme);
  });

  test('pinning dark marks the mode as well as the theme', () => {
    const controller = new ThemeController();
    controller.setMode('dark');
    assertEquals('dark', root.getAttribute('data-theme'));
    assertEquals('dark', root.getAttribute('data-theme-mode'));
    assertEquals('dark', root.style.colorScheme);
  });

  // The distinction the chrome depends on: in system mode data-theme still
  // resolves to light or dark, but the mode must say "system" so the
  // stylesheet leaves the CrOS tokens as the browser generated them.
  test('system mode resolves the theme but does not pin it', () => {
    const controller = new ThemeController();
    controller.setMode('system');
    assertEquals('system', root.getAttribute('data-theme-mode'));
    const resolved = root.getAttribute('data-theme');
    if (resolved !== 'light' && resolved !== 'dark') {
      throw new Error(`data-theme is ${resolved}; want light or dark`);
    }
    assertEquals(resolved, root.style.colorScheme);
  });

  test('switching away from a pin updates both attributes', () => {
    const controller = new ThemeController();
    controller.setMode('dark');
    controller.setMode('light');
    assertEquals('light', root.getAttribute('data-theme'));
    assertEquals('light', root.getAttribute('data-theme-mode'));
  });
});
