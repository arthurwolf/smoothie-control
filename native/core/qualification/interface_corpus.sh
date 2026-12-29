#!/usr/bin/env bash
# Whole-job native decoder/runtime corpus verification, without hardware adapters.
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Run through ni-build arm}"
source_root=$PWD
work_root="$(dirname "$source_root")/interface-corpus-work"
mkdir "$work_root"
cp -R "$source_root/." "$work_root/"
cd "$work_root"
mkdir "$source_root/interface-corpus-output"
python3 - <<'PYTHON'
import json
from pathlib import Path
roots = json.loads(Path('examples/shared-screens/source/library.json').read_text())['common']
Path('native/core/qualification/common_roots.inc').write_text(','.join(map(json.dumps, roots)))
PYTHON
g++ -std=c++17 -O1 -Wall -Wextra -Wpedantic -ffp-contract=off -Icontracts/native/include -Inative/core/include -Inative/core/src native/core/src/*.cpp native/core/qualification/interface_corpus.cpp -o interface-corpus
set +e
arguments=("$work_root" "${SC_CORPUS_MODE:---full}")
if [[ -n "${SC_CORPUS_CHANGED_FILE:-}" ]]; then arguments+=("$SC_CORPUS_CHANGED_FILE"); fi
./interface-corpus "${arguments[@]}" > "$source_root/interface-corpus-output/corpus.jsonl"
status=$?
if [[ -n "${SC_CORPUS_JOB_FILE:-}" ]]; then
  ./interface-corpus "$work_root" --job-only "$SC_CORPUS_JOB_FILE" > "$source_root/interface-corpus-output/workflow.jsonl"
  workflow_status=$?
  if [[ "$workflow_status" -ne 0 ]]; then status=$workflow_status; fi
fi
set -e
cat "$source_root/interface-corpus-output/corpus.jsonl"
if [[ -n "${SC_CORPUS_JOB_FILE:-}" ]]; then cat "$source_root/interface-corpus-output/workflow.jsonl"; fi
cp interface-corpus "$source_root/interface-corpus-output/"
exit "$status"
