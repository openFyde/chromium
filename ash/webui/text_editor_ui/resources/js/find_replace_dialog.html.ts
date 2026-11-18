// Copyright 2026 The FydeOS Authors
import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {FindReplaceDialogElement} from './find_replace_dialog.js';
import {t} from './i18n.js';

export function getHtml(this: FindReplaceDialogElement) {
  return html`
      <div class="box">
        <div class="row">
          <button class="expander" title=${t('findToggleReplace')}
              @click=${this.toggleExpand_}>${this.expanded ? '﹀' : '›'}</button>
          <input id="find" placeholder=${t('findPlaceholder')} .value=${this.findText_}
              @input=${this.onFindInput_} @keydown=${this.onFindKeydown_}>
          <button class="toggle ${this.caseSensitive ? 'on' : ''}"
              title=${t('findMatchCase')}
              @click=${() => this.toggle_('caseSensitive')}>Aa</button>
          <button class="toggle ww ${this.wholeWord ? 'on' : ''}"
              title=${t('findWholeWord')}
              @click=${() => this.toggle_('wholeWord')}>ab</button>
          <button class="toggle ${this.regex ? 'on' : ''}"
              title=${t('findRegex')}
              @click=${() => this.toggle_('regex')}>.*</button>
          <span class="count ${this.invalid ? 'err' : ''}">${
              this.invalid ? '!' : this.matchLabel}</span>
          <button class="icon" title=${t('findPrev')}
              @click=${() => this.fire('find-prev')}>◀</button>
          <button class="icon" title=${t('findNext')}
              @click=${() => this.fire('find-next')}>▶</button>
          <button class="icon" @click=${this.hide}>✕</button>
        </div>
        ${this.expanded ? html`
          <div class="row replace-row">
            <input id="replace" placeholder=${t('replacePlaceholder')}
                .value=${this.replaceText_}
                @input=${(e: Event) => this.replaceText_ =
                    (e.target as HTMLInputElement).value}
                @keydown=${this.onReplaceKeydown_}>
            <button @click=${() => this.fire('replace-one')}>${t('replaceOne')}</button>
            <button @click=${() => this.fire('replace-all')}>${t('replaceAll')}</button>
          </div>` : ''}
      </div>`;
}
