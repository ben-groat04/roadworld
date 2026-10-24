// "References opened" rule: an unopened reference is written as ONE fixed line, checked by one regex, no prose parsing:
//   NOT OPENED: <path> | does not exist
//   NOT OPENED: <path> | duplicate of <path>
// "References opened: N of M" with N < M needs at least M-N such lines; any line starting "NOT OPENED" in another form is refused.
export const NOT_OPENED_LINE = /^[ \t>*-]*NOT OPENED: (\S.*?) \| (does not exist|duplicate of \S.*)$/;
export function notOpenedProblems(text, opened, total, where = 'the text') {
  const lines = String(text || '').replace(/\r\n/g, '\n').split('\n').map((l) => l.trimEnd());
  const out = lines.filter((l) => /^[ \t>*-]*NOT OPENED/i.test(l) && !NOT_OPENED_LINE.test(l))
    .map((l) => `${where}: refused line "${l.trim().slice(0, 100)}": write exactly "NOT OPENED: <path> | does not exist" or "NOT OPENED: <path> | duplicate of <path>" (no other reason is accepted)`);
  const good = lines.filter((l) => NOT_OPENED_LINE.test(l)).length;
  if (opened < total && good < total - opened) out.push(`${where}: References opened ${opened} of ${total}: needs ${total - opened} "NOT OPENED: <path> | does not exist" or "| duplicate of <path>" lines, found ${good}`);
  return out;
}
