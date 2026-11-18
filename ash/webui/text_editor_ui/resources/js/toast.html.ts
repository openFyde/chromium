// Copyright 2026 The FydeOS Authors
import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ToastElement} from './toast.js';

export function getHtml(this: ToastElement) {
  return html`<div class="toast ${this.visible_ ? 'show' : ''}">${
      this.message_}</div>`;
}
