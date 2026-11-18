// Copyright 2026 The FydeOS Authors
import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ConfirmDialogElement} from './confirm_dialog.js';
import {t} from './i18n.js';

export function getHtml(this: ConfirmDialogElement) {
  return html`
      <app-modal ?open=${this.open_}
          @modal-close=${() => this.choose_('cancel')}>
        <span slot="title">${t('confirmTitle')}</span>
        <div slot="body">${this.message_}</div>
        <div slot="actions">
          <cros-button button-style="secondary" label=${t('btnCancel')}
              @click=${() => this.choose_('cancel')}></cros-button>
          <cros-button button-style="secondary" label=${t('confirmDontSave')}
              @click=${() => this.choose_('dont-save')}></cros-button>
          <cros-button button-style="primary" label=${t('btnSave')}
              @click=${() => this.choose_('save')}></cros-button>
        </div>
      </app-modal>`;
}
