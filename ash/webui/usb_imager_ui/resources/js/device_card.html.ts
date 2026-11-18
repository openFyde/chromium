// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {formatCapacity} from './format.js';
import {t} from './i18n.js';
import type {DeviceCardElement} from './device_card.js';

export function getHtml(this: DeviceCardElement) {
  return html`
    ${
      this.devices.length === 0 ? html`
      <div class="card">
        <div class="placeholder">${t('insertDrive')}</div>
      </div>` :
                                  html`
      <cros-dropdown @change=${this.onChange_} .disabled=${this.disabled}>
        ${this.devices.map(d => html`
          <cros-dropdown-option value=${d.id}
              headline="${d.label} — ${formatCapacity(d.capacity)}"
              ?selected=${d.id === this.selectedId}>
          </cros-dropdown-option>`)}
      </cros-dropdown>`}`;
}
