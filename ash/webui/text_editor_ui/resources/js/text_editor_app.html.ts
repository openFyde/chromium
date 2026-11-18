// Copyright 2026 The FydeOS Authors
import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {FontChoice} from './font_dialog.js';
import type {ThemeMode} from './prefs.js';
import type {TextEditorAppElement} from './text_editor_app.js';

export function getHtml(this: TextEditorAppElement) {
  return html`
      <top-bar @menu-action=${this.onMenuAction_}
          .wordWrap=${this.prefs_.wordWrap}
          .theme=${this.prefs_.theme}
          .indent=${this.indentValue_()}
          @set-word-wrap=${(e: CustomEvent<boolean>) =>
              this.setWordWrap_(e.detail)}
          @set-theme=${(e: CustomEvent<ThemeMode>) => this.setTheme_(e.detail)}
          @set-indent=${(e: CustomEvent<string>) =>
              this.setIndentPref_(e.detail)}></top-bar>
      <tab-strip .tabs=${this.tabs_} .activeId=${this.activeId_}
          @tab-select=${(e: CustomEvent<number>) => this.selectTab_(e.detail)}
          @tab-close=${(e: CustomEvent<number>) => void this.closeTab_(e.detail)}
          @tab-reorder=${(e: CustomEvent<{fromIndex: number, toIndex: number}>) =>
              this.reorderTabs_(e.detail)}
          @tab-rename=${(e: CustomEvent<{id: number, name: string}>) =>
              this.renameTab_(e.detail)}
          @tab-new=${this.newTab_}></tab-strip>
      <div class="stack">
        ${this.model_.tabs.map(item => this.editorEl_(item.id))}
      </div>
      <status-bar .line=${this.line_} .column=${this.column_}
          .indent=${this.indentValue_()}
          .encoding=${this.encoding_()}
          .eol=${this.eol_()}
          @set-indent=${(e: CustomEvent<string>) => this.setIndentPref_(e.detail)}
          @set-encoding=${this.onSetEncoding_}
          @set-eol=${this.onSetEol_}></status-bar>
      <find-replace-dialog id="finder"
          @search-changed=${this.recomputeSearch_}
          @find-next=${this.onFindNext_}
          @find-prev=${this.onFindPrev_}
          @replace-one=${this.onReplaceOne_}
          @replace-all=${this.onReplaceAll_}></find-replace-dialog>
      <goto-dialog id="goto" @goto=${(e: CustomEvent<number>) =>
          this.activeEditor_()?.goToLine(e.detail)}></goto-dialog>
      <font-dialog id="font"
          @font-apply=${(e: CustomEvent<FontChoice>) =>
              this.onFontApply_(e.detail)}></font-dialog>
      <confirm-dialog id="confirm"></confirm-dialog>
      <about-dialog id="about"></about-dialog>
      <app-toast id="toast"></app-toast>`;
}
