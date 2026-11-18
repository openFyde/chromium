// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview Polymer element for the end-of-OOBE VNC setup screen. Lets
 * the (remotely connected) user keep the fydeos-vnc service enabled or
 * disable it. A password can be set later in chrome://os-settings.
 */

import '//resources/ash/common/cr_elements/icons.html.js';
import '//resources/polymer/v3_0/iron-icon/iron-icon.js';
import '../../components/oobe_icons.html.js';
import '../../components/buttons/oobe_text_button.js';
import '../../components/common_styles/oobe_common_styles.css.js';
import '../../components/common_styles/oobe_dialog_host_styles.css.js';
import '../../components/dialogs/oobe_adaptive_dialog.js';

import {PolymerElement} from '//resources/polymer/v3_0/polymer/polymer_bundled.min.js';

import {OobeUiState} from '../../components/display_manager_types.js';
import {LoginScreenMixin} from '../../components/mixins/login_screen_mixin.js';
import {OobeDialogHostMixin} from '../../components/mixins/oobe_dialog_host_mixin.js';
import {OobeI18nMixin} from '../../components/mixins/oobe_i18n_mixin.js';

import {getTemplate} from './fyde_vnc_setup.html.js';

const FydeVncSetupBase =
    OobeDialogHostMixin(LoginScreenMixin(OobeI18nMixin(PolymerElement)));

export class FydeVncSetup extends FydeVncSetupBase {
  static get is() {
    return 'fyde-vnc-setup-element' as const;
  }

  static get template() {
    return getTemplate();
  }

  override ready() {
    super.ready();
    this.initializeLoginScreen('FydeVncSetupScreen');
  }

  override getOobeUIInitialState() {
    return OobeUiState.ONBOARDING;
  }

  private onDisableClicked_() {
    this.userActed('disable');
  }

  private onEnableClicked_() {
    this.userActed('enable');
  }
}

declare global {
  interface HTMLElementTagNameMap {
    [FydeVncSetup.is]: FydeVncSetup;
  }
}

customElements.define(FydeVncSetup.is, FydeVncSetup);
