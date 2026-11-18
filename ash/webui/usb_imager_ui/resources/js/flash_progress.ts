// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview
 * The inline status strip shown below the Device row once a flash has started,
 * for every non-selection phase: a single status line and a thin progress bar.
 * The bar tracks the write, fills solid on success, and is dropped for the
 * message-only outcomes (cancelled / error).
 *
 * Unlike the previous full-screen progress + result screens, this stays inline
 * under the (still visible) Image/Device rows -- the redesign keeps the whole
 * layout on one screen and only morphs the bottom button. Fires no events; the
 * bottom button (<flash-card>) owns Cancel / Flash-another.
 */

import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {t, tf} from './i18n.js';
import {FlashError, Stage} from './usb_imager.mojom-webui.js';
import {initialState} from './wizard_state.js';
import type {WizardState} from './wizard_state.js';
import {getHtml} from './flash_progress.html.js';

export class FlashProgressElement extends CrLitElement {
  static get is() {
    return 'flash-progress';
  }

  static override get styles(): CSSResultGroup {
    return css`
      :host {
        display: block;
      }
      .status {
        font-size: 15px;
        color: var(--cros-sys-on_surface);
        margin: 0 0 12px;
      }
      .status.warning {
        color: var(--cros-sys-warning);
      }
      .status.error {
        color: var(--cros-sys-error);
      }
      .bar {
        height: 4px;
        border-radius: 2px;
        background: var(--cros-sys-highlight_shape);
        overflow: hidden;
      }
      .fill {
        height: 100%;
        border-radius: 2px;
        background: var(--imager-brand);
        transition: width 200ms ease-out;
      }
    `;
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      state: {type: Object},
    };
  }

  accessor state: WizardState = initialState();

  private writing_(): boolean {
    return this.state.phase === 'flashing';
  }

  private cancelling_(): boolean {
    return this.state.phase === 'cancelling';
  }

  protected percent_(): number {
    return this.state.progress?.percent ?? 0;
  }

  /** The bar is shown while writing and on success; gone for message states. */
  protected showBar_(): boolean {
    return this.writing_() || this.cancelling_() ||
        this.state.phase === 'done';
  }

  /** Width of the filled portion, as a CSS length. 100% on success. */
  protected fillWidth_(): string {
    return this.state.phase === 'done' ? '100%' : `${this.percent_()}%`;
  }

  /** Colour treatment for the status line: neutral / warning / error. */
  protected toneClass_(): string {
    if (this.state.phase === 'error') return 'error';
    if (this.state.phase === 'cancelled') return 'warning';
    return '';
  }

  protected statusText_(): string {
    switch (this.state.phase) {
      case 'flashing': {
        const label = this.state.progress?.stage === Stage.kVerify ?
            t('verifying') :
            t('writing');
        return tf('progressLine', label, String(this.percent_()));
      }
      case 'cancelling':
        return t('stopping');
      case 'done':
        return t('successMsg');
      case 'cancelled':
        return t('cancelledMsg');
      case 'error':
        return this.errorMessage_();
      default:
        return '';
    }
  }

  private errorMessage_(): string {
    switch (this.state.error) {
      case FlashError.kUnmountFailed:
        return t('errUnmountFailed');
      case FlashError.kDeviceGone:
        return t('errDeviceGone');
      case FlashError.kExtractFailed:
      case FlashError.kBadImage:
        return t('errBadImage');
      case FlashError.kBurnFailed:
        return t('errBurnFailed');
      default:
        return t('errGeneric');
    }
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'flash-progress': FlashProgressElement;
  }
}

customElements.define(FlashProgressElement.is, FlashProgressElement);
