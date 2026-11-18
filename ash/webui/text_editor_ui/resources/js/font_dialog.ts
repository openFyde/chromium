// Copyright 2026 The FydeOS Authors
import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import './app_modal.js';
import 'chrome://resources/cros_components/button/button.js';
import {clampFontSize} from './dialog_util.js';
import {getHtml} from './font_dialog.html.js';

export interface FontChoice {
  family: string;
  size: number;
}

const FAMILIES = [
  'Roboto Mono', 'Noto Sans Mono', 'DejaVu Sans Mono', 'Cousine',
  'monospace', 'Roboto', 'system-ui',
];

export class FontDialogElement extends CrLitElement {
  static get is() { return 'font-dialog' as const; }

  static override styles: CSSResultGroup = css`
      .row { display: flex; align-items: center; gap: 8px; margin: 8px 0; }
      label { width: 56px; color: var(--te-chrome-fg); }
      select, input { padding: 5px 8px; background: var(--te-bg);
        color: var(--te-fg); border: 1px solid var(--te-separator);
        border-radius: 6px; font: inherit; }
      select { flex: 1; }
      .stepper { display: flex; align-items: center; gap: 4px; }
      .stepper input { width: 56px; text-align: center; }
      .stepper button { width: 26px; border: 1px solid var(--te-separator);
        border-radius: 6px; background: transparent; color: var(--te-fg);
        cursor: pointer; }
      .preview { margin-top: 12px; padding: 10px; border-radius: 6px;
        background: var(--te-editor-bg); color: var(--te-editor-fg);
        border: 1px solid var(--te-separator); }
      button.act { border: 1px solid var(--te-separator); border-radius: 6px;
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
      family_: {type: String, state: true},
      size_: {type: Number, state: true},
    };
  }

  protected accessor open_: boolean = false;
  protected accessor family_: string = 'monospace';
  protected accessor size_: number = 13;

  show(choice: FontChoice): void {
    this.family_ = choice.family || 'monospace';
    this.size_ = clampFontSize(choice.size);
    this.open_ = true;
  }

  protected families_(): string[] {
    return FAMILIES;
  }

  protected onFamily_(e: Event): void {
    this.family_ = (e.target as HTMLSelectElement).value;
  }
  protected onSize_(e: Event): void {
    this.size_ = clampFontSize(parseInt((e.target as HTMLInputElement).value, 10));
  }
  protected bump_(delta: number): void {
    this.size_ = clampFontSize(this.size_ + delta);
  }

  protected apply_(): void {
    this.fire<FontChoice>(
        'font-apply', {family: this.family_, size: this.size_});
    this.open_ = false;
  }
}

declare global {
  interface HTMLElementTagNameMap { 'font-dialog': FontDialogElement; }
}

customElements.define(FontDialogElement.is, FontDialogElement);
