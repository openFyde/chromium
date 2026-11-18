// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview
 * Provides singleton access to the USB Imager Mojo PageHandler interface.
 * Mirrors firmware_update_ui/resources/mojo_interface_provider.ts pattern.
 */

import {PageCallbackRouter, PageHandlerFactory, PageHandlerRemote} from './usb_imager.mojom-webui.js';

let pageHandler: PageHandlerRemote|null = null;
let callbackRouter: PageCallbackRouter|null = null;

export function getPageHandler(): PageHandlerRemote {
  if (!pageHandler) {
    pageHandler = new PageHandlerRemote();
    callbackRouter = new PageCallbackRouter();
    const factory = PageHandlerFactory.getRemote();
    factory.createPageHandler(
        callbackRouter.$.bindNewPipeAndPassRemote(),
        pageHandler.$.bindNewPipeAndPassReceiver());
  }
  return pageHandler;
}

export function getCallbackRouter(): PageCallbackRouter {
  if (!callbackRouter) {
    getPageHandler();  // ensures callbackRouter is initialized
  }
  return callbackRouter!;
}
