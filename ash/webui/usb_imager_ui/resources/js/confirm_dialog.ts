// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview
 * Confirm dialog for the USB Imager SWA.  Mirrors the shape of
 * ash/webui/text_editor_ui/resources/js/confirm_dialog.ts — a backdrop
 * overlay card with Cancel + Continue cros-buttons — but simplified to a
 * single boolean Promise.
 */

import 'chrome://resources/cros_components/button/button.js';

import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getHtml} from './confirm_dialog.html.js';

export class ConfirmDialogElement extends CrLitElement {
  static get is() {
    return 'confirm-dialog';
  }

  static override get styles(): CSSResultGroup {
    return css`
      .backdrop {
        display: none;
        position: fixed;
        inset: 0;
        z-index: 100;
        background: var(--cros-sys-scrim);
        align-items: center;
        justify-content: center;
      }
      :host([open]) .backdrop {
        display: flex;
      }
      .card {
        min-width: 300px;
        max-width: 480px;
        padding: 24px;
        background: var(--cros-sys-base_elevated);
        color: var(--cros-sys-on_surface);
        border-radius: 12px;
        box-shadow: var(--cros-sys-app_elevation3);
        font: var(--cros-body-1-font);
      }
      .message {
        margin: 0 0 24px;
      }
      .actions {
        display: flex;
        justify-content: flex-end;
        gap: 8px;
      }
      /* The confirm button is brand-coloured to match the redesign; Cancel is
         secondary and unaffected. on_primary is pinned white or the label goes
         black on the pink fill in dark mode. */
      cros-button[button-style="primary"] {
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
      open_: {type: Boolean, state: true},
      message_: {type: String, state: true},
    };
  }

  protected accessor open_: boolean = false;
  protected accessor message_: string = '';
  private resolve_: ((result: boolean) => void)|null = null;

  override connectedCallback(): void {
    super.connectedCallback();
    document.addEventListener('keydown', this.onKeyDown_);
  }

  override disconnectedCallback(): void {
    super.disconnectedCallback();
    document.removeEventListener('keydown', this.onKeyDown_);
    // Never leave an awaiting caller hanging if we go away mid-prompt.
    this.choose_(false);
  }

  /**
   * Shows the dialog with the given message and returns a promise that
   * resolves to true (confirmed) or false (cancelled). Showing again while a
   * prompt is pending supersedes it: the earlier caller resolves to false
   * rather than waiting forever.
   */
  show(message: string): Promise<boolean> {
    this.resolve_?.(false);
    this.message_ = message;
    this.open_ = true;
    this.setAttribute('open', '');
    return new Promise<boolean>(resolve => {
      this.resolve_ = resolve;
    });
  }

  // Esc dismisses the prompt as a cancel, matching platform dialog behavior.
  private onKeyDown_ = (e: KeyboardEvent): void => {
    if (this.open_ && e.key === 'Escape') {
      e.preventDefault();
      this.choose_(false);
    }
  };

  // Clicks land on the backdrop only when they miss the card (which stops
  // propagation), so this is an outside-click dismissal.
  protected onBackdropClick_(): void {
    this.choose_(false);
  }

  protected choose_(result: boolean): void {
    if (!this.resolve_) {
      return;
    }
    this.open_ = false;
    this.removeAttribute('open');
    const resolve = this.resolve_;
    this.resolve_ = null;
    resolve(result);
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'confirm-dialog': ConfirmDialogElement;
  }
}

customElements.define(ConfirmDialogElement.is, ConfirmDialogElement);
