// Copyright 2026 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview
 * Two-tone line icons for the Imager step headers (2026 redesign).
 *
 * Each icon is a pair of stroked paths: BODY takes `currentColor` so it follows
 * the text and dark mode, ACCENT is drawn in the brand colour. Stored as raw
 * geometry (viewBox + `d` + stroke width) so this module stays free of Lit
 * imports; step-row wraps them in an <svg>.
 */

/** Disc — the image step. Outer ring in text colour, inner ring brand. */
export const DISC = {
  viewBox: '0 0 23.6667 23.6667',
  strokeWidth: 2,
  linecap: 'square',
  body:
      'M22.6667 11.8333C22.6667 17.8166 17.8166 22.6667 11.8333 22.6667C5.850' +
      '08 22.6667 1 17.8166 1 11.8333C1 5.85008 5.85008 1 11.8333 1C17.8166 1' +
      ' 22.6667 5.85008 22.6667 11.8333Z',
  accent:
      'M11.8333 4.25C13.8446 4.25 15.7734 5.04896 17.1956 6.47111C18.6177 7.8' +
      '9326 19.4167 9.82211 19.4167 11.8333M15.0833 11.8333C15.0833 12.6953 1' +
      '4.7409 13.5219 14.1314 14.1314C13.5219 14.7409 12.6953 15.0833 11.8333' +
      ' 15.0833C10.9714 15.0833 10.1447 14.7409 9.53524 14.1314C8.92574 13.52' +
      '19 8.58333 12.6953 8.58333 11.8333C8.58333 10.9714 8.92574 10.1447 9.5' +
      '3524 9.53524C10.1447 8.92574 10.9714 8.58333 11.8333 8.58333C12.6953 8' +
      '.58333 13.5219 8.92574 14.1314 9.53524C14.7409 10.1447 15.0833 10.9714' +
      ' 15.0833 11.8333Z',
} as const;

/** USB — the device step. Trident in text colour, the hub in brand. */
export const USB = {
  viewBox: '0 0 17.5 23.5',
  strokeWidth: 1.5,
  linecap: 'round',
  body:
      'M8.75 22.75V0.75M5.41667 3.89286L8.75 0.75L12.0833 3.89286M8.75 14.578' +
      '6L14.75 11.4357V9.55M8.75 17.7214L3.41667 15.2071V13.95M3.41667 13.95L' +
      '6.08333 12.3786V9.23571L3.41667 7.66429L0.75 9.23571V12.3786L3.41667 1' +
      '3.95ZM16.75 5.77857H12.75V9.55H16.75V5.77857Z',
  accent:
      'M3.41667 13.95L6.08333 12.3786V9.23571L3.41667 7.66429L0.75 9.23571V12' +
      '.3786L3.41667 13.95Z',
} as const;
