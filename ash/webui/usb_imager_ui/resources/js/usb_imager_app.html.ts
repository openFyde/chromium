// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {t} from './i18n.js';
import type {UsbImagerAppElement} from './usb_imager_app.js';

export function getHtml(this: UsbImagerAppElement) {
  return html`
    <h1>${t('appName')}</h1>

    <div class="board">
      <step-row index="1" icon="disc" label=${t('stepImage')}>
        <cros-button slot="action" class="row-action"
            button-style=${this.state_.image ? 'secondary' : 'primary'}
            label=${this.state_.image ? t('changeImage') : t('chooseImage')}
            .disabled=${this.isWriting_()}
            @click=${this.onPickImage_}></cros-button>
        <image-card .state=${this.state_}></image-card>
      </step-row>

      <step-row index="2" icon="usb" label=${t('stepDevice')} last>
        <device-card
            .devices=${this.state_.devices}
            .selectedId=${this.state_.deviceId}
            .disabled=${this.isWriting_()}
            @select-device=${this.onSelectDevice_}></device-card>
        <!-- Always present with a reserved height so the status strip's
             appearance does not push the Flash button away from the drive
             field: the gap below the drive is constant across the flow. -->
        <div class="progress-slot">
          ${
      this.isActive_() ? html`
          <flash-progress .state=${this.state_}></flash-progress>` :
                         ''}
        </div>
      </step-row>
    </div>

    <flash-card .state=${this.state_}
        @flash=${this.onFlash_}
        @cancel=${this.onCancel_}
        @reset=${this.onReset_}></flash-card>`;
}
