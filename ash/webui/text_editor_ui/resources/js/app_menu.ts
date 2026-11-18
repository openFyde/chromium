// Copyright 2026 The FydeOS Authors
import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import 'chrome://resources/cros_components/menu/menu.js';
import 'chrome://resources/cros_components/menu/menu_item.js';
import 'chrome://resources/cros_components/menu/menu_separator.js';
import 'chrome://resources/cros_components/menu/sub_menu_item.js';

import {getHtml} from './app_menu.html.js';
import {t} from './i18n.js';
import {ThemeMode} from './prefs.js';

// The ⋮ overflow menu (cros-menu). Houses secondary file/search actions and the
// Word Wrap / Theme / Indent settings. Anchored by the top bar via `anchorEl`.
export class AppMenuElement extends CrLitElement {
  static get is() { return 'app-menu' as const; }

  // cros-menu sizes itself to its widest item (~108px here). Widen it to 1.8x
  // via the component's own --cros-menu-width knob, which feeds its
  // `min-width: max(--cros-menu-width, 96px)`. An id selector is needed: the
  // knob defaults to 96px on cros-menu's own :host, which outranks a bare
  // `cros-menu` type selector.
  static override styles: CSSResultGroup = css`
      #menu { --cros-menu-width: 194px; }`;

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      open: {type: Boolean},
      anchorEl: {type: Object, attribute: false},
      wordWrap: {type: Boolean},
      theme: {type: String},
      indent: {type: String},
    };
  }

  accessor open: boolean = false;
  accessor anchorEl: HTMLElement|null = null;
  accessor wordWrap: boolean = true;
  accessor theme: ThemeMode = 'system';
  accessor indent: string = '4';

  protected themeLabel_(m: ThemeMode): string {
    return m === 'system' ? t('themeSystem')
        : m === 'light' ? t('themeLight') : t('themeDark');
  }

  protected themeOptions_(): ThemeMode[] {
    return ['system', 'light', 'dark'];
  }

  protected indentOptions_(): Array<{value: string, label: string}> {
    return [
      {value: 'tab', label: t('indentTabs')},
      {value: '2', label: t('indent2')},
      {value: '4', label: t('indent4')},
      {value: '8', label: t('indent8')},
    ];
  }

  protected act_(action: string): void {
    this.fire('menu-action', action);
    this.open = false;
  }
  protected toggleWrap_ = (): void => {
    this.fire('set-word-wrap', !this.wordWrap);
  };
  protected onClosed_ = (): void => {
    this.open = false;
    this.fire('menu-close');
  };
}

declare global {
  interface HTMLElementTagNameMap { 'app-menu': AppMenuElement; }
}

customElements.define(AppMenuElement.is, AppMenuElement);
