// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {t} from './i18n.js';
import type {FlashCardElement} from './flash_card.js';

export function getHtml(this: FlashCardElement) {
  return html`
    <confirm-dialog></confirm-dialog>
    ${
      this.tooLarge_() && !this.writing_() && !this.terminal_() ?
          html`<p class="warning">${this.tooLargeMessage_()}</p>` :
          ''}
    <div class="actions">
      ${
      this.writing_() ? html`
        <cros-button label=${t('btnCancel')}
            .disabled=${this.cancelling_()}
            @click=${this.onCancel_}></cros-button>` :
      this.terminal_() ? html`
        <cros-button label=${t('btnFlashAnother')}
            @click=${this.onReset_}></cros-button>` :
                         html`
        <cros-button label=${t('btnFlash')}
            .disabled=${!this.canFlash_()}
            @click=${this.onFlash_}></cros-button>`}
    </div>`;
}
