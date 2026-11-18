// Copyright 2026 The FydeOS Authors
// Heuristic binary-file detection, run on the raw bytes.
//
// This used to classify the UTF-8 *decoding* of a file and call it binary once
// more than a tenth of it came out as U+FFFD. That reads any text in a legacy
// encoding as binary: a Big5 or Shift-JIS document is almost entirely
// undecodable as UTF-8, so the files the encoding picker exists to rescue were
// exactly the ones the editor refused to open. Judging the bytes instead keeps
// real binaries out while letting every single-byte and legacy multi-byte
// encoding through -- their high bytes are ordinary text bytes, not control
// codes.
//
// Only a prefix is sampled: enough to classify, and O(1) on huge files.

const SAMPLE_BYTES = 8000;
const CONTROL_RATIO = 0.1;  // >10% control bytes in the sample → binary.

// Control bytes that legitimately appear in text.
const TAB = 0x09;
const LF = 0x0A;
const VT = 0x0B;
const FF = 0x0C;
const CR = 0x0D;
const DEL = 0x7F;
const SPACE = 0x20;

/** True for a C0 control byte that text does not normally contain. */
function isControl(b: number): boolean {
  if (b === TAB || b === LF || b === VT || b === FF || b === CR) {
    return false;
  }
  return b < SPACE || b === DEL;
}

/**
 * True when the file opens with a Unicode byte-order mark. A BOM is the file
 * declaring its own encoding, which settles the question -- and it has to be
 * checked before the NUL rule, since UTF-16 spells ASCII with a NUL in every
 * other byte and would otherwise look like binary.
 */
function hasUnicodeBom(bytes: Uint8Array): boolean {
  const b0 = bytes[0];
  const b1 = bytes[1];
  const b2 = bytes[2];
  if (b0 === 0xEF && b1 === 0xBB && b2 === 0xBF) {
    return true;  // UTF-8
  }
  return (b0 === 0xFF && b1 === 0xFE) || (b0 === 0xFE && b1 === 0xFF);
}

/**
 * Returns true when `bytes` look like binary (non-text) content. A NUL in the
 * sampled prefix is a strong signal, as it is for git; a high density of other
 * control bytes covers binaries that happen to lack NULs. Bytes at or above
 * 0x80 are never counted against a file -- that is where legacy encodings and
 * UTF-8 sequences live alike.
 */
export function looksBinary(bytes: Uint8Array): boolean {
  const n = Math.min(bytes.length, SAMPLE_BYTES);
  if (n === 0) {
    return false;
  }
  if (hasUnicodeBom(bytes)) {
    return false;
  }

  let control = 0;
  for (let i = 0; i < n; i++) {
    const b = bytes[i];
    if (b === undefined) {
      break;
    }
    if (b === 0) {
      return true;  // NUL → not text.
    }
    if (isControl(b)) {
      control++;
    }
  }
  return control / n > CONTROL_RATIO;
}
