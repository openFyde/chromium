// Copyright 2026 The FydeOS Authors
import {FileController, MAX_OPEN_BYTES, BinaryFileError, FileTooLargeError} from 'chrome://text-editor/js/file_controller.js';
import {assertEquals, assertFalse, assertTrue} from 'chrome://webui-test/chai_assert.js';

function fakeWritable() {
  const chunks: string[] = [];
  return {
    written: chunks,
    write: (data: string) => { chunks.push(data); return Promise.resolve(); },
    close: () => Promise.resolve(),
  };
}

function fakeHandle(name: string, initial: string, size?: number) {
  const writable = fakeWritable();
  return {
    name,
    getFile: () => Promise.resolve({
      size: size ?? initial.length,
      text: () => Promise.resolve(initial),
    } as unknown as File),
    createWritable: () => Promise.resolve(writable as unknown as
        FileSystemWritableFileStream),
    _writable: writable,
  };
}

async function expectReject(p: Promise<unknown>): Promise<unknown> {
  try {
    await p;
  } catch (e) {
    return e;
  }
  throw new Error('expected promise to reject');
}

suite('FileController', () => {
  test('openFromHandle loads text and clears dirty', async () => {
    const fc = new FileController();
    const handle = fakeHandle('a.txt', 'hello');
    const text = await fc.openFromHandle(
        handle as unknown as FileSystemFileHandle);
    assertEquals('hello', text);
    assertEquals('a.txt', fc.fileName);
    assertFalse(fc.isDirty);
    assertTrue(fc.hasHandle);
  });

  test('markDirty sets dirty flag', () => {
    const fc = new FileController();
    fc.markDirty();
    assertTrue(fc.isDirty);
  });

  test('save writes through existing handle and clears dirty', async () => {
    const fc = new FileController();
    const handle = fakeHandle('a.txt', '');
    await fc.openFromHandle(handle as unknown as FileSystemFileHandle);
    fc.markDirty();
    const result = await fc.save('new content');
    assertEquals('saved', result);
    assertEquals('new content', handle._writable.written.join(''));
    assertFalse(fc.isDirty);
  });

  test('save with no handle reports needs-save-as', async () => {
    const fc = new FileController();
    const result = await fc.save('x');
    assertEquals('needs-save-as', result);
  });

  test('readText rejects files over the size limit before decoding', async () => {
    let decoded = false;
    const handle = {
      name: 'big.txt',
      getFile: () => Promise.resolve({
        size: MAX_OPEN_BYTES + 1,
        text: () => { decoded = true; return Promise.resolve('x'); },
      } as unknown as File),
    };
    const err = await expectReject(
        FileController.readText(handle as unknown as FileSystemFileHandle));
    assertTrue(err instanceof FileTooLargeError);
    assertEquals(MAX_OPEN_BYTES + 1, (err as FileTooLargeError).size);
    assertFalse(decoded);  // never read the oversized file into memory
  });

  test('readText rejects binary content', async () => {
    const handle = fakeHandle('b.bin', 'text\x00more');
    const err = await expectReject(
        FileController.readText(handle as unknown as FileSystemFileHandle));
    assertTrue(err instanceof BinaryFileError);
  });

  test('readText returns text for a normal file', async () => {
    const handle = fakeHandle('c.txt', 'plain text');
    const text = await FileController.readText(
        handle as unknown as FileSystemFileHandle);
    assertEquals('plain text', text);
  });

  test('saveAs reports cancelled when the picker is dismissed', async () => {
    (window as any).showSaveFilePicker = () => Promise.reject(
        new DOMException('The user aborted a request.', 'AbortError'));
    const fc = new FileController();
    fc.markDirty();
    const result = await fc.saveAs('hello');
    assertEquals('cancelled', result);
    assertTrue(fc.isDirty);  // cancel must not clear dirty state
    assertFalse(fc.hasHandle);
  });

  test('saveAs reports non-abort picker failures as error', async () => {
    (window as any).showSaveFilePicker = () =>
        Promise.reject(new DOMException('nope', 'SecurityError'));
    const fc = new FileController();
    const result = await fc.saveAs('hello');
    assertEquals('error', result);
  });

  test('save picker accepts all registered handler extensions', async () => {
    let captured: any = null;
    (window as any).showSaveFilePicker = (opts: unknown) => {
      captured = opts;
      return Promise.resolve(fakeHandle('settings.json'));
    };
    const fc = new FileController();
    await fc.saveAs('{}');
    const accept: string[] = captured.types[0].accept['text/plain'];
    // Mirror of kTextFileHandlers in text_editor_app_info.cc.
    const registered = [
      '.txt', '.text', '.log', '.md', '.markdown', '.ini', '.conf', '.cfg',
      '.csv', '.tsv', '.json', '.xml', '.yaml', '.yml', '.sh', '.bashrc',
    ];
    for (const ext of registered) {
      assertTrue(accept.includes(ext), `picker should accept ${ext}`);
    }
  });
});
