// Copyright 2026 The FydeOS Authors
import {ConfirmDialogElement} from 'chrome://text-editor/js/confirm_dialog.js';
import {assertEquals} from 'chrome://webui-test/chai_assert.js';

suite('ConfirmDialog', () => {
  let dlg: ConfirmDialogElement;

  setup(() => {
    document.body.innerHTML = '';
    dlg = document.createElement('confirm-dialog');
    document.body.appendChild(dlg);
  });

  test('ask resolves with the chosen option', async () => {
    const p = dlg.ask('unsaved?');
    (dlg as any).choose_('save');
    assertEquals('save', await p);
  });

  test('a second ask cancels the pending one instead of orphaning it', async () => {
    const first = dlg.ask('tab B?');
    const second = dlg.ask('tab C?');
    // The superseded prompt resolves as a cancel so its caller never hangs.
    assertEquals('cancel', await first);
    (dlg as any).choose_('dont-save');
    assertEquals('dont-save', await second);
  });
});
