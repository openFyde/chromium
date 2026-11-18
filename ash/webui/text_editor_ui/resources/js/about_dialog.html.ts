// Copyright 2026 The FydeOS Authors
import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {AboutDialogElement} from './about_dialog.js';
import {t} from './i18n.js';

export function getHtml(this: AboutDialogElement) {
  return html`
      <app-modal ?open=${this.open_} @modal-close=${this.close_}>
        <span slot="title">${t('menuAbout')}</span>
        <div slot="body">
          <div class="name">${t('appName')}</div>
          <div class="tagline">${t('aboutTagline')}</div>
          <div class="copyright">© 2026 FydeOS</div>
        </div>
        <div slot="actions">
          <cros-button button-style="primary" label=${t('btnOk')}
              @click=${this.close_}></cros-button>
        </div>
      </app-modal>`;
}
