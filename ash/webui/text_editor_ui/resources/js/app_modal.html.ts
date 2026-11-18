// Copyright 2026 The FydeOS Authors
import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {AppModalElement} from './app_modal.js';

export function getHtml(this: AppModalElement) {
  return html`
      <div class="backdrop" @mousedown=${this.close}>
        <div class="card" @mousedown=${(e: Event) => e.stopPropagation()}>
          <div class="title"><slot name="title"></slot></div>
          <div class="body"><slot name="body"></slot></div>
          <div class="actions"><slot name="actions"></slot></div>
        </div>
      </div>`;
}
