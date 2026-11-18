// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview
 * The Device step's card body. With no drives it shows a placeholder well
 * ("Insert a USB drive"); with drives it shows a full-width cros-dropdown.
 * Fires 'select-device' (detail: deviceId string) on change.
 *
 * cros-dropdown is kept (rather than a bespoke menu drawn to match the mock's
 * flat well) for its keyboard and screen-reader support; it is themed by the
 * CrOS tokens so it tracks light/dark. Rows are mapped directly -- no
 * repeat()/keyed() (not exported by the CrOS Lit bundle).
 */

import 'chrome://resources/cros_components/dropdown/dropdown.js';
import 'chrome://resources/cros_components/dropdown/dropdown_option.js';

import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {RemovableDevice} from './usb_imager.mojom-webui.js';
import {getHtml} from './device_card.html.js';

export class DeviceCardElement extends CrLitElement {
  static get is() {
    return 'device-card';
  }

  static override get styles(): CSSResultGroup {
    return css`
      :host {
        display: block;
      }
      .card {
        background: var(--imager-card);
        border-radius: 8px;
        padding: 12px 16px;
        box-sizing: border-box;
      }
      .placeholder {
        font-size: 15px;
        color: var(--cros-sys-secondary);
      }
      cros-dropdown {
        width: 100%;
        --cros-dropdown-min-width: 100%;
      }
    `;
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      devices: {type: Array},
      selectedId: {type: String},
      disabled: {type: Boolean},
    };
  }

  accessor devices: RemovableDevice[] = [];
  accessor selectedId: string|null = null;
  /** Locks the dropdown while a flash is running: the target cannot change. */
  accessor disabled: boolean = false;

  protected onChange_(e: Event): void {
    const dropdown = e.target as HTMLElement & {value: string};
    this.fire('select-device', dropdown.value);
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'device-card': DeviceCardElement;
  }
}

customElements.define(DeviceCardElement.is, DeviceCardElement);
