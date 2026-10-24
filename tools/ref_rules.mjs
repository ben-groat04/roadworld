// "References opened" rule (gates16, main-session decision 5, after the tjunction7 auditor skipped 14 of 21 references "for economy"): a "not opened" line is accepted ONLY with the reason
// "does not exist" (the listed file is not there) or "duplicate of <entry>" (the same picture as another listed entry). Economy, time, context, size, "already seen the others" and every other reason fail.
// Used by tools/check_handin.mjs (STATUS.md) and tools/hooks/audit_lib.mjs parseAudit (AUDIT.md).
// A line counts when it holds the words "not opened" and a file name (name.ext). The reason is the text in the LAST pair of parentheses of the line, or else the text after the file name (past ":", "-", "--", an em dash).
export const NOT_OPENED_OK = /^(?:the\s+file\s+|it\s+|file\s+)?(?:does\s+not\s+exist|doesn'?t\s+exist|is\s+missing\s+from\s+disk|duplicate\s+of\s+\S+)/i;
export function notOpenedLines(text) {
  return String(text || '').replace(/\r\n/g, '\n').split('\n').filter((l) => /not opened/i.test(l) && /[\w-]+\.\w{2,5}\b/.test(l));
}
export function notOpenedReason(line) {
  const l = String(line).trim();
  const paren = [...l.matchAll(/\(([^()]*)\)/g)].pop();
  if (paren) return paren[1].trim();
  const m = l.match(/[\w-]+\.\w{2,5}\b(.*)$/);
  return m ? m[1].replace(/^[\s:,;\-–—]+/, '').trim() : '';
}
// problems for every "not opened" line of a text: [] when all carry an accepted reason
export function notOpenedProblems(text, where = 'the text') {
  const out = [];
  for (const l of notOpenedLines(text)) {
    const r = notOpenedReason(l);
    // an accepted reason may also be the OUTER parenthesis of a nested one: "(Duplicate of entry 3 (same picture))"
    const outer = (l.match(/\((.*)\)/) || [])[1] || '';
    if (!NOT_OPENED_OK.test(r) && !NOT_OPENED_OK.test(outer.trim())) out.push(`${where}: "not opened" line is refused: ${l.trim().slice(0, 140)}  -> reason "${r.slice(0, 60)}" is not accepted; open the file (the only accepted reasons are "does not exist" and "duplicate of <entry>"; economy, time, context or size are not reasons)`);
  }
  return out;
}
