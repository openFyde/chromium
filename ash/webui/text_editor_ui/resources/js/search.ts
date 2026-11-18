// Copyright 2026 The FydeOS Authors
// Pure search helpers for the find/replace panel: build a RegExp from a query
// honoring the case/word/regex options, enumerate matches, and pick the
// next/previous match relative to the caret with wrap-around.

export interface SearchOpts {
  caseSensitive: boolean;
  wholeWord: boolean;
  regex: boolean;
}
export interface Match { start: number; end: number; }

function escapeRegExp(s: string): string {
  return s.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
}

// Returns null for an empty query or an invalid regex.
export function buildRegExp(query: string, opts: SearchOpts): RegExp|null {
  if (!query) {
    return null;
  }
  let pattern = opts.regex ? query : escapeRegExp(query);
  if (opts.wholeWord) {
    pattern = `\\b(?:${pattern})\\b`;
  }
  const flags = opts.caseSensitive ? 'g' : 'gi';
  try {
    return new RegExp(pattern, flags);
  } catch {
    return null;
  }
}

export function findMatches(text: string, re: RegExp): Match[] {
  const out: Match[] = [];
  re.lastIndex = 0;
  let m: RegExpExecArray|null;
  while ((m = re.exec(text)) !== null) {
    out.push({start: m.index, end: m.index + m[0].length});
    if (m[0].length === 0) {
      re.lastIndex++;  // avoid an infinite loop on zero-width matches
    }
  }
  return out;
}

// Index of the next match at/after `caret` (forward) or before it (backward),
// wrapping around; -1 if there are no matches.
export function pickMatch(matches: Match[], caret: number,
                          forward: boolean): number {
  if (matches.length === 0) {
    return -1;
  }
  if (forward) {
    const i = matches.findIndex(m => m.start >= caret);
    return i === -1 ? 0 : i;
  }
  for (let i = matches.length - 1; i >= 0; i--) {
    if (matches[i]!.end <= caret) {
      return i;
    }
  }
  return matches.length - 1;
}
