// Copyright 2026 The FydeOS Authors
import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {EditorViewElement} from './editor_view.js';

export function getHtml(this: EditorViewElement) {
  return html`
      <div class="gutter" id="gutter"
          style="font-size:${this.fontSize}px;line-height:${
              this.lineHeight_()}px;">
        ${this.largeFile_() ? html`<div class="gutter-lines"
            style="position:relative;height:${
                this.virtualGutterHeightPx_()}px"><div class="gl sizer"
                aria-hidden="true">${this.lineCount_}</div>${
                this.virtualGutterRows_().map(r => html`<div
                    class="gl ${r.n === this.line ? 'active-line' : ''}"
                    style="position:absolute;left:0;right:0;top:${
                        r.topPx}px;height:${this.lineHeight_()}px">${
                        r.n}</div>`)}</div>` :
            html`<div class="gutter-lines">${
                this.flowGutterLineNumbers_().map((n, i) => html`<div
                    class="gl ${n === this.line ? 'active-line' : ''}"
                    style="height:${
                        this.rowHeights_[i] ?? this.lineHeight_()}px">${
                        n}</div>`)}</div>`}
      </div>
      <div class="wrap">
        <div class="current-line" id="curline"
            style="height:${this.curLineHeightPx_()}px;"></div>
        <textarea id="ta" .value=${this.value}
            spellcheck="false" autocapitalize="off" autocorrect="off"
            wrap=${this.wordWrap ? 'soft' : 'off'}
            style="${this.fontStyleCss_()}white-space:${
                this.wordWrap ? 'pre-wrap' : 'pre'};overflow-x:${
                this.wordWrap ? 'hidden' : 'auto'};"
            @input=${this.onInput_}
            @scroll=${this.onScroll_}
            @keydown=${this.onKeyDown_}
            @keyup=${this.onCaret_}
            @click=${this.onCaret_}></textarea>
        ${this.largeFile_() ? '' : html`<div class="measure" id="measure"
            aria-hidden="true"
            style="${this.fontStyleCss_()}white-space:${
                this.wordWrap ? 'pre-wrap' : 'pre'};">
          ${this.valueLines_().map(line => html`<div class="ml"
              style="min-height:${this.lineHeight_()}px">${line}</div>`)}
        </div>`}
      </div>`;
}
