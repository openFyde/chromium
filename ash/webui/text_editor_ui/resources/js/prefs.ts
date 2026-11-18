// Copyright 2026 The FydeOS Authors
export type ThemeMode = 'system'|'light'|'dark';

export interface EditorPrefs {
  wordWrap: boolean;
  statusBar: boolean;
  fontFamily: string;
  fontSize: number;
  theme: ThemeMode;
  tabWidth: number;
  useSpaces: boolean;
}

const KEY = 'text-editor-prefs';
const DEFAULTS: EditorPrefs = {
  wordWrap: true, statusBar: true, fontFamily: 'monospace', fontSize: 13,
  theme: 'system', tabWidth: 4, useSpaces: true,
};

export function loadPrefs(): EditorPrefs {
  try {
    const raw = window.localStorage.getItem(KEY);
    return raw ? {...DEFAULTS, ...JSON.parse(raw)} : {...DEFAULTS};
  } catch {
    return {...DEFAULTS};
  }
}

export function savePrefs(prefs: EditorPrefs): void {
  try {
    window.localStorage.setItem(KEY, JSON.stringify(prefs));
  } catch (e) {
    console.error('savePrefs failed', e);
  }
}
