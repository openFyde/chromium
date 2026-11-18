// Copyright 2026 The FydeOS Authors
import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import 'chrome://resources/cros_components/icon_button/icon-button.js';
import './app_menu.js';

import {AppMenuElement} from './app_menu.js';
import {StringKey} from './i18n.js';
import {ThemeMode} from './prefs.js';
import {getHtml} from './top_bar.html.js';

// 24x24 material icon paths.
const ICON = {
  add: 'M19 13h-6v6h-2v-6H5v-2h6V5h2v6h6v2z',
  open: 'M20 6h-8l-2-2H4c-1.1 0-1.99.9-1.99 2L2 18c0 1.1.9 2 2 2h16c1.1 0 ' +
      '2-.9 2-2V8c0-1.1-.9-2-2-2zm0 12H4V8h16v10z',
  save: 'M17 3H5c-1.11 0-2 .9-2 2v14c0 1.1.89 2 2 2h14c1.1 0 2-.9 2-2V7l-4-4z' +
      'm-5 16c-1.66 0-3-1.34-3-3s1.34-3 3-3 3 1.34 3 3-1.34 3-3 3zm3-10H5V5h10v4z',
  more: 'M12 8c1.1 0 2-.9 2-2s-.9-2-2-2-2 .9-2 2 .9 2 2 2zm0 2c-1.1 0-2 .9-2 ' +
      '2s.9 2 2 2 2-.9 2-2-.9-2-2-2zm0 6c-1.1 0-2 .9-2 2s.9 2 2 2 2-.9 2-2-.9-2-2-2z',
};

interface ToolbarAction {
  action: string;
  labelKey: StringKey;
  path: string;
}

const TOOLBAR_ACTIONS: ToolbarAction[] = [
  {action: 'new', labelKey: 'menuNew', path: ICON.add},
  {action: 'open', labelKey: 'menuOpen', path: ICON.open},
  {action: 'save', labelKey: 'menuSave', path: ICON.save},
];

export class TopBarElement extends CrLitElement {
  static get is() { return 'top-bar' as const; }

  static override styles: CSSResultGroup = css`
      .bar {
        display: flex; align-items: center; gap: 2px; padding: 4px 8px;
        background: var(--cros-sys-app_base);
        border-bottom: 1px solid var(--cros-sys-separator);
      }
      .spacer { flex: 1; }
      svg { width: 20px; height: 20px; fill: currentColor;
        color: var(--cros-sys-on_surface); }`;

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      wordWrap: {type: Boolean},
      theme: {type: String},
      indent: {type: String},
    };
  }

  accessor wordWrap: boolean = true;
  accessor theme: ThemeMode = 'system';
  accessor indent: string = '4';

  protected toggleMenu_(): void {
    const menu = this.shadowRoot.querySelector<AppMenuElement>('#menu')!;
    menu.anchorEl = this.shadowRoot.querySelector<HTMLElement>('#menuBtn');
    menu.open = !menu.open;
  }

  protected toolbarActions_(): ToolbarAction[] {
    return TOOLBAR_ACTIONS;
  }

  protected moreIconPath_(): string {
    return ICON.more;
  }
}

declare global {
  interface HTMLElementTagNameMap { 'top-bar': TopBarElement; }
}

customElements.define(TopBarElement.is, TopBarElement);
