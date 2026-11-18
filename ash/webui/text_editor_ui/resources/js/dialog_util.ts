// Copyright 2026 The FydeOS Authors

export function clampFontSize(n: number, min = 8, max = 48): number {
  if (Number.isNaN(n)) {
    return min;
  }
  return Math.min(max, Math.max(min, Math.round(n)));
}

export function parseLine(s: string): number|null {
  const n = parseInt(s, 10);
  return (!Number.isNaN(n) && n > 0) ? n : null;
}
