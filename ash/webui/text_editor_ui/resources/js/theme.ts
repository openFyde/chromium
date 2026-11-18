// Copyright 2026 The FydeOS Authors
import {ColorChangeUpdater} from 'chrome://resources/cr_components/color_change_listener/colors_css_updater.js';

import {ThemeMode} from './prefs.js';

// Applies a theme to <html> via a `data-theme` attribute and `color-scheme`.
// `system` follows the OS light/dark setting; `light`/`dark` pin the editor
// surface regardless.
//
// Why this is more than a matchMedia query: on ChromeOS two things get in the
// way. The WebUI `prefers-color-scheme` media query is stale on first paint --
// it can report light while the system is already dark. And the CrOS design
// tokens in chrome://theme/colors.css that paint the app chrome do not refresh
// on their own when the system theme changes, because this plain
// WebUIController has no Mojo pipe to receive the colour-change notification.
// So the effective light/dark is read from the CrOS tokens (correct on load,
// and kept fresh below) instead of the flaky media query, and
// prefers-color-scheme is used only as a live trigger: on each change we
// re-pull colors.css so the chrome tokens follow the system, then re-read.
export class ThemeController {
  private mode_: ThemeMode = 'system';
  private mql_ = window.matchMedia('(prefers-color-scheme: dark)');
  private onChange_: () => void;

  constructor(onChange: () => void = () => {}) {
    this.onChange_ = onChange;
    this.mql_.addEventListener('change', () => void this.onSystemThemeChanged_());
  }

  get mode(): ThemeMode { return this.mode_; }

  setMode(mode: ThemeMode): void {
    this.mode_ = mode;
    this.apply_();
    this.onChange_();
  }

  // The effective theme actually shown.
  get effective(): 'light'|'dark' {
    if (this.mode_ === 'system') {
      return this.systemIsDark_() ? 'dark' : 'light';
    }
    return this.mode_;
  }

  // The OS theme changed. Re-pull colors.css so the chrome tokens track the
  // system -- the browser regenerates it from the live ColorProvider on each
  // fetch -- then re-apply. Done regardless of mode: the chrome always follows
  // the system even when the editor surface is pinned to light or dark.
  private async onSystemThemeChanged_(): Promise<void> {
    await ColorChangeUpdater.forDocument().refreshColorsCss();
    this.apply_();
    this.onChange_();
  }

  private apply_(): void {
    const root = document.documentElement;
    // The mode, as distinct from the effective theme below: 'system' resolves
    // to light or dark, so data-theme alone cannot say whether the user asked
    // for this or the OS did. The stylesheet needs to know, because pinning a
    // theme has to repaint the app chrome as well as the editor.
    //
    // This has to be set *before* `effective` is read. Pinning overrides the
    // CrOS surface token, and `effective` reads that same token to work out
    // what the system is doing -- so while the outgoing pin is still in force
    // it answers with the pinned theme rather than the system's. Leaving a pin
    // for 'system' would then move the chrome to the system theme and leave
    // the editor on the one being abandoned.
    root.setAttribute('data-theme-mode', this.mode_);
    const eff = this.effective;
    root.setAttribute('data-theme', eff);
    root.style.colorScheme = eff;
  }

  // Reads the effective system theme from the CrOS surface token, which is
  // near-black in dark mode and near-white in light mode. Correct on first
  // paint, unlike prefers-color-scheme. Falls back to the media query only if
  // the token cannot be read.
  private systemIsDark_(): boolean {
    const raw = getComputedStyle(document.documentElement)
                    .getPropertyValue('--cros-sys-app_base')
                    .trim();
    const hex = /^#([0-9a-f]{6})/i.exec(raw)?.[1];
    if (hex === undefined) {
      return this.mql_.matches;
    }
    const n = parseInt(hex, 16);
    const r = (n >> 16) & 0xff;
    const g = (n >> 8) & 0xff;
    const b = n & 0xff;
    // Rec. 601 luma; below mid-grey means a dark surface.
    return (0.299 * r + 0.587 * g + 0.114 * b) < 128;
  }
}
