// Copyright 2026 The FydeOS Authors
import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {FontDialogElement} from './font_dialog.js';
import {t} from './i18n.js';

export function getHtml(this: FontDialogElement) {
  return html`
      <app-modal ?open=${this.open_} @modal-close=${() => this.open_ = false}>
        <span slot="title">${t('fontTitle')}</span>
        <div slot="body">
          <div class="row">
            <label>${t('fontFamily')}</label>
            <select @change=${this.onFamily_}>
              ${this.families_().map(f => html`<option value=${f}
                  ?selected=${f === this.family_}>${f}</option>`)}
            </select>
          </div>
          <div class="row">
            <label>${t('fontSize')}</label>
            <div class="stepper">
              <button @click=${() => this.bump_(-1)}>−</button>
              <input type="number" min="8" max="48" .value=${String(this.size_)}
                  @input=${this.onSize_}>
              <button @click=${() => this.bump_(1)}>＋</button>
            </div>
          </div>
          <div class="preview"
              style="font-family:${this.family_};font-size:${this.size_}px;">
            ${t('fontPreview')}
          </div>
        </div>
        <div slot="actions">
          <cros-button button-style="secondary" label=${t('btnCancel')}
              @click=${() => this.open_ = false}></cros-button>
          <cros-button button-style="primary" label=${t('btnOk')}
              @click=${this.apply_}></cros-button>
        </div>
      </app-modal>`;
}
