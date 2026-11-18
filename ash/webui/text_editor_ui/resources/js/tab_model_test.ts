// Copyright 2026 The FydeOS Authors
import {TabModel} from 'chrome://text-editor/js/tab_model.js';
import {assertEquals, assertFalse, assertTrue} from 'chrome://webui-test/chai_assert.js';

function fakeFile(): any {
  return {dirty: false, fileName: 'Untitled',
          get isDirty() { return this.dirty; }};
}

suite('TabModel', () => {
  test('starts empty; add creates and activates a tab', () => {
    const m = new TabModel(fakeFile);
    assertEquals(0, m.tabs.length);
    const t = m.add();
    assertEquals(1, m.tabs.length);
    assertEquals(t.id, m.activeId);
    assertEquals(t.id, m.active.id);
  });

  test('activate switches the active tab', () => {
    const m = new TabModel(fakeFile);
    const a = m.add();
    const b = m.add();
    assertEquals(b.id, m.activeId);
    m.activate(a.id);
    assertEquals(a.id, m.activeId);
  });

  test('close removes a tab and keeps a sensible active tab', () => {
    const m = new TabModel(fakeFile);
    const a = m.add();
    const b = m.add();
    m.activate(a.id);
    m.close(a.id);
    assertEquals(1, m.tabs.length);
    assertEquals(b.id, m.activeId);
  });

  test('closing the last tab leaves one fresh Untitled tab', () => {
    const m = new TabModel(fakeFile);
    const a = m.add();
    m.close(a.id);
    assertEquals(1, m.tabs.length);
    assertFalse(m.active.id === a.id);
  });

  test('next/prev cycle with wrap-around', () => {
    const m = new TabModel(fakeFile);
    const a = m.add();
    const b = m.add();
    m.activate(a.id);
    m.next();
    assertEquals(b.id, m.activeId);
    m.next();
    assertEquals(a.id, m.activeId);
    m.prev();
    assertEquals(b.id, m.activeId);
  });

  test('move reorders tabs and preserves the active id', () => {
    const m = new TabModel(fakeFile);
    const a = m.add();
    const b = m.add();
    const c = m.add();
    m.activate(a.id);
    m.move(0, 2);  // move the first tab to the end
    assertEquals([b.id, c.id, a.id].join(), m.tabs.map(t => t.id).join());
    assertEquals(a.id, m.activeId);
  });

  test('move ignores out-of-range or no-op indices', () => {
    const m = new TabModel(fakeFile);
    const a = m.add();
    const b = m.add();
    m.move(0, 5);
    m.move(1, 1);
    assertEquals([a.id, b.id].join(), m.tabs.map(t => t.id).join());
  });

  test('anyDirty reflects any tab file dirty state', () => {
    const m = new TabModel(fakeFile);
    const a = m.add();
    assertFalse(m.anyDirty());
    (a.file as any).dirty = true;
    assertTrue(m.anyDirty());
  });
});
