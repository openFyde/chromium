// Copyright 2026 The FydeOS Authors
import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {t} from './i18n.js';
import type {StatusBarElement} from './status_bar.js';

export function getHtml(this: StatusBarElement) {
  return html`
      <span>${t('statusLn')} ${this.line}, ${t('statusCol')} ${this.column}</span>
      <select aria-label=${t('fieldIndent')} @change=${this.onIndent_}>
        ${this.indentOptions_().map(o => html`
          <option value=${o.value} ?selected=${o.value === this.indent}>
            ${o.label}</option>`)}
      </select>
      <select aria-label=${t('statusEncoding')} @change=${this.onEncoding_}>
        ${this.encodingOptions_().map(o => html`
          <option value=${o.value} ?selected=${o.value === this.encoding}>
            ${o.label}</option>`)}
      </select>
      <select aria-label=${t('statusEol')} @change=${this.onEol_}>
        ${this.eolOptions_().map(o => html`
          <option value=${o.value} ?selected=${o.value === this.eol}>
            ${o.label}</option>`)}
      </select>`;
}
