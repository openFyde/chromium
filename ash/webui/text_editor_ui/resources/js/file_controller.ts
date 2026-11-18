// Copyright 2026 The FydeOS Authors
import {looksBinary} from './binary.js';
import {t} from './i18n.js';

export type SaveResult = 'saved' | 'needs-save-as' | 'cancelled' | 'error';

export type Eol = 'LF' | 'CRLF';

/** Decoded file contents plus the metadata a fresh open establishes. */
export interface OpenedFile {
  bytes: Uint8Array;
  text: string;
  eol: Eol;
}

// The editor stores the whole document in a single <textarea>, whose native
// layout cost is linear (~0.5s/MB). Past this size an open would block the main
// thread long enough to trip "Page Not Responding", so we refuse instead.
export const MAX_OPEN_BYTES = 10 * 1024 * 1024;  // 10 MB

// Thrown by readFile when a chosen file looks like binary content; callers
// catch it to warn the user instead of opening garbage.
export class BinaryFileError extends Error {
  constructor() {
    super('binary file');
    this.name = 'BinaryFileError';
  }
}

// Thrown when a chosen file exceeds MAX_OPEN_BYTES. Carries the byte size so
// the caller can show it in the warning.
export class FileTooLargeError extends Error {
  constructor(readonly size: number) {
    super('file too large');
    this.name = 'FileTooLargeError';
  }
}

// Must cover every extension registered in kTextFileHandlers
// (text_editor_app_info.cc); otherwise Save As appends ".txt" to names the
// app itself opened (e.g. "settings.json" → "settings.json.txt") and the
// open picker filters those files out.
const SAVE_PICKER_OPTS = {
  types: [{
    description: t('fileTypeText'),
    accept: {
      'text/plain': [
        '.txt', '.text', '.log', '.md', '.markdown', '.ini', '.conf', '.cfg',
        '.csv', '.tsv', '.json', '.xml', '.yaml', '.yml', '.sh', '.bashrc',
      ] as `.${string}`[],
    },
  }],
};

export class FileController {
  private handle_: FileSystemFileHandle|null = null;
  private fileName_ = t('untitled');
  private dirty_ = false;
  // Raw file bytes, kept so the document can be re-decoded under a different
  // encoding without re-reading from disk. Null for a never-opened buffer.
  private bytes_: Uint8Array|null = null;
  // TextDecoder label the bytes are currently shown under.
  private encoding_ = 'utf-8';
  // Line ending to write on save; detected on open, or chosen from the status
  // bar. The editor's textarea always normalises to LF internally.
  private eol_: Eol = 'LF';

  get fileName(): string { return this.fileName_; }
  get isDirty(): boolean { return this.dirty_; }
  get hasHandle(): boolean { return this.handle_ !== null; }
  get encoding(): string { return this.encoding_; }
  get eol(): Eol { return this.eol_; }
  /** True once a file's bytes are held, i.e. re-decoding is possible. */
  get canReencode(): boolean { return this.bytes_ !== null; }

  markDirty(): void { this.dirty_ = true; }

  // Renames the tab's display name (and the suggested name for the next Save
  // As). Does not rename a file already on disk — the web has no rename API.
  rename(name: string): void { this.fileName_ = name; }

  reset(): void {
    this.handle_ = null;
    this.fileName_ = t('untitled');
    this.dirty_ = false;
    this.bytes_ = null;
    this.encoding_ = 'utf-8';
    this.eol_ = 'LF';
  }

  // Reads a handle's bytes and decodes them as UTF-8, rejecting over-size and
  // binary content. The size check runs before reading so a huge file is never
  // pulled into memory. Returns the raw bytes too so the document can later be
  // re-decoded under another encoding. Throws FileTooLargeError /
  // BinaryFileError so the caller can warn without having committed anything to
  // a tab yet.
  static async readFile(handle: FileSystemFileHandle): Promise<OpenedFile> {
    const file = await handle.getFile();
    if (file.size > MAX_OPEN_BYTES) {
      throw new FileTooLargeError(file.size);
    }
    const bytes = new Uint8Array(await file.arrayBuffer());
    if (looksBinary(bytes)) {
      throw new BinaryFileError();
    }
    // Decoded as UTF-8 to start with; a file in another encoding comes out as
    // mojibake and the status bar's encoding picker re-decodes it in place.
    const text = new TextDecoder('utf-8').decode(bytes);
    return {bytes, text, eol: text.includes('\r\n') ? 'CRLF' : 'LF'};
  }

  // Opens the system file picker and returns the chosen handle (null if the
  // picker yielded nothing). Separated from reading so a rejected file leaves
  // no half-created tab behind.
  static async pickHandle(): Promise<FileSystemFileHandle|null> {
    const [handle] = await (window as any).showOpenFilePicker(
        {types: SAVE_PICKER_OPTS.types, multiple: false});
    return handle ?? null;
  }

  // Adopts an already-read file as this tab's backing document, taking over its
  // bytes and detected line ending. Opens always start as UTF-8.
  adopt(handle: FileSystemFileHandle, opened: OpenedFile): void {
    this.handle_ = handle;
    this.fileName_ = handle.name;
    this.dirty_ = false;
    this.bytes_ = opened.bytes;
    this.encoding_ = 'utf-8';
    this.eol_ = opened.eol;
  }

  // Re-decodes the held bytes under |encoding| and returns the text. This is a
  // view change, not an edit -- it does not dirty the document (the file on
  // disk is untouched). Falls back to UTF-8 for an unusable label. Returns null
  // if there are no bytes to decode (an unsaved buffer).
  redecode(encoding: string): string|null {
    if (!this.bytes_) {
      return null;
    }
    try {
      const text = new TextDecoder(encoding).decode(this.bytes_);
      this.encoding_ = encoding;
      return text;
    } catch {
      this.encoding_ = 'utf-8';
      return new TextDecoder('utf-8').decode(this.bytes_);
    }
  }

  // Chooses the line ending written on save. This is a pending edit, so it
  // dirties the document.
  setEol(eol: Eol): void {
    if (this.eol_ !== eol) {
      this.eol_ = eol;
      this.dirty_ = true;
    }
  }

  async save(text: string): Promise<SaveResult> {
    if (!this.handle_) {
      return 'needs-save-as';
    }
    return this.writeTo_(this.handle_, text);
  }

  async saveAs(text: string): Promise<SaveResult> {
    // Pre-fill the picker with the tab's name (default "Untitled.txt") so it
    // doesn't fall back to the current directory name.
    const suggestedName = this.fileName_.includes('.') ? this.fileName_
                                                       : `${this.fileName_}.txt`;
    let handle: FileSystemFileHandle;
    try {
      handle = await (window as any).showSaveFilePicker(
          {suggestedName, ...SAVE_PICKER_OPTS});
    } catch (e) {
      // Dismissing the picker rejects with AbortError; that's a normal
      // cancel, not a failure.
      if (e instanceof DOMException && e.name === 'AbortError') {
        return 'cancelled';
      }
      console.error('save picker failed', e);
      return 'error';
    }
    if (!handle) {
      return 'error';
    }
    const result = await this.writeTo_(handle, text);
    if (result === 'saved') {
      this.handle_ = handle;
      this.fileName_ = handle.name;
    }
    return result;
  }

  private async writeTo_(
      handle: FileSystemFileHandle, text: string): Promise<SaveResult> {
    try {
      // The editor holds LF internally; apply the chosen ending on the way out.
      // (Only UTF-8 can be written -- the web has no non-UTF-8 encoder -- so a
      // re-decoded file is saved as UTF-8.)
      const out = this.eol_ === 'CRLF' ? text.replace(/\r?\n/g, '\r\n') :
                                         text.replace(/\r\n/g, '\n');
      const writable = await handle.createWritable();
      await writable.write(out);
      await writable.close();
      this.dirty_ = false;
      return 'saved';
    } catch (e) {
      console.error('write failed', e);
      return 'error';
    }
  }
}
