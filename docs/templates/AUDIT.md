Auditor agent: <your agent id, from the top of your context>
Verdict: accept | send back
References opened: N of M listed   <!-- If N < M add per unopened file a line "NOT OPENED: <path> | does not exist" or "NOT OPENED: <path> | duplicate of <path>" (no other reason). -->

<!-- The three lines above must be the first lines of the file. The finish gate (tools/hooks/handin_gate.mjs) and
     `node tools/check_handin.mjs <folder> --accept` refuse the file without them, or when the id is the builder's. -->

## Files opened

<!-- Every reference file, image, section sheet and report file you opened, by name. -->

## Own fault list (written BEFORE opening the builder's FAULTS.md and STATUS.md)

<!-- From the references and the artefacts alone. -->

## Faults, ranked worst first

<!-- One per item: what, where (file or image), why it matters. At least 40 characters; if none were found, say what you checked. -->

## Builder's measuring tools checked against the data

<!-- Tests, section sheets, diagnostic views, playtest scripts: which you checked, how, and whether they show the truth. -->
