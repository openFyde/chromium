// Copyright 2026 The FydeOS Authors
import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getHtml} from './app_modal.html.js';

// Reusable modal shell: backdrop + centered themed card with title/body/actions
// slots. Closes on Escape and backdrop click; emits `modal-close`.
export class AppModalElement extends CrLitElement {
  static get is() { return 'app-modal' as const; }

  static override styles: CSSResultGroup = css`
      :host([open]) .backdrop { display: flex; }
      .backdrop {
        display: none; position: fixed; inset: 0; z-index: 30;
        background: rgba(0, 0, 0, 0.4);
        align-items: center; justify-content: center;
      }
      .card {
        min-width: 280px; max-width: 90vw; padding: 16px;
        background: var(--cros-sys-base_elevated, var(--te-bg));
        color: var(--te-fg);
        border: 1px solid var(--te-separator); border-radius: 10px;
        box-shadow: 0 8px 32px rgba(0, 0, 0, 0.35);
        font-family: var(--te-ui-font, system-ui); font-size: 13px;
      }
      .title { font-size: 14px; font-weight: 500; margin-bottom: 12px; }
      .actions { display: flex; justify-content: flex-end; gap: 8px;
        margin-top: 16px; }
      ::slotted(button), button { font: inherit; }`;

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {open: {type: Boolean, reflect: true}};
  }

  accessor open: boolean = false;

  override connectedCallback(): void {
    super.connectedCallback();
    document.addEventListener('keydown', this.onKeyDown_);
  }
  override disconnectedCallback(): void {
    super.disconnectedCallback();
    document.removeEventListener('keydown', this.onKeyDown_);
  }

  protected onKeyDown_ = (e: KeyboardEvent) => {
    if (this.open && e.key === 'Escape') {
      e.preventDefault();
      this.close();
    }
  };

  close = (): void => {
    this.open = false;
    this.fire('modal-close');
  };
}

declare global {
  interface HTMLElementTagNameMap { 'app-modal': AppModalElement; }
}

customElements.define(AppModalElement.is, AppModalElement);
