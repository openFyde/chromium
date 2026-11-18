// Copyright 2026 The FydeOS Authors
import {html} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {AppMenuElement} from './app_menu.js';
import {t} from './i18n.js';

export function getHtml(this: AppMenuElement) {
  return html`
      <cros-menu id="menu" .anchorElement=${this.anchorEl} .open=${this.open}
          .hasOverflow=${true} @closed=${this.onClosed_}>
        <cros-menu-item headline=${t('menuNew')}
            @cros-menu-item-triggered=${() => this.act_('new')}></cros-menu-item>
        <cros-menu-item headline=${t('menuNewWindow')}
            @cros-menu-item-triggered=${() => this.act_('new-window')}></cros-menu-item>
        <cros-menu-separator></cros-menu-separator>
        <cros-menu-item headline=${t('menuOpen')}
            @cros-menu-item-triggered=${() => this.act_('open')}></cros-menu-item>
        <cros-menu-item headline=${t('menuSave')}
            @cros-menu-item-triggered=${() => this.act_('save')}></cros-menu-item>
        <cros-menu-item headline=${t('menuSaveAs')}
            @cros-menu-item-triggered=${() => this.act_('save-as')}></cros-menu-item>
        <cros-menu-item headline=${t('menuPrint')}
            @cros-menu-item-triggered=${() => this.act_('print')}></cros-menu-item>
        <cros-menu-separator></cros-menu-separator>
        <cros-menu-item headline=${t('menuFind')}
            @cros-menu-item-triggered=${() => this.act_('find')}></cros-menu-item>
        <cros-menu-item headline=${t('gotoTitle')}
            @cros-menu-item-triggered=${() => this.act_('goto')}></cros-menu-item>
        <cros-menu-separator></cros-menu-separator>
        <cros-menu-item headline=${t('menuFont')}
            @cros-menu-item-triggered=${() => this.act_('font')}></cros-menu-item>
        <cros-menu-item headline=${t('fieldWrap')} ?checked=${this.wordWrap}
            @cros-menu-item-triggered=${this.toggleWrap_}></cros-menu-item>
        <cros-sub-menu-item headline=${t('fieldTheme')}>
          <cros-menu slot="submenu">
            ${this.themeOptions_().map(m => html`
              <cros-menu-item headline=${this.themeLabel_(m)}
                  ?checked=${this.theme === m}
                  @cros-menu-item-triggered=${() =>
                      this.fire('set-theme', m)}></cros-menu-item>`)}
          </cros-menu>
        </cros-sub-menu-item>
        <cros-sub-menu-item headline=${t('fieldIndent')}>
          <cros-menu slot="submenu">
            ${this.indentOptions_().map(o => html`
              <cros-menu-item headline=${o.label}
                  ?checked=${this.indent === o.value}
                  @cros-menu-item-triggered=${() =>
                      this.fire('set-indent', o.value)}></cros-menu-item>`)}
          </cros-menu>
        </cros-sub-menu-item>
        <cros-menu-separator></cros-menu-separator>
        <cros-menu-item headline=${t('menuAbout')}
            @cros-menu-item-triggered=${() => this.act_('about')}></cros-menu-item>
      </cros-menu>`;
}
