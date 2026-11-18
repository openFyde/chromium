// Copyright 2026 The FydeOS Authors

// True only for an unmodified Tab (or Shift+Tab outdent) meant to indent text.
// Ctrl/Alt/Meta+Tab are tab-switching or system shortcuts and must never edit
// the document.
export function isIndentTabKey(
    e: Pick<KeyboardEvent, 'key'|'ctrlKey'|'altKey'|'metaKey'>): boolean {
  return e.key === 'Tab' && !e.ctrlKey && !e.altKey && !e.metaKey;
}
