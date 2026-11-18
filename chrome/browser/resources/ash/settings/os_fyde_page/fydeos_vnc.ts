// Copyright 2026 The FydeOS Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import 'chrome://resources/ash/common/cr_elements/cr_toggle/cr_toggle.js';
import 'chrome://resources/ash/common/cr_elements/cr_button/cr_button.js';
import 'chrome://resources/ash/common/cr_elements/cr_input/cr_input.js';
import 'chrome://resources/ash/common/cr_elements/cr_dialog/cr_dialog.js';

import {PolymerElement} from 'chrome://resources/polymer/v3_0/polymer/polymer_bundled.min.js';
import {I18nMixin} from 'chrome://resources/ash/common/cr_elements/i18n_mixin.js';
import {WebUiListenerMixin} from 'chrome://resources/ash/common/cr_elements/web_ui_listener_mixin.js';
import {sendWithPromise} from 'chrome://resources/js/cr.js';

import {getTemplate} from './fydeos_vnc.html.js';

const FydeSettingsVncPageElementBase =
    WebUiListenerMixin(I18nMixin(PolymerElement));

class FydeSettingsVncPageElement extends FydeSettingsVncPageElementBase {
  static get is() {
    return 'os-settings-fydeos-vnc';
  }

  static get template() {
    return getTemplate();
  }

  static get properties() {
    return {
      vncEnabled_: {
        type: Boolean,
        value: false,
      },
      vncPasswordInput_: {
        type: String,
        value: '',
      },
      vncAllowInsecure_: {
        type: Boolean,
        value: false,
      },
      boundIp_: {
        type: String,
        value: '',
      },
      fingerprint_: {
        type: String,
        value: '',
      },
      webUrl_: {
        type: String,
        computed: 'computeWebUrl_(boundIp_)',
      },
      showPasswordDialog_: {
        type: Boolean,
        value: false,
      },
      // True when the dialog was opened by the "Allow insecure clients"
      // toggle going OFF → ON, false when opened by the row button.
      // The dialog conditionally shows an extra explanation in that case.
      passwordDialogIsInsecurePrompt_: {
        type: Boolean,
        value: false,
      },
    };
  }

  private vncEnabled_: boolean;
  private vncPasswordInput_: string;
  private vncAllowInsecure_: boolean;
  private boundIp_: string;
  private fingerprint_: string;
  private webUrl_: string;
  private showPasswordDialog_: boolean;
  private passwordDialogIsInsecurePrompt_: boolean;

  override connectedCallback() {
    super.connectedCallback();
    sendWithPromise<boolean>('getVncEnabled').then((enabled) => {
      this.vncEnabled_ = enabled;
      if (enabled) this.refreshStatus_();
    });
    sendWithPromise<boolean>('getVncAllowInsecure').then((allow) => {
      this.vncAllowInsecure_ = allow;
    });
  }

  private refreshStatus_(retriesLeft: number = 8) {
    sendWithPromise<{state?: string, fingerprint?: string, boundIp?: string}>(
        'getVncStatus').then((status) => {
          this.fingerprint_ = status.fingerprint || '';
          this.boundIp_ = status.boundIp || '';
          // Daemon may still be transitioning Disabled → Listening (port
          // re-bind, permission_broker round-trip, framesink probe).
          // Poll until we see a bound IP or run out of retries (~4 s
          // total at 500 ms intervals).
          if (!this.boundIp_ && this.vncEnabled_ && retriesLeft > 0) {
            setTimeout(() => this.refreshStatus_(retriesLeft - 1), 500);
          }
        });
  }

  computeWebUrl_(ip: string): string {
    return ip ? `https://${ip}:6080/vnc.html?host=${ip}&port=6080&encrypt=1` : '';
  }

  onVncEnabledChange_() {
    chrome.send('setVncEnabled', [this.vncEnabled_]);
    // Daemon takes a moment to bind once enabled; small delay before
    // status refresh keeps the URL row from briefly going blank.
    if (this.vncEnabled_) {
      this.refreshStatus_();
    } else {
      this.boundIp_ = '';
      this.fingerprint_ = '';
    }
  }

  // Password row → button → dialog. The dialog has one password
  // field. Save: empty input clears the password; non-empty sets it
  // (using the insecure path if the VncAuth toggle is on). Cancel:
  // discards input.
  onVncPasswordChangeClick_() {
    this.vncPasswordInput_ = '';
    this.passwordDialogIsInsecurePrompt_ = false;
    this.showPasswordDialog_ = true;
  }

  onVncPasswordDialogSave_() {
    if (!this.vncPasswordInput_) {
      chrome.send('clearVncPassword');
    } else if (this.vncAllowInsecure_) {
      chrome.send('setVncInsecurePassword', [this.vncPasswordInput_]);
    } else {
      chrome.send('setVncPassword', [this.vncPasswordInput_]);
    }
    this.vncPasswordInput_ = '';
    this.showPasswordDialog_ = false;
  }

  onVncPasswordDialogCancel_() {
    this.vncPasswordInput_ = '';
    this.showPasswordDialog_ = false;
  }

  onVncPasswordDialogKeyDown_(e: KeyboardEvent) {
    if (e.key === 'Enter') {
      this.onVncPasswordDialogSave_();
    }
  }

  // Toggling the "allow insecure" switch flips the daemon's VncAuth
  // advertise state. Turning it OFF immediately wipes the plaintext
  // mirror server-side; turning it ON does NOT magically populate the
  // mirror — the user must re-set the password while the toggle is
  // on, so we proactively pop the password dialog with an extra note.
  onVncAllowInsecureChange_() {
    chrome.send('setVncAllowInsecure', [this.vncAllowInsecure_]);
    if (!this.vncAllowInsecure_) {
      chrome.send('clearVncInsecurePassword');
      return;
    }
    this.vncPasswordInput_ = '';
    this.passwordDialogIsInsecurePrompt_ = true;
    this.showPasswordDialog_ = true;
  }

  // Wipe the on-disk self-signed cert + key and ask the daemon to
  // generate a fresh pair. After the round-trip the daemon updates
  // its fingerprint; we then refresh the status row to show the new
  // one. Settings UI doesn't block the call — the user just sees the
  // fingerprint change once the daemon's done.
  onVncRegenerateCert_() {
    chrome.send('regenerateVncCertificate');
    // Keep the old fingerprint visible until the daemon answers with
    // the new one — wiping it would briefly collapse the entire row.
    // refreshStatus_ polls until boundIp is populated AND will set
    // fingerprint_ from the daemon's GetStatus reply; since we never
    // cleared boundIp here, it just overwrites in place.
    setTimeout(() => this.refreshStatus_(), 500);
  }
}

customElements.define(
    FydeSettingsVncPageElement.is, FydeSettingsVncPageElement);
