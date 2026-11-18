// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {StepRowElement} from './step_row.js';

export function getHtml(this: StepRowElement) {
  return html`
    <div class="rail">
      <div class="badge">${this.index}</div>
      <div class="line"></div>
    </div>
    <div>
      <div class="header">
        ${
      this.iconDef_() ? html`
        <svg class="step-icon" viewBox=${this.iconDef_()!.viewBox} fill="none"
            stroke-width=${this.iconDef_()!.strokeWidth}
            stroke-linecap=${this.iconDef_()!.linecap} aria-hidden="true">
          <path d=${this.iconDef_()!.body} stroke="currentColor"></path>
          <path d=${this.iconDef_()!.accent}
              stroke="var(--imager-brand)"></path>
        </svg>` :
                        ''}
        <span class="label">${this.label}</span>
        <span class="spacer"></span>
        <slot name="action"></slot>
      </div>
      <div class="content"><slot></slot></div>
    </div>`;
}
