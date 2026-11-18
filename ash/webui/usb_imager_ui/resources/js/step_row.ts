// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview
 * One row of the Imager screen: the numbered badge, the connector rail, the
 * step header (icon + label + an optional right-aligned action), and a slot
 * for the row's card.
 *
 * Purely presentational -- it holds no wizard state and fires no events. The
 * badge is always brand-filled with its number (the redesign keeps the numbers
 * in every state rather than swapping in a check).
 */

import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {DISC, USB} from './icons.js';
import {getHtml} from './step_row.html.js';

export type StepIcon = 'disc'|'usb'|'none';

export class StepRowElement extends CrLitElement {
  static get is() {
    return 'step-row';
  }

  static override get styles(): CSSResultGroup {
    return css`
      :host {
        display: grid;
        grid-template-columns: 32px 1fr;
        column-gap: 24px;
      }
      /* Badge plus the vertical connector that ties the steps into one flow. */
      .rail {
        display: flex;
        flex-direction: column;
        align-items: center;
      }
      .badge {
        width: 32px;
        height: 32px;
        border-radius: 999px;
        box-sizing: border-box;
        display: flex;
        align-items: center;
        justify-content: center;
        flex: none;
        background: var(--imager-brand);
        color: #fff;
        font-size: 16px;
        font-weight: 500;
        line-height: 1;
      }
      .line {
        flex: 1;
        width: 2px;
        margin: 6px 0;
        background: var(--cros-sys-separator);
      }
      :host([last]) .line {
        display: none;
      }

      .header {
        display: flex;
        align-items: center;
        gap: 8px;
        min-height: 32px;
      }
      .step-icon {
        width: 22px;
        height: 22px;
        flex: none;
      }
      .label {
        font-size: 20px;
        font-weight: 500;
        color: var(--cros-sys-on_surface);
      }
      /* Pushes a slotted action (e.g. Change / Choose) to the far right. */
      .spacer {
        flex: 1;
      }
      .content {
        margin-top: 16px;
        padding-bottom: 40px;
      }
      :host([last]) .content {
        padding-bottom: 0;
      }
    `;
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      index: {type: Number},
      label: {type: String},
      icon: {type: String},
      last: {type: Boolean, reflect: true},
    };
  }

  accessor index: number = 1;
  accessor label: string = '';
  accessor icon: StepIcon = 'none';
  /** Suppresses the trailing connector and bottom padding on the last step. */
  accessor last: boolean = false;

  /** Geometry for the header icon, or null for 'none'. */
  protected iconDef_(): typeof DISC|typeof USB|null {
    if (this.icon === 'disc') return DISC;
    if (this.icon === 'usb') return USB;
    return null;
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'step-row': StepRowElement;
  }
}

customElements.define(StepRowElement.is, StepRowElement);
