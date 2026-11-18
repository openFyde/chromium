// Copyright 2026 The FydeOS Authors
import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import './app_modal.js';
import 'chrome://resources/cros_components/button/button.js';
import {getHtml} from './about_dialog.html.js';

// The copyright line in the template is not a translated string: it reads the
// same in every language we ship.
export class AboutDialogElement extends CrLitElement {
  static get is() { return 'about-dialog' as const; }

  static override styles: CSSResultGroup = css`
      .name { font-size: 15px; font-weight: 500; }
      .tagline { margin-top: 2px; }
      /* on_surface_variant is already the de-emphasised role; no extra
         opacity on top or it stops meeting contrast in dark mode. */
      .copyright { margin-top: 12px; color: var(--te-chrome-fg); }`;

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {open_: {type: Boolean, state: true}};
  }

  protected accessor open_: boolean = false;

  show(): void {
    this.open_ = true;
  }

  protected close_ = (): void => {
    this.open_ = false;
  };
}

declare global {
  interface HTMLElementTagNameMap { 'about-dialog': AboutDialogElement; }
}

customElements.define(AboutDialogElement.is, AboutDialogElement);
