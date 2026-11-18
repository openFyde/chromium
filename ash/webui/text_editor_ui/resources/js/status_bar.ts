// Copyright 2026 The FydeOS Authors
import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {t} from './i18n.js';
import {getHtml} from './status_bar.html.js';

/** An option in one of the status-bar dropdowns. */
export interface StatusOption {
  value: string;
  label: string;
}

// Encodings offered by the status-bar picker. `value` is the TextDecoder label
// used to re-decode the file; `label` is what the bar shows. All are supported
// by the platform TextDecoder, so no library is needed.
export const ENCODINGS: StatusOption[] = [
  {value: 'utf-8', label: 'UTF-8'},
  {value: 'utf-16le', label: 'UTF-16 LE'},
  {value: 'utf-16be', label: 'UTF-16 BE'},
  {value: 'big5', label: 'Big5'},
  {value: 'gbk', label: 'GBK'},
  {value: 'gb18030', label: 'GB18030'},
  {value: 'shift_jis', label: 'Shift-JIS'},
  {value: 'euc-jp', label: 'EUC-JP'},
  {value: 'euc-kr', label: 'EUC-KR'},
  {value: 'windows-1252', label: 'Windows-1252'},
  {value: 'iso-8859-1', label: 'ISO-8859-1'},
];

const EOLS: StatusOption[] = [
  {value: 'LF', label: 'LF'},
  {value: 'CRLF', label: 'CRLF'},
];

export class StatusBarElement extends CrLitElement {
  static get is() { return 'status-bar' as const; }

  static override styles: CSSResultGroup = css`
      :host {
        display: flex; align-items: center; justify-content: flex-end;
        gap: 12px; height: 24px; padding: 0 8px; font-size: 12px;
        background: var(--te-chrome-bg); color: var(--te-chrome-fg);
        border-top: 1px solid var(--te-separator);
      }
      /* The dropdowns read as plain status text until hovered; no native
         chrome so they sit flush with the caret readout beside them. */
      select {
        appearance: none;
        -webkit-appearance: none;
        background: transparent;
        color: inherit;
        font: inherit;
        border: none;
        padding: 2px 4px;
        margin: 0;
        border-radius: 4px;
        cursor: pointer;
        /* Size to the chosen value, not the widest option -- otherwise the
           encoding field reserves room for "Windows-1252" and leaves a gap. */
        field-sizing: content;
      }
      select:hover { background: var(--te-hover); }
      select:focus-visible { outline: 1px solid var(--te-accent); }
      select:disabled { opacity: 0.5; cursor: default; }
      /* The native popup options otherwise inherit the muted chrome colour and
         can wash out; give them the editor surface colours. */
      option {
        color: var(--te-fg);
        background: var(--cros-sys-base_elevated, var(--te-bg));
      }`;

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      line: {type: Number},
      column: {type: Number},
      indent: {type: String},
      encoding: {type: String},
      eol: {type: String},
    };
  }

  accessor line: number = 1;
  accessor column: number = 1;
  /** Indent selection: 'tab' | '2' | '4' | '8'. */
  accessor indent: string = '4';
  /** TextDecoder label the active file is shown under. */
  accessor encoding: string = 'utf-8';
  accessor eol: string = 'LF';

  protected indentOptions_(): StatusOption[] {
    return [
      {value: 'tab', label: t('indentTabs')},
      {value: '2', label: t('indent2')},
      {value: '4', label: t('indent4')},
      {value: '8', label: t('indent8')},
    ];
  }

  protected encodingOptions_(): StatusOption[] { return ENCODINGS; }
  protected eolOptions_(): StatusOption[] { return EOLS; }

  protected onIndent_(e: Event): void {
    this.fire('set-indent', (e.target as HTMLSelectElement).value);
  }
  protected onEncoding_(e: Event): void {
    this.fire('set-encoding', (e.target as HTMLSelectElement).value);
  }
  protected onEol_(e: Event): void {
    this.fire('set-eol', (e.target as HTMLSelectElement).value);
  }
}

declare global {
  interface HTMLElementTagNameMap { 'status-bar': StatusBarElement; }
}

customElements.define(StatusBarElement.is, StatusBarElement);
