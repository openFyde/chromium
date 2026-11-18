// Copyright 2026 The FydeOS Authors
import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getHtml} from './tab_strip.html.js';

export interface TabInfo {
  id: number;
  name: string;
  dirty: boolean;
}

export class TabStripElement extends CrLitElement {
  static get is() { return 'tab-strip' as const; }

  static override styles: CSSResultGroup = css`
      :host {
        display: flex; align-items: stretch; height: 34px;
        background: var(--te-tab-bg); overflow-x: auto;
      }
      .tab {
        display: flex; align-items: center; gap: 8px;
        padding: 0 10px; max-width: 200px; cursor: pointer;
        font-size: 13px; color: var(--te-chrome-fg);
        border-right: 1px solid var(--te-separator);
        white-space: nowrap;
      }
      .tab.active {
        background: var(--te-tab-active-bg);
        box-shadow: inset 0 -2px 0 var(--te-accent);
        color: var(--te-fg);
      }
      .tab:hover:not(.active) { background: var(--te-hover); }
      .name { overflow: hidden; text-overflow: ellipsis; }
      .rename { width: 120px; font: inherit; padding: 1px 4px;
        border: 1px solid var(--te-accent); border-radius: 4px;
        background: var(--te-bg); color: var(--te-fg); outline: none; }
      .dot { width: 8px; height: 8px; border-radius: 50%;
        background: var(--te-accent); flex: none; }
      .close {
        border: none; background: transparent; cursor: pointer;
        color: inherit; font-size: 14px; line-height: 1; padding: 2px 4px;
        border-radius: 4px;
      }
      .close:hover { background: var(--te-hover); }
      .new {
        border: none; background: transparent; cursor: pointer;
        color: var(--te-chrome-fg); font-size: 18px; padding: 0 12px;
      }
      .new:hover { background: var(--te-hover); }`;

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      tabs: {type: Array},
      activeId: {type: Number},
      editingId_: {type: Number, state: true},
      dragIndex_: {type: Number, state: true},
    };
  }

  accessor tabs: TabInfo[] = [];
  accessor activeId: number = -1;
  protected accessor editingId_: number = -1;
  protected accessor dragIndex_ = -1;
  private renameCancelled_ = false;

  protected onTabMouseDown_(e: MouseEvent, id: number): void {
    if (e.button === 1) {  // middle-click closes the tab
      e.preventDefault();
      this.fire('tab-close', id);
      return;
    }
    if (e.button === 0) {
      this.select_(id);
    }
  }

  protected onDrop_(e: DragEvent, toIndex: number): void {
    e.preventDefault();
    if (this.dragIndex_ >= 0 && this.dragIndex_ !== toIndex) {
      this.fire('tab-reorder', {fromIndex: this.dragIndex_, toIndex});
    }
    this.dragIndex_ = -1;
  }

  protected startRename_(id: number): void {
    this.renameCancelled_ = false;
    this.editingId_ = id;
    this.updateComplete.then(() => {
      const input = this.shadowRoot.querySelector<HTMLInputElement>('.rename');
      input?.focus();
      input?.select();
    });
  }

  protected onRenameKey_(e: KeyboardEvent): void {
    if (e.key === 'Enter') {
      e.preventDefault();
      (e.target as HTMLInputElement).blur();  // commits via the blur handler
    } else if (e.key === 'Escape') {
      e.preventDefault();
      this.renameCancelled_ = true;
      this.editingId_ = -1;  // removes the input → blur fires but is ignored
    }
  }

  protected commitRename_(e: Event, id: number): void {
    if (this.renameCancelled_) {
      this.renameCancelled_ = false;
      return;
    }
    const value = (e.target as HTMLInputElement).value.trim();
    this.editingId_ = -1;
    if (value) {
      this.fire('tab-rename', {id, name: value});
    }
  }

  private select_(id: number): void {
    this.fire('tab-select', id);
  }

  protected close_(e: Event, id: number): void {
    e.stopPropagation();
    this.fire('tab-close', id);
  }

  protected new_(): void {
    this.fire('tab-new');
  }
}

declare global {
  interface HTMLElementTagNameMap { 'tab-strip': TabStripElement; }
}

customElements.define(TabStripElement.is, TabStripElement);
