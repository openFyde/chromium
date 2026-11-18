// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import 'chrome://resources/cros_components/button/button.js';
import './device_card.js';
import './flash_card.js';
import './flash_progress.js';
import './image_card.js';
import './step_row.js';

import {ColorChangeUpdater} from 'chrome://resources/cr_components/color_change_listener/colors_css_updater.js';
import {CrLitElement, css} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {CSSResultGroup} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import {getCallbackRouter, getPageHandler} from './mojo_interface_provider.js';
import {FlashError} from './usb_imager.mojom-webui.js';
import type {Progress, RemovableDevice} from './usb_imager.mojom-webui.js';
import {flashDeviceLost, initialState, isWriting, reduce} from './wizard_state.js';
import type {WizardAction, WizardState} from './wizard_state.js';
import {getHtml} from './usb_imager_app.html.js';

export class UsbImagerAppElement extends CrLitElement {
  static get is() {
    return 'usb-imager-app';
  }

  static override get styles(): CSSResultGroup {
    return css`
      /* The column is centred vertically as a unit. "safe" keeps the top
         reachable if the content ever grows past the viewport, where a plain
         "center" would clip it. */
      :host {
        display: flex;
        flex-direction: column;
        justify-content: safe center;
        min-height: 100vh;
        box-sizing: border-box;
        padding: 40px 32px;
        /* Holds the redesign's ~620px content column plus the 32px badge rail
           and its 24px gutter, then a little breathing room. */
        max-width: 640px;
        margin: 0 auto;
        color: var(--cros-sys-on_surface);
      }
      h1 {
        font-size: 28px;
        font-weight: 600;
        color: var(--cros-sys-on_surface);
        margin: 0 0 40px;
      }
      /* Flex, not block: whitespace between the <step-row> elements would
         otherwise become anonymous inline boxes and break the connector rail
         into disconnected segments. */
      .board {
        display: flex;
        flex-direction: column;
      }
      flash-card {
        margin-top: 48px;
      }
      /* Reserve the status strip's space at all times so the Flash button keeps
         a constant distance from the drive field whether or not a flash is
         running. Sized to the one-line "Writing… NN%" + bar; the height holds
         idle → writing → done steady. */
      .progress-slot {
        margin-top: 20px;
        min-height: 34px;
      }
      flash-progress {
        display: block;
      }
      /* The Choose-image primary button is brand-coloured to match the design;
         the Change (secondary) variant is outlined and inherits neutral
         tokens, so this override only reaches the filled state. on_primary is
         pinned white too, or the label goes black on the pink fill in dark
         mode (see flash-card). */
      .row-action {
        --cros-sys-primary: var(--imager-brand);
        --cros-sys-on_primary: #fff;
      }
    `;
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      state_: {type: Object, state: true},
    };
  }

  protected accessor state_: WizardState = initialState();

  override connectedCallback() {
    super.connectedCallback();

    // Without this the CrOS colour tokens are resolved once and never again,
    // so switching the system between light and dark leaves the app on the
    // palette it happened to start with.
    ColorChangeUpdater.forDocument().start();

    const router = getCallbackRouter();

    router.onDeviceListChanged.addListener((devices: RemovableDevice[]) => {
      // Losing the drive mid-write is terminal: say so immediately instead of
      // leaving the progress bar running until the daemon eventually fails.
      const lost = flashDeviceLost(this.state_, devices);
      this.dispatch_({type: 'devices', devices});
      if (lost) {
        this.dispatch_({type: 'error', error: FlashError.kDeviceGone});
      }
    });

    router.onProgress.addListener((progress: Progress) => {
      if (!isWriting(this.state_.phase)) {
        return;  // Stale update from a flash we already finished reporting.
      }
      // Progress keeps arriving while a cancelled burn winds down; showing it
      // is what tells the user the drive is still being written.
      this.dispatch_({type: 'progress', progress});
    });

    router.onFlashComplete.addListener(() => {
      if (!isWriting(this.state_.phase)) {
        return;
      }
      this.dispatch_({type: 'complete'});
    });

    router.onFlashError.addListener((error: FlashError) => {
      if (!isWriting(this.state_.phase)) {
        return;  // Already reported a terminal outcome for this flash.
      }
      // kCancelled arrives only once the write has actually stopped, so this is
      // the point at which the drive is safe to unplug.
      if (error === FlashError.kCancelled) {
        this.dispatch_({type: 'cancelled'});
      } else {
        this.dispatch_({type: 'error', error});
      }
    });

    window.addEventListener('beforeunload', this.onBeforeUnload_);

    // Fetch initial device list on connection.
    getPageHandler().listDevices().then(({devices}) => {
      this.dispatch_({type: 'devices', devices});
    });
  }

  override disconnectedCallback(): void {
    super.disconnectedCallback();
    window.removeEventListener('beforeunload', this.onBeforeUnload_);
  }

  // Closing the window while the device is still being written leaves the
  // drive unusable and the write unobserved, so confirm first. This covers
  // 'cancelling' too: the daemon is still writing until it says otherwise.
  private onBeforeUnload_ = (e: BeforeUnloadEvent): void => {
    if (isWriting(this.state_.phase)) {
      e.preventDefault();
      e.returnValue = '';
    }
  };

  private dispatch_(action: WizardAction): void {
    this.state_ = reduce(this.state_, action);
  }

  // ── Derived view state ──────────────────────────────────────────────────

  protected isWriting_(): boolean {
    return isWriting(this.state_.phase);
  }

  /** True once a flash has ended, however it ended. */
  protected isTerminal_(): boolean {
    const phase = this.state_.phase;
    return phase === 'done' || phase === 'cancelled' || phase === 'error';
  }

  /**
   * True whenever a flash is under way or finished -- i.e. anything past the
   * selection phases -- which is when the inline status strip is shown.
   */
  protected isActive_(): boolean {
    return this.isWriting_() || this.isTerminal_();
  }

  // ── Event handlers wired from card elements ─────────────────────────────

  protected async onPickImage_(): Promise<void> {
    const {path, displayName, size, partitionTable} =
        await getPageHandler().pickImage();
    if (!path || !displayName) {
      return;  // Picker dismissed.
    }
    if (size <= 0) {
      // The file vanished or is unreadable between picking and stat'ing.
      this.dispatch_({type: 'error', error: FlashError.kBadImage});
      return;
    }
    this.dispatch_({
      type: 'imagePicked',
      image: {path, name: displayName, size, partitionTable},
    });
  }

  protected onSelectDevice_(e: Event): void {
    const id = (e as CustomEvent<string>).detail;
    this.dispatch_({type: 'selectDevice', id});
  }

  protected onFlash_(): void {
    const {deviceId, image} = this.state_;
    if (!deviceId || !image) return;
    getPageHandler().startFlash(deviceId, image.path);
    this.dispatch_({type: 'flashStart'});
  }

  protected onCancel_(): void {
    // Move to 'cancelling' right away so the UI stops offering Cancel, but keep
    // showing progress: the burn only really stops when the daemon says so.
    this.dispatch_({type: 'cancelRequested'});
    getPageHandler().cancelFlash();
  }

  protected onReset_(): void {
    this.dispatch_({type: 'reset'});
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'usb-imager-app': UsbImagerAppElement;
  }
}

customElements.define(UsbImagerAppElement.is, UsbImagerAppElement);
