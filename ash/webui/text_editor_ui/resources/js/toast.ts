// Copyright 2026 The FydeOS Authors
import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getHtml} from './toast.html.js';

export class ToastElement extends CrLitElement {
  static get is() { return 'app-toast' as const; }

  static override styles: CSSResultGroup = css`
      :host { position: fixed; left: 50%; bottom: 28px; z-index: 40;
        transform: translateX(-50%); }
      .toast {
        opacity: 0; transition: opacity 0.2s; pointer-events: none;
        background: var(--te-chrome-bg); color: var(--te-fg);
        border: 1px solid var(--te-separator); border-radius: 8px;
        padding: 8px 16px; font-size: 13px;
        box-shadow: 0 4px 16px rgba(0, 0, 0, 0.3);
      }
      .toast.show { opacity: 1; }`;

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      message_: {type: String, state: true},
      visible_: {type: Boolean, state: true},
    };
  }

  protected accessor message_: string = '';
  protected accessor visible_: boolean = false;
  private timer_: number = 0;

  show(message: string): void {
    this.message_ = message;
    this.visible_ = true;
    if (this.timer_) {
      clearTimeout(this.timer_);
    }
    this.timer_ = window.setTimeout(() => { this.visible_ = false; }, 3000);
  }
}

declare global {
  interface HTMLElementTagNameMap { 'app-toast': ToastElement; }
}

customElements.define(ToastElement.is, ToastElement);
