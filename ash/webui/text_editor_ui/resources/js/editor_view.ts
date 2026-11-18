// Copyright 2026 The FydeOS Authors
import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup, PropertyValues} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getHtml} from './editor_view.html.js';
import {isIndentTabKey} from './keyboard_util.js';

// Line height is derived from the font size so glyphs never overlap when the
// font is enlarged. The default 13px font yields 20px, matching the prior look.
const LINE_HEIGHT_RATIO = 1.5;
const PAD = 8;  // px; top padding of textarea and gutter.
// Above either threshold the editor enters "large file mode": it stops building
// a DOM node per line (the measuring mirror) and virtualizes the gutter, so
// opening a multi-megabyte or many-line file stays responsive instead of
// freezing the main thread laying out the whole document.
const LARGE_FILE_LINES = 5000;
const LARGE_FILE_CHARS = 2_000_000;
const OVERSCAN = 12;  // gutter rows rendered above/below the viewport.

export class EditorViewElement extends CrLitElement {
  static get is() { return 'editor-view' as const; }

  static override styles: CSSResultGroup = css`
      /* Clip to the flex slot: the gutter and mirror hold the whole document's
         height, and without this that overflow escapes the editor, past the
         status bar, and scrolls the entire page (a second scrollbar beside the
         textarea's own). The textarea scrolls internally, so nothing is lost. */
      :host { display: flex; flex: 1; min-height: 0; overflow: hidden;
        background: var(--te-editor-bg); }
      :host([hidden]) { display: none; }
      /* The vertical padding has to match the textarea's exactly. onScroll_
         copies the textarea's scrollTop here, and an overflow container clamps
         scrollTop to its own scroll range -- so a gutter that is 8px shorter
         stops 8px early and the numbers sit low against the text once the
         document is scrolled to the bottom. */
      .gutter {
        flex: none; overflow: hidden; text-align: right;
        padding: ${PAD}px 8px; user-select: none;
        background: var(--te-gutter-bg); color: var(--te-gutter-fg);
        font-family: var(--te-mono-font, monospace);
        border-right: 1px solid var(--te-separator);
      }
      .gutter-lines { white-space: pre; }
      .gutter .gl { box-sizing: border-box; }
      /* Every row in the virtualised gutter is absolutely positioned, and
         out-of-flow boxes contribute nothing to their container's intrinsic
         width -- so the gutter collapsed to its padding and clipped all but
         the last digit. This carries the width of the widest line number back
         into the flow, without taking a row's worth of height. */
      .gutter .sizer { height: 0; visibility: hidden; }
      .gutter .active-line { color: var(--te-gutter-active-fg); }
      .wrap { position: relative; flex: 1; min-width: 0; }
      .current-line {
        position: absolute; left: 0; right: 0;
        background: var(--te-current-line); pointer-events: none;
      }
      textarea {
        position: absolute; inset: 0; width: 100%; height: 100%;
        box-sizing: border-box; border: none; outline: none; resize: none;
        background: transparent; color: var(--te-editor-fg);
        padding: ${PAD}px 8px;
      }
      /* Hidden mirror used only to measure each logical line's wrapped height. */
      .measure {
        position: absolute; top: 0; left: 0; box-sizing: border-box;
        padding: ${PAD}px 8px; margin: 0; visibility: hidden;
        pointer-events: none; overflow: hidden; z-index: -1;
      }
      .measure .ml { white-space: inherit; overflow-wrap: break-word; }`;

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      value: {type: String},
      wordWrap: {type: Boolean},
      line: {type: Number},
      column: {type: Number},
      fontFamily: {type: String},
      fontSize: {type: Number},
      lineCount_: {type: Number, state: true},
      rowHeights_: {type: Array, state: true},
      scrollTop_: {type: Number, state: true},
      viewportH_: {type: Number, state: true},
    };
  }

  accessor value: string = '';
  accessor wordWrap: boolean = true;
  accessor line: number = 1;
  accessor column: number = 1;
  accessor fontFamily: string = '';
  accessor fontSize: number = 13;
  protected accessor lineCount_: number = 1;
  // Pixel height of each logical line (= visual rows * lineHeight); lets the
  // gutter and current-line highlight stay aligned when soft-wrap is on. Empty
  // in large-file mode, where heights fall back to a uniform lineHeight.
  protected accessor rowHeights_: number[] = [];
  // Drives the virtualized gutter window in large-file mode.
  protected accessor scrollTop_: number = 0;
  protected accessor viewportH_: number = 0;

  private useSpaces_ = true;
  private tabWidth_ = 4;
  private resizeObserver_ = new ResizeObserver(() => this.requestUpdate());

  override connectedCallback(): void {
    super.connectedCallback();
    this.updateComplete.then(() => this.resizeObserver_.observe(this.textarea_));
  }
  override disconnectedCallback(): void {
    super.disconnectedCallback();
    this.resizeObserver_.disconnect();
  }

  override updated(changedProperties: PropertyValues<this>): void {
    super.updated(changedProperties);
    this.measureRows_();
    if (this.largeFile_()) {
      const h = this.textarea_.clientHeight;
      if (h !== this.viewportH_) {
        this.viewportH_ = h;  // size the virtual gutter window to the viewport
      }
    }
    this.positionCurrentLine_();
  }

  protected lineHeight_(): number {
    return Math.round(this.fontSize * LINE_HEIGHT_RATIO);
  }

  protected largeFile_(): boolean {
    return this.lineCount_ > LARGE_FILE_LINES ||
        this.value.length > LARGE_FILE_CHARS;
  }

  // Style string applied to both the textarea and its hidden measuring mirror.
  protected fontStyleCss_(): string {
    return `font-family:${
        this.fontFamily || 'var(--te-mono-font, monospace)'};font-size:${
        this.fontSize}px;line-height:${this.lineHeight_()}px;`;
  }

  // Height of the current-line highlight strip.
  protected curLineHeightPx_(): number {
    return this.rowHeights_[this.line - 1] ?? this.lineHeight_();
  }

  // One entry per logical line, used by the small-file (flow) gutter.
  protected flowGutterLineNumbers_(): number[] {
    return Array.from({length: this.lineCount_}, (_unused, i) => i + 1);
  }

  protected virtualGutterHeightPx_(): number {
    return this.lineCount_ * this.lineHeight_();
  }

  // Large files: only the visible line-number window, each row absolutely
  // positioned at its uniform-height offset. Keeps the gutter to a few dozen
  // nodes regardless of document size.
  protected virtualGutterRows_(): Array<{n: number, topPx: number}> {
    const lh = this.lineHeight_();
    const first = Math.max(0, Math.floor(this.scrollTop_ / lh) - OVERSCAN);
    const span = Math.ceil(this.viewportH_ / lh) + 2 * OVERSCAN;
    const last = Math.min(this.lineCount_ - 1, first + span);
    const rows: Array<{n: number, topPx: number}> = [];
    for (let n = first + 1; n <= last + 1; n++) {
      rows.push({n, topPx: (n - 1) * lh});
    }
    return rows;
  }

  protected valueLines_(): string[] {
    return this.value.split('\n');
  }

  private get textarea_(): HTMLTextAreaElement {
    return this.shadowRoot.querySelector<HTMLTextAreaElement>('#ta')!;
  }
  private get gutter_(): HTMLElement {
    return this.shadowRoot.querySelector<HTMLElement>('#gutter')!;
  }
  private get curLine_(): HTMLElement {
    return this.shadowRoot.querySelector<HTMLElement>('#curline')!;
  }

  getText(): string { return this.textarea_.value; }
  get caretIndex(): number { return this.textarea_.selectionStart; }
  setText(text: string): void {
    this.value = text;
    this.textarea_.value = text;
    this.recomputeLines_();
    this.onCaret_();
  }
  focusEditor(): void { this.textarea_.focus(); }

  setIndent(opts: {useSpaces: boolean, width: number}): void {
    this.useSpaces_ = opts.useSpaces;
    this.tabWidth_ = opts.width;
  }

  selectRange(start: number, end: number): void {
    const ta = this.textarea_;
    ta.focus();
    ta.setSelectionRange(start, end);
    this.onCaret_();
  }

  goToLine(line: number): void {
    const ta = this.textarea_;
    const lines = ta.value.split('\n');
    let pos = 0;
    for (let i = 0; i < Math.min(line - 1, lines.length); i++) {
      pos += (lines[i]?.length ?? 0) + 1;
    }
    this.selectRange(pos, pos);
  }

  // Replaces the current selection while preserving the textarea's native undo
  // stack — execCommand is the only API that records an undo entry (and it
  // fires `input`, so onInput_ updates value/lines/dirty). setRangeText and
  // setting .value do not, which is why replaces were previously unundoable.
  replaceSelection(text: string): void {
    this.textarea_.focus();
    if (text) {
      document.execCommand('insertText', false, text);
    } else {
      document.execCommand('delete');
    }
  }

  // Replaces the entire document as a single undoable edit.
  replaceAll(text: string): void {
    const ta = this.textarea_;
    ta.focus();
    ta.setSelectionRange(0, ta.value.length);
    if (text) {
      document.execCommand('insertText', false, text);
    } else {
      document.execCommand('delete');
    }
  }

  protected onInput_(): void {
    this.value = this.textarea_.value;
    this.recomputeLines_();
    this.onCaret_();
    this.fire('text-changed');
  }

  protected onKeyDown_(e: KeyboardEvent): void {
    if (!isIndentTabKey(e)) {
      return;
    }
    e.preventDefault();
    const ta = this.textarea_;
    if (e.shiftKey) {
      this.outdent_(ta);
    } else {
      const unit = this.useSpaces_ ? ' '.repeat(this.tabWidth_) : '\t';
      ta.setRangeText(unit, ta.selectionStart, ta.selectionEnd, 'end');
    }
    this.value = ta.value;
    this.recomputeLines_();
    this.onCaret_();
    this.fire('text-changed');
  }

  private outdent_(ta: HTMLTextAreaElement): void {
    const start = ta.value.lastIndexOf('\n', ta.selectionStart - 1) + 1;
    const lineText = ta.value.slice(start, start + this.tabWidth_);
    let remove = 0;
    if (lineText.startsWith('\t')) {
      remove = 1;
    } else {
      remove = lineText.length - lineText.replace(/^ +/, '').length;
      remove = Math.min(remove, this.tabWidth_);
    }
    if (remove > 0) {
      ta.setRangeText('', start, start + remove, 'preserve');
    }
  }

  protected onScroll_(): void {
    this.gutter_.scrollTop = this.textarea_.scrollTop;
    if (this.largeFile_()) {
      this.scrollTop_ = this.textarea_.scrollTop;  // re-window the gutter
    }
    this.positionCurrentLine_();
  }

  // Top of a 1-based logical line in content px, summing prior wrapped heights.
  private lineTopPx_(lineNumber: number): number {
    let top = PAD;
    const measured = Math.min(lineNumber - 1, this.rowHeights_.length);
    for (let i = 0; i < measured; i++) {
      top += this.rowHeights_[i]!;
    }
    top += (lineNumber - 1 - measured) * this.lineHeight_();  // unmeasured tail
    return top;
  }

  // Places the current-line highlight at the active line. Also called from
  // updated(), because Lit rewrites #curline's `style` attribute on every
  // re-render, which clears the imperatively-set transform.
  private positionCurrentLine_(): void {
    const y = this.lineTopPx_(this.line) - this.textarea_.scrollTop;
    this.curLine_.style.transform = `translateY(${y}px)`;
  }

  // Measures the wrapped height of each logical line from the hidden mirror.
  // No-op in large-file mode (no mirror exists); heights fall back to uniform.
  private measureRows_(): void {
    if (this.largeFile_()) {
      if (this.rowHeights_.length) {
        this.rowHeights_ = [];
      }
      return;
    }
    const measure = this.shadowRoot.querySelector<HTMLElement>('#measure');
    if (!measure) {
      return;
    }
    measure.style.width = `${this.textarea_.clientWidth}px`;
    const blocks = measure.children;
    const heights: number[] = [];
    for (let i = 0; i < blocks.length; i++) {
      heights.push((blocks[i] as HTMLElement).offsetHeight);
    }
    if (heights.length !== this.rowHeights_.length ||
        heights.some((h, i) => h !== this.rowHeights_[i])) {
      this.rowHeights_ = heights;  // re-render with the new gutter sizes
    }
  }

  private recomputeLines_(): void {
    this.lineCount_ = this.textarea_.value.split('\n').length;
  }

  protected onCaret_(): void {
    const ta = this.textarea_;
    const upto = ta.value.slice(0, ta.selectionStart);
    const lines = upto.split('\n');
    this.line = lines.length;
    this.column = (lines[lines.length - 1]?.length ?? 0) + 1;
    this.positionCurrentLine_();
    this.fire('caret-changed', {line: this.line, column: this.column});
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'editor-view': EditorViewElement;
  }
}

customElements.define(EditorViewElement.is, EditorViewElement);
