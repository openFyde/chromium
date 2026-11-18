// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {t} from './i18n.js';
import type {ConfirmDialogElement} from './confirm_dialog.js';

export function getHtml(this: ConfirmDialogElement) {
  return html`
    <div class="backdrop" @click=${this.onBackdropClick_}>
      <div class="card" role="dialog" aria-modal="true"
          @click=${(e: Event) => e.stopPropagation()}>
        <p class="message">${this.message_}</p>
        <div class="actions">
          <cros-button button-style="secondary" label=${t('btnCancel')}
              @click=${() => this.choose_(false)}></cros-button>
          <cros-button button-style="primary" label=${t('btnContinue')}
              @click=${() => this.choose_(true)}></cros-button>
        </div>
      </div>
    </div>`;
}
