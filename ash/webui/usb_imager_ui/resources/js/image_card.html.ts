// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {t} from './i18n.js';
import type {ImageCardElement} from './image_card.js';

export function getHtml(this: ImageCardElement) {
  return html`
    <div class="card">
      ${
      this.hasImage_() ? html`
        <div class="name">${this.imageName_()}</div>
        <div class="size">${this.imageSize_()}</div>
        ${
          this.warning_() ?
              html`<div class="warning">${this.warning_()}</div>` :
              ''}` :
                         html`
        <div class="placeholder">${t('imagePlaceholder')}</div>`}
    </div>`;
}
