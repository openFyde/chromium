// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview
 * The Image step's card body: a filled well showing either a "choose a file"
 * placeholder or the picked file's name and size. The Choose/Change button
 * lives in the step header (the parent slots it into <step-row>), so this
 * element renders only the card.
 */

import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {formatSize} from './format.js';
import {t} from './i18n.js';
import type {WizardState} from './wizard_state.js';
import {imageWarning, initialState} from './wizard_state.js';
import {getHtml} from './image_card.html.js';

export class ImageCardElement extends CrLitElement {
  static get is() {
    return 'image-card';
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
      .name {
        font-size: 15px;
        color: var(--cros-sys-on_surface);
        overflow-wrap: anywhere;
      }
      .size {
        font-size: 13px;
        color: var(--cros-sys-secondary);
        margin-top: 4px;
      }
      .warning {
        font-size: 13px;
        color: var(--cros-sys-error);
        margin-top: 6px;
        overflow-wrap: anywhere;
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

  protected hasImage_(): boolean {
    return this.state.image !== null;
  }

  protected imageName_(): string {
    return this.state.image?.name ?? '';
  }

  protected imageSize_(): string {
    return this.state.image ? formatSize(this.state.image.size) : '';
  }

  protected warning_(): string {
    switch (imageWarning(this.state)) {
      case 'windowsImage':
        return t('warnWindowsImage');
      case 'noPartitionTable':
        return t('warnNoPartitionTable');
      default:
        return '';
    }
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'image-card': ImageCardElement;
  }
}

customElements.define(ImageCardElement.is, ImageCardElement);
