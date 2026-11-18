// Copyright 2026 The FydeOS Authors
import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import './app_modal.js';
import 'chrome://resources/cros_components/button/button.js';
import {parseLine} from './dialog_util.js';
import {getHtml} from './goto_dialog.html.js';

export class GotoDialogElement extends CrLitElement {
  static get is() { return 'goto-dialog' as const; }

  static override styles: CSSResultGroup = css`
      input { width: 100%; box-sizing: border-box; padding: 6px 8px;
        background: var(--te-bg); color: var(--te-fg);
        border: 1px solid var(--te-separator); border-radius: 6px;
        font: inherit; }
      button { border: 1px solid var(--te-separator); border-radius: 6px;
        padding: 5px 12px; cursor: pointer; background: transparent;
        color: var(--te-fg); }
      button.primary { background: var(--te-accent); color: #fff;
        border-color: var(--te-accent); }`;

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {open_: {type: Boolean, state: true}};
  }

  protected accessor open_: boolean = false;

  show(): void {
    this.open_ = true;
    this.updateComplete.then(() => this.input_()?.focus());
  }

  private input_(): HTMLInputElement|null {
    return this.shadowRoot.querySelector<HTMLInputElement>('#ln');
  }

  protected onKeyDown_(e: KeyboardEvent): void {
    if (e.key === 'Enter') {
      e.preventDefault();
      this.submit_();
    }
  }

  protected submit_(): void {
    const line = parseLine(this.input_()?.value ?? '');
    if (line !== null) {
      this.fire('goto', line);
    }
    this.open_ = false;
  }
}

declare global {
  interface HTMLElementTagNameMap { 'goto-dialog': GotoDialogElement; }
}

customElements.define(GotoDialogElement.is, GotoDialogElement);
