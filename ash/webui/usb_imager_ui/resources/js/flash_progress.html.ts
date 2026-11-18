// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {FlashProgressElement} from './flash_progress.js';

export function getHtml(this: FlashProgressElement) {
  return html`
    <p class="status ${this.toneClass_()}">${this.statusText_()}</p>
    ${
      this.showBar_() ? html`
      <div class="bar">
        <div class="fill" style="width: ${this.fillWidth_()}"></div>
      </div>` :
                        ''}`;
}
