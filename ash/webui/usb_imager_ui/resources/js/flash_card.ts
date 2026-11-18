// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview
 * The single bottom button, which morphs across the flow:
 *   - selecting: "Flash" (disabled until an image and a drive that fits are
 *     chosen); clicking raises the erase-confirm dialog and only then fires
 *     'flash'.
 *   - writing:   "Cancel" (fires 'cancel'; disabled once cancellation is under
 *     way, since the write cannot be re-cancelled).
 *   - finished:  "Flash another" (fires 'reset').
 * When the picked image cannot fit the drive an inline warning appears and
 * Flash stays disabled -- the user learns before writing, not after.
 *
 * All three share one brand-coloured cros-button (--cros-sys-primary is
 * overridden to the brand accent, per the redesign).
 */

import 'chrome://resources/cros_components/button/button.js';
import './confirm_dialog.js';

import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {ConfirmDialogElement} from './confirm_dialog.js';
import {formatCapacity} from './format.js';
import {t, tf} from './i18n.js';
import {canFlash, imageTooLarge, initialState, isWriting} from './wizard_state.js';
import type {WizardState} from './wizard_state.js';
import {getHtml} from './flash_card.html.js';

export class FlashCardElement extends CrLitElement {
  static get is() {
    return 'flash-card';
  }

  static override get styles(): CSSResultGroup {
    return css`
      :host {
        display: block;
      }
      .warning {
        font: var(--cros-body-2-font);
        color: var(--cros-sys-error);
        margin: 0 0 16px;
        text-align: center;
      }
      .actions {
        display: flex;
        justify-content: center;
      }
      /* "cros-button, brand-coloured": the redesign keeps the component (and
         its keyboard/focus behaviour) but paints it in the FydeOS accent. The
         label colour must be pinned too: on_primary is the on-colour for the
         system primary, which is dark in dark mode -- leaving it gave black
         text on the pink fill. The brand pink is dark in both themes, so white
         is always right. */
      cros-button {
        --cros-sys-primary: var(--imager-brand);
        --cros-sys-on_primary: #fff;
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

  protected get confirmDialog_(): ConfirmDialogElement|null {
    return this.shadowRoot?.querySelector('confirm-dialog') ?? null;
  }

  // ── Which button to show ────────────────────────────────────────────────

  protected writing_(): boolean {
    return isWriting(this.state.phase);
  }

  protected terminal_(): boolean {
    const p = this.state.phase;
    return p === 'done' || p === 'cancelled' || p === 'error';
  }

  protected canFlash_(): boolean {
    return canFlash(this.state);
  }

  /** Cancel is inert once the write is already winding down. */
  protected cancelling_(): boolean {
    return this.state.phase === 'cancelling';
  }

  // ── Capacity warning ────────────────────────────────────────────────────

  protected tooLarge_(): boolean {
    return imageTooLarge(this.state);
  }

  protected tooLargeMessage_(): string {
    const device = this.state.devices.find(d => d.id === this.state.deviceId);
    const imageSize =
        this.state.image ? formatCapacity(this.state.image.size) : '';
    const cap = device ? formatCapacity(device.capacity) : t('unknownSize');
    return tf('imageTooLarge', imageSize, cap);
  }

  // ── Actions ─────────────────────────────────────────────────────────────

  protected async onFlash_(): Promise<void> {
    // Re-check rather than trusting the button's disabled state. cros-button
    // blocks clicks from a listener it installs in firstUpdated(), which runs
    // *after* Lit binds this handler, so its stopImmediatePropagation() comes
    // too late to suppress us -- a greyed-out Flash button still lands here.
    // This erases a disk, so it does not get to rely on the view being right.
    if (!this.canFlash_()) {
      return;
    }

    const dialog = this.confirmDialog_;
    if (!dialog) return;

    const {deviceId, devices} = this.state;
    const device = devices.find(d => d.id === deviceId);
    const label = device?.label ?? t('unknownDevice');
    const cap = device ? formatCapacity(device.capacity) : t('unknownSize');

    const confirmed = await dialog.show(tf('confirmErase', label, cap));
    if (confirmed) {
      this.fire('flash');
    }
  }

  protected onCancel_(): void {
    this.fire('cancel');
  }

  protected onReset_(): void {
    this.fire('reset');
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'flash-card': FlashCardElement;
  }
}

customElements.define(FlashCardElement.is, FlashCardElement);
