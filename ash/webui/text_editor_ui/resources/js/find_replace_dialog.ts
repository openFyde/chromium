// Copyright 2026 The FydeOS Authors
import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getHtml} from './find_replace_dialog.html.js';
import {SearchOpts} from './search.js';

export class FindReplaceDialogElement extends CrLitElement {
  static get is() { return 'find-replace-dialog' as const; }

  static override styles: CSSResultGroup = css`
      :host { position: fixed; top: 48px; right: 12px; z-index: 10; }
      :host(:not([open])) { display: none; }
      .box {
        background: var(--cros-sys-base_elevated, var(--te-bg)); color: var(--te-fg);
        border: 1px solid var(--te-separator); border-radius: 10px;
        box-shadow: 0 8px 32px rgba(0, 0, 0, 0.35);
        padding: 10px; display: grid; gap: 8px; min-width: 360px;
        font-family: var(--te-ui-font, system-ui); font-size: 13px;
      }
      .row { display: flex; gap: 6px; align-items: center; }
      .replace-row { padding-left: 28px; }  /* align under the find input */
      input { flex: 1; padding: 5px 8px; background: var(--te-bg);
        color: var(--te-fg); border: 1px solid var(--te-separator);
        border-radius: 6px; font: inherit; }
      button { border: 1px solid var(--te-separator); border-radius: 6px;
        padding: 5px 10px; cursor: pointer; background: transparent;
        color: var(--te-fg); font: inherit; }
      button:hover { background: var(--te-hover); }
      button.icon { padding: 5px 7px; border-color: transparent; }
      button.expander { padding: 5px 4px; border-color: transparent;
        min-width: 18px; color: var(--te-chrome-fg); }
      button.toggle { padding: 4px 7px; min-width: 30px; }
      button.toggle.ww { text-decoration: underline; text-underline-offset: 2px; }
      button.toggle.on { background: var(--te-accent); color: #fff;
        border-color: var(--te-accent); }
      .count { min-width: 44px; text-align: right; color: var(--te-chrome-fg);
        font-variant-numeric: tabular-nums; }
      .count.err { color: #d93025; }`;

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      open: {type: Boolean, reflect: true},
      expanded: {type: Boolean},
      caseSensitive: {type: Boolean},
      wholeWord: {type: Boolean},
      regex: {type: Boolean},
      matchLabel: {type: String},
      invalid: {type: Boolean},
      findText_: {type: String, state: true},
      replaceText_: {type: String, state: true},
    };
  }

  accessor open: boolean = false;
  accessor expanded: boolean = false;
  accessor caseSensitive: boolean = false;
  accessor wholeWord: boolean = false;
  accessor regex: boolean = false;
  accessor matchLabel: string = '0/0';
  accessor invalid: boolean = false;
  protected accessor findText_ = '';
  protected accessor replaceText_ = '';

  show(expandReplace: boolean = false): void {
    this.expanded = expandReplace;
    this.open = true;
    this.updateComplete.then(() => {
      this.focusInput();
      this.emitSearchChanged_();
    });
  }
  hide(): void { this.open = false; }

  focusInput(): void {
    this.shadowRoot.querySelector<HTMLInputElement>('#find')?.focus();
  }
  focusReplace(): void {
    this.shadowRoot.querySelector<HTMLInputElement>('#replace')?.focus();
  }

  opts(): SearchOpts {
    return {caseSensitive: this.caseSensitive, wholeWord: this.wholeWord,
            regex: this.regex};
  }

  protected toggleExpand_(): void {
    this.expanded = !this.expanded;
    if (this.expanded) {
      this.updateComplete.then(() => this.focusReplace());
    }
  }

  protected onFindInput_(e: Event): void {
    this.findText_ = (e.target as HTMLInputElement).value;
    this.emitSearchChanged_();
  }

  // Enter → next match, Shift+Enter → previous, Escape → close.
  protected onFindKeydown_(e: KeyboardEvent): void {
    if (e.key === 'Enter') {
      e.preventDefault();
      this.fire(e.shiftKey ? 'find-prev' : 'find-next');
    } else if (e.key === 'Escape') {
      e.preventDefault();
      this.hide();
    }
  }

  // Enter in the replace field replaces the current match; Escape closes.
  protected onReplaceKeydown_(e: KeyboardEvent): void {
    if (e.key === 'Enter') {
      e.preventDefault();
      this.fire('replace-one');
    } else if (e.key === 'Escape') {
      e.preventDefault();
      this.hide();
    }
  }

  protected toggle_(prop: 'caseSensitive'|'wholeWord'|'regex'): void {
    this[prop] = !this[prop];
    this.emitSearchChanged_();
  }

  private emitSearchChanged_(): void { this.fire('search-changed'); }

  get findValue(): string { return this.findText_; }
  get replaceValue(): string { return this.replaceText_; }
}

declare global {
  interface HTMLElementTagNameMap {
    'find-replace-dialog': FindReplaceDialogElement;
  }
}

customElements.define(FindReplaceDialogElement.is, FindReplaceDialogElement);
