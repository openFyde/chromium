// Copyright 2026 The FydeOS Authors
import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {GotoDialogElement} from './goto_dialog.js';
import {t} from './i18n.js';

export function getHtml(this: GotoDialogElement) {
  return html`
      <app-modal ?open=${this.open_} @modal-close=${() => this.open_ = false}>
        <span slot="title">${t('gotoTitle')}</span>
        <div slot="body">
          <input id="ln" type="number" min="1" placeholder=${t('gotoPlaceholder')}
              @keydown=${this.onKeyDown_}>
        </div>
        <div slot="actions">
          <cros-button button-style="secondary" label=${t('btnCancel')}
              @click=${() => this.open_ = false}></cros-button>
          <cros-button button-style="primary" label=${t('gotoGo')}
              @click=${this.submit_}></cros-button>
        </div>
      </app-modal>`;
}
