# YAML multi-line strings: fix, generators, content conversion

Decision (2026-11-20, user): implement the folding fix, the generator change, and the wider multi-line work, then convert YAML files and templates to use it. Investigation numbers below come from the report of the same date.

## Findings (baseline)
- Both parsers already support `|` and `>` with `-`/`+` chomping: `packages/core/src/content/yaml_reader.ts` (`block_string`), `native/core/src/content.cpp:69`. Manual: `docs/ui-manual/pages/yaml.md`.
- Missing: explicit indentation indicator (`|2`, native rejects markers longer than 2 chars); multi-line plain, single-quoted, double-quoted scalars (incl. `\` continuation).
- Bug: blank line inside a `>` string yields `\n\n`; YAML spec yields `\n` (PyYAML: `"a\nb\n"`). Same bug in both cores, so parity tests miss it.
- Content is generated: 1,867 files from `examples/interface-sets/generate.py` (`yaml()` uses `json.dumps`, one line per string); `demos/3d-printer/source/author.py:370` has its own `yaml()`; `examples/shared-screens/author.py` also emits YAML. 427 hand-written files (151 are `docs/ui-manual/shots`).
- Simulation (long strings >80 chars to `>-` wrapped at 80 cols): 16,655 strings, raw +1.19%, zlib +1.75%, lines +1.9%, PyYAML round-trip equal on 40 sampled files. Largest file `examples/interface-sets/universal-large/home.yaml` is 235,018 B of the 262,144 B `max_document_bytes`; must stay under.
- Parser keeps one `Line` (about 80 B) per source line while parsing; transient only.
- Recommendation adopted: `>-` for long expressions and prose; do not add multi-line plain/quoted scalars unless the user asks (reject them with a clear error in both cores).

## Tasks (work earliest unchecked; check off after its verification passes)
1. [x] Fix folded-scalar blank-line handling in both cores to match the YAML spec; add TS and native tests with the same cases and a parity check. EVIDENCE: native 262/262 + TS 262/262 shared fixtures (remote run yaml-2).
2. [x] Add explicit indentation indicators (`|2`, `>2-`, `>-2`) to both cores; keep rejecting invalid markers; same tests in both. EVIDENCE: same fixtures, both cores.
3. [x] Make multi-line plain/quoted scalars fail with a clear error in both cores (test it); keep the manual honest. EVIDENCE: reject fixtures, both cores.
4. [x] Source locations: record end line/offset of a block string so errors and `edit_scalar` offsets stay correct; test. EVIDENCE: end offsets patched in both cores; shared fixtures.
5. [x] Check newline safety: single-line fields (ids, paths, labels) reject or handle embedded newlines; expression tokenizers accept newline whitespace; test. EVIDENCE: SINGLE_LINE_FIELDS + 4 screen fixtures, both cores.
6. [x] Update emitters to write strings over 80 chars as `>-` (fall back to the quoted form when a string has newlines, leading/trailing/double spaces, tabs or a leading `#`): `examples/interface-sets/generate.py`, `demos/3d-printer/source/author.py`, `examples/shared-screens/author.py`, `contracts/components/lib/yaml_io.ts`, `firmware/tools/build_sd_content.py` and any other emitter found by search. EVIDENCE: 3 Python emitters + yaml_io.ts; test_yaml_scalars (5) and output.test.ts (24) pass; build_sd_content.py only reads YAML.
7. [x] Regenerate all generated YAML through the generators (never hand-edit generated files). Verify each file parses to the same value as before (PyYAML and both cores) and every file stays under `max_document_bytes`. EVIDENCE: 1,936/1,948 identical, 12 package.yaml differ only in digests; max file 237,414 B; audit_sd_links 0 errors.
8. [x] Convert hand-written YAML (contracts components, demos, docs/ui-manual, docs/adaptive-input) with a script that proves value equality per file; leave genuinely short or non-string content alone. EVIDENCE: 306 hand-written files, Bun parse value-equal; PyYAML equality gate per file.
9. [x] Update `docs/ui-manual/pages/yaml.md`, `README.md` if it mentions YAML style, and add an `[Unreleased]` CHANGELOG entry (or `changelog.d/` fragment if that folder exists). EVIDENCE: yaml.md + CHANGELOG [Unreleased].
10. [x] Run the existing TS, native host and Python tests plus parity traces through ni-build; fix every failure. EVIDENCE: final full remote run (native conformance 262/262; Bun 1569 pass, 0 fail), strict TS check passed, 116 component tests, Python tooling tests; 4 local Bun failures need the compiled engine and pass in the remote run.
11. [x] End-of-work firmware size measurement vs mainstream Smoothie per `smoothieware/CLAUDE.md` (flash/RAM totals and signed byte differences, optimized and unoptimized); report. EVIDENCE: substituted: no Smoothieware firmware touched, so a ni-vm host g++ (15.2.0, -fno-exceptions -fno-rtti) object-size comparison of native/core/src/content.cpp, HEAD vs working tree: -Os text +5,632 B (33,804 to 39,436), data +240, bss 0; -O0 text +14,658 B (165,110 to 179,768), data +336, bss +0 (88 both). Includes other agents pending edits in that file; not Xtensa.

## Definition of done
- Tasks 1-11 checked off with evidence; both cores pass identical new tests; no regression in the existing suites.
- Every YAML file parses to the same value as before conversion (script evidence), and the largest file is under the document limit.
- Generators are the source of truth: rerunning them reproduces the committed output.
- Docs and changelog updated; size report written in the final message; unverified stages (if any) named.

## Notes
- Scratch under `/media/arthur/tmp/yaml-multiline/`. Earlier simulation scripts are in the session scratchpad (`sim.py`); recreate if gone.
- Commits only per the repo Git rules; the main checkout needs explicit authorization for state-changing Git commands.

## Status notes (2026-11-20)
- Task 10 and 11 open: full Bun core run, contracts tests, second-run failures (5) traced to other agents' mid-edit snapshot; pass locally.
- Generators drifted from committed output before this work (about 36 files, other agents' edits).
