// Copyright 2026 The FydeOS Authors
import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {TopBarElement} from './top_bar.js';
import {t} from './i18n.js';

export function getHtml(this: TopBarElement) {
  return html`
      <div class="bar">
        ${this.toolbarActions_().map(b => html`
          <cros-icon-button .buttonStyle=${'floating'} aria-label=${t(b.labelKey)}
              title=${t(b.labelKey)}
              @click=${() => this.fire('menu-action', b.action)}>
            <svg slot="icon" viewBox="0 0 24 24"><path d=${b.path}></path></svg>
          </cros-icon-button>`)}
        <span class="spacer"></span>
        <cros-icon-button id="menuBtn" .buttonStyle=${'floating'}
            aria-label=${t('menuMore')} title=${t('menuMore')}
            aria-haspopup="menu"
            @click=${this.toggleMenu_}>
          <svg slot="icon" viewBox="0 0 24 24"><path d=${
              this.moreIconPath_()}></path></svg>
        </cros-icon-button>
        <app-menu id="menu" .wordWrap=${this.wordWrap} .theme=${this.theme}
            .indent=${this.indent}></app-menu>
      </div>`;
}
