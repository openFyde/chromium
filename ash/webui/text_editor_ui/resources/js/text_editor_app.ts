// Copyright 2026 The FydeOS Authors
import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {FileController, SaveResult, BinaryFileError, FileTooLargeError, MAX_OPEN_BYTES} from './file_controller.js';
import type {Eol, OpenedFile} from './file_controller.js';
import {EditorViewElement} from './editor_view.js';
import {TabModel} from './tab_model.js';
import {ThemeController} from './theme.js';
import {TabInfo} from './tab_strip.js';
import './top_bar.js';
import './editor_view.js';
import './tab_strip.js';
import './status_bar.js';
import './find_replace_dialog.js';
import {FindReplaceDialogElement} from './find_replace_dialog.js';
import './goto_dialog.js';
import './font_dialog.js';
import './confirm_dialog.js';
import './about_dialog.js';
import './toast.js';
import {AboutDialogElement} from './about_dialog.js';
import {GotoDialogElement} from './goto_dialog.js';
import {FontDialogElement, FontChoice} from './font_dialog.js';
import {ConfirmDialogElement} from './confirm_dialog.js';
import {ToastElement} from './toast.js';
import {loadPrefs, savePrefs, EditorPrefs, ThemeMode} from './prefs.js';
import {clampFontSize} from './dialog_util.js';
import {getHtml} from './text_editor_app.html.js';
import {t} from './i18n.js';
import {buildRegExp, findMatches, pickMatch, Match} from './search.js';

const DEFAULT_FONT_SIZE = 13;

export class TextEditorAppElement extends CrLitElement {
  static get is() { return 'text-editor-app' as const; }

  static override styles: CSSResultGroup = css`
      :host { display: flex; flex-direction: column; height: 100vh;
        background: var(--te-bg); }
      .stack { position: relative; flex: 1; display: flex; min-height: 0; }
      editor-view { display: flex; flex: 1; min-height: 0; }
      editor-view[hidden] { display: none; }`;

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      tabs_: {type: Array, state: true},
      activeId_: {type: Number, state: true},
      line_: {type: Number, state: true},
      column_: {type: Number, state: true},
      prefs_: {type: Object, state: true},
    };
  }

  protected accessor prefs_: EditorPrefs = loadPrefs();
  protected model_ = new TabModel();
  private theme_ = new ThemeController(() => this.requestUpdate());
  private matches_: Match[] = [];
  private matchIndex_ = -1;
  // Set whenever the document under matches_ may have changed (edits, tab
  // switches); forces a recompute before the offsets are used again.
  private searchStale_ = false;
  // Persistent editor-view per tab id. Rendering these stable instances (rather
  // than a re-generated template) makes Lit move the real element — with its
  // textarea content and undo stack — when the tab list changes, instead of
  // reusing elements by position (which showed a closed tab's content in the
  // wrong tab).
  private editors_ = new Map<number, EditorViewElement>();
  protected accessor tabs_: TabInfo[] = [];
  protected accessor activeId_: number = -1;
  protected accessor line_: number = 1;
  protected accessor column_: number = 1;

  override connectedCallback(): void {
    super.connectedCallback();
    this.theme_.setMode(this.prefs_.theme);
    this.initBlank_();
    this.consumeLaunchQueue_();
    window.addEventListener('beforeunload', (e) => this.onBeforeUnload_(e));
    document.addEventListener('keydown', (e) => this.onKeyDown_(e));
  }

  // Returns the persistent editor-view for a tab, creating it on first use and
  // (re)applying the current prefs and hidden state on every render.
  protected editorEl_(id: number): EditorViewElement {
    let el = this.editors_.get(id);
    if (!el) {
      el = document.createElement('editor-view');
      el.id = `ev-${id}`;
      el.addEventListener('text-changed', () => this.onTextChanged_(id));
      el.addEventListener('caret-changed', (e: Event) => this.onCaret_(
          id, (e as CustomEvent<{line: number, column: number}>).detail));
      this.editors_.set(id, el);
    }
    el.wordWrap = this.prefs_.wordWrap;
    el.fontFamily = this.prefs_.fontFamily;
    el.fontSize = this.prefs_.fontSize;
    el.setIndent({useSpaces: this.prefs_.useSpaces, width: this.prefs_.tabWidth});
    el.hidden = id !== this.activeId_;
    return el;
  }

  // Starts with a single blank tab.
  private initBlank_(): void {
    this.model_.add();
    this.syncTabs_();
    this.updateTitle_();
  }

  private syncTabs_(): void {
    this.activeId_ = this.model_.activeId;
    this.tabs_ = this.model_.tabs.map(item => ({
      id: item.id, name: item.file.fileName, dirty: item.file.isDirty}));
  }

  private editorFor_(id: number): EditorViewElement|null {
    return this.editors_.get(id) ?? null;
  }
  protected activeEditor_(): EditorViewElement|null {
    return this.editorFor_(this.model_.activeId);
  }

  protected selectTab_(id: number): void {
    this.model_.activate(id);
    this.searchStale_ = true;
    this.syncTabs_();
    this.updateComplete.then(() => {
      this.activeEditor_()?.focusEditor();
      this.refreshStatus_();
    });
  }

  protected reorderTabs_(d: {fromIndex: number, toIndex: number}): void {
    this.model_.move(d.fromIndex, d.toIndex);
    this.syncTabs_();
  }

  protected renameTab_(d: {id: number, name: string}): void {
    const tab = this.model_.tabs.find(item => item.id === d.id);
    if (tab) {
      tab.file.rename(d.name);
      this.syncTabs_();
      this.updateTitle_();
    }
  }

  protected newTab_(): void {
    this.model_.add();
    this.syncTabs_();
    this.updateComplete.then(() => this.activeEditor_()?.focusEditor());
  }

  protected async closeTab_(id: number): Promise<void> {
    const tab = this.model_.tabs.find(item => item.id === id);
    if (tab && tab.file.isDirty) {
      const dlg = this.shadowRoot.querySelector<ConfirmDialogElement>('#confirm')!;
      const choice = await dlg.ask(t('unsavedTabMsg'));
      if (choice === 'cancel') {
        return;
      }
      if (choice === 'save') {
        this.model_.activate(id);
        await this.doSave_();
        if (tab.file.isDirty) {
          return;  // save failed/cancelled; keep the tab open.
        }
      }
    }
    // Closing the last tab closes the window (the dirty check above already ran;
    // model_.close re-seeds an empty tab so no unsaved-changes prompt fires).
    const lastTab = this.model_.tabs.length <= 1;
    this.editors_.delete(id);
    this.model_.close(id);
    if (lastTab) {
      window.close();
      return;
    }
    this.syncTabs_();
    this.updateComplete.then(() => this.activeEditor_()?.focusEditor());
  }

  private onTextChanged_(id: number): void {
    const tab = this.model_.tabs.find(item => item.id === id);
    tab?.file.markDirty();
    this.searchStale_ = true;
    this.syncTabs_();
    this.updateTitle_();
  }

  private onCaret_(id: number, pos: {line: number, column: number}): void {
    if (id !== this.model_.activeId) {
      return;
    }
    this.line_ = pos.line;
    this.column_ = pos.column;
  }

  private refreshStatus_(): void {
    const ev = this.activeEditor_();
    if (ev) {
      this.line_ = ev.line;
      this.column_ = ev.column;
    }
  }

  protected indentLabel_(): string {
    const w = this.prefs_.tabWidth;
    return this.prefs_.useSpaces ? `${t('indentSpaces')}: ${w}`
                                 : `${t('indentTabSize')}: ${w}`;
  }

  private updateTitle_(): void {
    const f = this.model_.active.file;
    document.title = `${f.isDirty ? '*' : ''}${f.fileName} - ${t('appName')}`;
  }

  private consumeLaunchQueue_(): void {
    const lq = (window as any).launchQueue;
    if (!lq) { return; }
    lq.setConsumer(async (params: {files?: FileSystemFileHandle[]}) => {
      const handle = params.files?.[0];
      if (!handle) { return; }
      let opened: OpenedFile;
      try {
        opened = await FileController.readFile(handle);
      } catch (err) {
        this.reportOpenError_(err);
        return;
      }
      const active = this.model_.active;
      if (active.file.hasHandle || active.file.isDirty) {
        this.model_.add();
      }
      this.model_.active.file.adopt(handle, opened);
      this.syncTabs_();
      await this.updateComplete;
      this.activeEditor_()?.setText(opened.text);
      this.updateTitle_();
    });
  }

  // Surfaces a friendly toast for a failed open. Binary and over-size files get
  // dedicated messages; anything else is reported generically.
  private reportOpenError_(err: unknown): void {
    let msg: string;
    if (err instanceof FileTooLargeError) {
      const limitMb = Math.round(MAX_OPEN_BYTES / (1024 * 1024));
      const fileMb = (err.size / (1024 * 1024)).toFixed(1);
      msg = `${t('fileTooLarge')} (${fileMb} MB > ${limitMb} MB)`;
    } else if (err instanceof BinaryFileError) {
      msg = t('binaryFileError');
    } else {
      msg = t('openError');
    }
    this.shadowRoot.querySelector<ToastElement>('#toast')!.show(msg);
  }

  private file_(): FileController { return this.model_.active.file; }

  protected async onMenuAction_(e: CustomEvent<string>): Promise<void> {
    switch (e.detail) {
      case 'new': this.newTab_(); break;
      case 'new-window': this.newWindow_(); break;
      case 'open': await this.doOpen_(); break;
      case 'save': await this.doSave_(); break;
      case 'save-as': await this.doSaveAs_(); break;
      case 'font': this.openFontDialog_(); break;
      case 'print': this.doPrint_(); break;
      case 'goto': this.gotoDialog_().show(); break;
      case 'find': this.finder_().show(); break;
      case 'about': this.aboutDialog_().show(); break;
    }
  }

  private async doOpen_(): Promise<void> {
    let handle: FileSystemFileHandle|null;
    try {
      handle = await FileController.pickHandle();
    } catch {
      return;  // Picker dismissed (AbortError) — nothing to open.
    }
    if (!handle) { return; }
    // Read and validate before touching any tab, so a rejected (e.g. binary)
    // file leaves no empty tab behind.
    let opened: OpenedFile;
    try {
      opened = await FileController.readFile(handle);
    } catch (err) {
      this.reportOpenError_(err);
      return;
    }
    const active = this.model_.active;
    if (active.file.hasHandle || active.file.isDirty) {
      this.model_.add();
      this.syncTabs_();
      await this.updateComplete;
    }
    this.model_.active.file.adopt(handle, opened);
    this.activeEditor_()?.setText(opened.text);
    this.syncTabs_();
    this.updateTitle_();
  }

  private async doSave_(): Promise<void> {
    const ev = this.activeEditor_();
    if (!ev) { return; }
    const result = await this.file_().save(ev.getText());
    if (result === 'needs-save-as') { await this.doSaveAs_(); return; }
    this.reportSave_(result);
  }

  private async doSaveAs_(): Promise<void> {
    const ev = this.activeEditor_();
    if (!ev) { return; }
    const result = await this.file_().saveAs(ev.getText());
    this.reportSave_(result);
  }

  private reportSave_(result: SaveResult): void {
    if (result === 'error') {
      this.shadowRoot.querySelector<ToastElement>('#toast')!
          .show(t('saveError'));
    }
    this.syncTabs_();
    this.updateTitle_();
  }

  protected indentValue_(): string {
    return this.prefs_.useSpaces ? String(this.prefs_.tabWidth) : 'tab';
  }

  protected setWordWrap_(on: boolean): void {
    this.prefs_.wordWrap = on;
    savePrefs(this.prefs_);
    this.requestUpdate();
  }

  protected setTheme_(theme: ThemeMode): void {
    this.prefs_.theme = theme;
    this.theme_.setMode(theme);
    savePrefs(this.prefs_);
    this.requestUpdate();
  }

  protected setIndentPref_(value: string): void {
    if (value === 'tab') {
      this.prefs_.useSpaces = false;
      this.prefs_.tabWidth = 4;
    } else {
      this.prefs_.useSpaces = true;
      this.prefs_.tabWidth = parseInt(value, 10);
    }
    savePrefs(this.prefs_);
    this.requestUpdate();
  }

  // ── Encoding / line ending (per file, driven from the status bar) ────────

  // Guarded against an empty model: the status bar is bound during the first
  // render, which CrLitElement runs before connectedCallback seeds the initial
  // tab. Touching model_.active there would auto-create a tab (its getter adds
  // one when empty), so the seed tab would become the *second* -- two blank
  // tabs on launch. Fall back to the defaults until a real tab exists.
  protected encoding_(): string {
    return this.model_.tabs.length > 0 ? this.model_.active.file.encoding :
                                         'utf-8';
  }
  protected eol_(): Eol {
    return this.model_.tabs.length > 0 ? this.model_.active.file.eol : 'LF';
  }

  // Re-reads the current document under the chosen encoding. A view change, not
  // an edit: the buffer is replaced without dirtying the tab (setText is
  // programmatic, so it fires no input event). An unsaved buffer has no bytes
  // to re-decode, so its encoding is fixed at UTF-8; re-rendering there snaps
  // the dropdown back rather than leaving it on a value that did nothing.
  protected onSetEncoding_(e: CustomEvent<string>): void {
    const text = this.file_().redecode(e.detail);
    if (text !== null) {
      this.activeEditor_()?.setText(text);
    }
    this.requestUpdate();
  }

  protected onSetEol_(e: CustomEvent<string>): void {
    this.file_().setEol(e.detail as Eol);
    this.updateTitle_();  // dirties the tab; reflect the * marker
    this.requestUpdate();
  }

  private newWindow_(): void {
    chrome.send('newWindow');
  }

  // Prints the active document via a light-DOM <pre> (print CSS in index.html
  // hides the app and shows only this), avoiding shadow-DOM print pitfalls.
  private doPrint_(): void {
    const ev = this.activeEditor_();
    const pre = document.getElementById('print-doc');
    if (ev && pre) {
      pre.textContent = ev.getText();
      window.print();
    }
  }

  private gotoDialog_(): GotoDialogElement {
    return this.shadowRoot.querySelector<GotoDialogElement>('#goto')!;
  }

  private aboutDialog_(): AboutDialogElement {
    return this.shadowRoot.querySelector<AboutDialogElement>('#about')!;
  }

  private openFontDialog_(): void {
    const dlg = this.shadowRoot.querySelector<FontDialogElement>('#font')!;
    dlg.show({family: this.prefs_.fontFamily, size: this.prefs_.fontSize});
  }

  protected onFontApply_(choice: FontChoice): void {
    this.prefs_.fontFamily = choice.family;
    this.prefs_.fontSize = choice.size;
    savePrefs(this.prefs_);
    this.requestUpdate();
  }

  private changeFontSize_(delta: number): void {
    this.prefs_.fontSize = clampFontSize(this.prefs_.fontSize + delta);
    savePrefs(this.prefs_);
    this.requestUpdate();
  }

  private resetFontSize_(): void {
    this.prefs_.fontSize = DEFAULT_FONT_SIZE;
    savePrefs(this.prefs_);
    this.requestUpdate();
  }

  private finder_(): FindReplaceDialogElement {
    return this.shadowRoot.querySelector<FindReplaceDialogElement>('#finder')!;
  }

  // Rebuilds the match set from the active editor whenever the query or any
  // toggle changes; updates the dialog's counter / invalid-regex state.
  protected recomputeSearch_(): void {
    const finder = this.finder_();
    const ev = this.activeEditor_();
    this.matchIndex_ = -1;
    const re = finder.findValue ? buildRegExp(finder.findValue, finder.opts())
                                : null;
    if (finder.findValue && !re) {
      finder.invalid = true;
      this.matches_ = [];
      this.setMatchLabel_();
      return;
    }
    finder.invalid = false;
    this.matches_ = (re && ev) ? findMatches(ev.getText(), re) : [];
    this.searchStale_ = false;
    this.setMatchLabel_();
  }

  // Match offsets go stale the moment the document is edited or the active
  // tab changes; recompute before navigating or replacing so a stale offset
  // never selects (or worse, overwrites) unrelated text.
  private ensureFreshMatches_(): void {
    if (this.searchStale_) {
      this.recomputeSearch_();
    }
  }

  private setMatchLabel_(): void {
    const total = this.matches_.length;
    const cur = this.matchIndex_ >= 0 ? this.matchIndex_ + 1 : 0;
    this.finder_().matchLabel = `${cur}/${total}`;
  }

  protected onFindNext_(): void { this.navigateMatch_(true); }
  protected onFindPrev_(): void { this.navigateMatch_(false); }

  private navigateMatch_(forward: boolean): void {
    this.ensureFreshMatches_();
    const ev = this.activeEditor_();
    if (!ev || this.matches_.length === 0) { return; }
    const n = this.matches_.length;
    let idx: number;
    if (this.matchIndex_ >= 0) {
      idx = forward ? (this.matchIndex_ + 1) % n
                    : (this.matchIndex_ - 1 + n) % n;
    } else {
      idx = pickMatch(this.matches_, ev.caretIndex, forward);
    }
    this.matchIndex_ = idx;
    const m = this.matches_[idx]!;
    ev.selectRange(m.start, m.end);  // focuses → the match is visibly selected
    this.setMatchLabel_();
  }

  protected onReplaceOne_(): void {
    this.ensureFreshMatches_();
    const ev = this.activeEditor_();
    if (!ev || this.matches_.length === 0) { return; }
    if (this.matchIndex_ < 0) { this.navigateMatch_(true); }
    if (this.matchIndex_ < 0) { return; }
    const m = this.matches_[this.matchIndex_]!;
    ev.selectRange(m.start, m.end);
    // execCommand-based edit fires text-changed (dirty/autosave) itself.
    ev.replaceSelection(this.finder_().replaceValue);
    this.recomputeSearch_();
    this.navigateMatch_(true);
    this.finder_().focusReplace();
  }

  protected onReplaceAll_(): void {
    this.ensureFreshMatches_();
    const ev = this.activeEditor_();
    const finder = this.finder_();
    const re = buildRegExp(finder.findValue, finder.opts());
    // Zero matches: rewriting the document with identical text would still
    // mark it dirty and push a bogus undo entry.
    if (!ev || !re || this.matches_.length === 0) { return; }
    // In non-regex mode treat the replacement literally ($ is not a backref).
    const repl = finder.opts().regex ? finder.replaceValue
                                     : finder.replaceValue.replace(/\$/g, '$$$$');
    ev.replaceAll(ev.getText().replace(re, repl));
    this.recomputeSearch_();
  }

  private onKeyDown_(e: KeyboardEvent): void {
    // While the find panel is open, Enter cycles matches and Escape closes it,
    // even when focus has moved into the editor. When the find/replace inputs
    // themselves are focused they handle Enter/Escape (skip here), and when
    // another dialog (go-to-line, font, confirm) has focus its keys are its
    // own — hijacking Enter there would jump the caret to a match.
    if (this.finder_().open && !e.ctrlKey) {
      const focused = this.shadowRoot.activeElement;
      const inFinder = focused === this.finder_();
      const inOtherDialog =
          focused !== null && !inFinder && focused !== this.activeEditor_();
      if (e.key === 'Enter' && !inFinder && !inOtherDialog) {
        e.preventDefault();
        if (e.shiftKey) { this.onFindPrev_(); } else { this.onFindNext_(); }
        return;
      }
      if (e.key === 'Escape' && !inFinder && !inOtherDialog) {
        e.preventDefault();
        this.finder_().hide();
        this.activeEditor_()?.focusEditor();
        return;
      }
    }
    if (!e.ctrlKey) { return; }
    const k = e.key.toLowerCase();
    if (k === 's' && !e.shiftKey) { e.preventDefault(); void this.doSave_(); }
    else if (k === 's' && e.shiftKey) { e.preventDefault(); void this.doSaveAs_(); }
    else if (k === 'o') { e.preventDefault(); void this.doOpen_(); }
    else if (k === 't') { e.preventDefault(); this.newTab_(); }
    else if (k === 'w') { e.preventDefault(); void this.closeTab_(this.model_.activeId); }
    else if (k === 'n') { e.preventDefault(); this.newWindow_(); }
    else if (k === 'f') { e.preventDefault(); this.finder_().show(false); }
    else if (k === 'h') { e.preventDefault(); this.finder_().show(true); }
    else if (k === 'g') { e.preventDefault(); this.gotoDialog_().show(); }
    else if (k === '=' || k === '+') { e.preventDefault(); this.changeFontSize_(1); }
    else if (k === '-' || k === '_') { e.preventDefault(); this.changeFontSize_(-1); }
    else if (k === '0') { e.preventDefault(); this.resetFontSize_(); }
    else if (k === 'p') { e.preventDefault(); this.doPrint_(); }
    else if (k === 'tab') {
      e.preventDefault();
      if (e.shiftKey) { this.model_.prev(); } else { this.model_.next(); }
      this.syncTabs_();
      this.updateComplete.then(() => this.activeEditor_()?.focusEditor());
    }
  }

  // Warns before discarding unsaved changes when the window/last tab is closed.
  private onBeforeUnload_(e: BeforeUnloadEvent): void {
    if (this.model_.anyDirty()) { e.preventDefault(); e.returnValue = ''; }
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'text-editor-app': TextEditorAppElement;
  }
}

customElements.define(TextEditorAppElement.is, TextEditorAppElement);
