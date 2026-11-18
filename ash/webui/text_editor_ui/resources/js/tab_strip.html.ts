// Copyright 2026 The FydeOS Authors
import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {TabStripElement} from './tab_strip.js';
import {t} from './i18n.js';

export function getHtml(this: TabStripElement) {
  return html`
      ${this.tabs.map((tab, index) => html`
        <div class="tab ${tab.id === this.activeId ? 'active' : ''}"
            draggable=${this.editingId_ === tab.id ? 'false' : 'true'}
            @dragstart=${() => this.dragIndex_ = index}
            @dragover=${(e: DragEvent) => e.preventDefault()}
            @drop=${(e: DragEvent) => this.onDrop_(e, index)}
            @mousedown=${(e: MouseEvent) => this.onTabMouseDown_(e, tab.id)}>
          ${this.editingId_ === tab.id ? html`
            <input class="rename" .value=${tab.name}
                @mousedown=${(e: Event) => e.stopPropagation()}
                @keydown=${(e: KeyboardEvent) => this.onRenameKey_(e)}
                @blur=${(e: Event) => this.commitRename_(e, tab.id)}>` : html`
            <span class="name"
                @dblclick=${() => this.startRename_(tab.id)}>${
                tab.name || t('untitled')}</span>
            ${tab.dirty ? html`<span class="dot"></span>` : ''}
            <button class="close" title=${t('tabClose')}
                aria-label=${t('tabClose')}
                @mousedown=${(e: Event) => e.stopPropagation()}
                @click=${(e: Event) => this.close_(e, tab.id)}>✕</button>`}
        </div>`)}
      <button class="new" title=${t('tabNewTab')} @click=${this.new_}>＋</button>`;
}
