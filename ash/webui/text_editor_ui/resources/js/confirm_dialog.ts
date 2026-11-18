// Copyright 2026 The FydeOS Authors
import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import './app_modal.js';
import 'chrome://resources/cros_components/button/button.js';
import {getHtml} from './confirm_dialog.html.js';

export type ConfirmChoice = 'save'|'dont-save'|'cancel';

export class ConfirmDialogElement extends CrLitElement {
  static get is() { return 'confirm-dialog' as const; }

  static override styles: CSSResultGroup = css`
      button { border: 1px solid var(--te-separator); border-radius: 6px;
        padding: 5px 12px; cursor: pointer; background: transparent;
        color: var(--te-fg); }
      button.primary { background: var(--te-accent); color: #fff;
        border-color: var(--te-accent); }`;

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
  private resolve_: ((c: ConfirmChoice) => void)|null = null;

  // Opens the dialog and resolves with the user's choice. A new ask() while
  // one is already pending supersedes it: the earlier caller gets 'cancel'
  // (rather than a promise that never settles).
  ask(message: string): Promise<ConfirmChoice> {
    this.resolve_?.('cancel');
    this.message_ = message;
    this.open_ = true;
    return new Promise<ConfirmChoice>(resolve => this.resolve_ = resolve);
  }

  protected choose_(choice: ConfirmChoice): void {
    this.open_ = false;
    const resolve = this.resolve_;
    this.resolve_ = null;
    resolve?.(choice);
  }
}

declare global {
  interface HTMLElementTagNameMap { 'confirm-dialog': ConfirmDialogElement; }
}

customElements.define(ConfirmDialogElement.is, ConfirmDialogElement);
