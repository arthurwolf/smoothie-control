#!/bin/bash
# Fuzzes the three SCPK decoder entry points (plan Task 3.2) in parallel for SECONDS each (default 600) with libFuzzer,
# AddressSanitizer (leak detection on) and UndefinedBehaviorSanitizer. Run from the repository root on ni-vm through
# ni-build (clang++-21 with libclang-rt-21-dev), for example:
#   ni-build arm --root "$PWD" --include contracts --include native --include demos --include examples --include themes \
#     --out OUT -- bash native/core/qualification/screen_pack_fuzz.sh 600
# Results land in fuzz-output/: summary.json (exec/s, runs, peak RSS, artifacts per entry point), one log per entry point,
# any crash-/leak-/oom-/timeout- reproducer, and corpus.tar.gz. Always exits 0 so ni-build returns those files;
# summary.json carries the verdict.
set -u
seconds=${1:-600}
cxx=${SC_FUZZ_CXX:-clang++-21}
out=fuzz-output
mkdir -p "$out"
work=$(mktemp -d /tmp/scpk-fuzz.XXXXXX)
log="$out/build.log"
flags=(-std=c++17 -g -O1 -ffp-contract=off -fno-omit-frame-pointer -Icontracts/native/include -Inative/core/include -Inative/core/src)
sanitizers=(-fsanitize=address,undefined -fno-sanitize-recover=undefined)
entries=(header screen theme)
summary() { # status message
 python3 - "$out" "$1" "$2" "$seconds" "${entries[@]}" <<'PY'
import json, os, re, sys
out, status, message, seconds, entries = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4]), sys.argv[5:]
result = {"status": status, "message": message, "seconds_per_entry": seconds, "entries": {}}
for entry in entries:
    path = os.path.join(out, entry + ".log")
    text = open(path, errors="replace").read() if os.path.exists(path) else ""
    stat = lambda name: (lambda m: int(m.group(1)) if m else None)(re.search(r"stat::%s:\s*(\d+)" % name, text))
    artifacts = sorted(f for f in os.listdir(out) if f.startswith(entry + "-") and re.match(r"^%s-(crash|leak|oom|timeout|slow-unit)-" % entry, f))
    exit_path = os.path.join(out, entry + ".exit")
    result["entries"][entry] = {
        "exit_code": int(open(exit_path).read().strip()) if os.path.exists(exit_path) else None,
        "average_exec_per_sec": stat("average_exec_per_sec"), "executed_units": stat("number_of_executed_units"),
        "peak_rss_mb": stat("peak_rss_mb"), "new_units_added": stat("new_units_added"), "artifacts": artifacts,
        "leak_reported": "LeakSanitizer" in text, "deadly_signal": "deadly signal" in text}
open(os.path.join(out, "summary.json"), "w").write(json.dumps(result, indent=1) + "\n")
print(json.dumps(result))
PY
}
finish() { rm -rf "$work"; exit 0; }

echo "compiler: $(command -v "$cxx") $("$cxx" --version | head -1)" > "$log"
# Core objects once, instrumented for coverage; each entry point links its own harness.
for f in native/core/src/*.cpp; do
 o="$work/$(basename "$f" .cpp)"
 ( "$cxx" "${flags[@]}" "${sanitizers[@]}" -fsanitize=fuzzer-no-link -c "$f" -o "$o.o" >"$o.log" 2>&1 && touch "$o.ok" ) &
 while [ "$(jobs -rp | wc -l)" -ge "$(nproc)" ]; do sleep 0.2; done
done
wait
cat "$work"/*.log >> "$log" 2>/dev/null
sources=$(ls native/core/src/*.cpp | wc -l); built=$(ls "$work"/*.ok 2>/dev/null | wc -l)
if [ "$sources" != "$built" ]; then summary build_failed "compiled $built of $sources core sources"; finish; fi
for k in 0 1 2; do
 entry=${entries[$k]}
 if ! "$cxx" "${flags[@]}" "${sanitizers[@]}" -fsanitize=fuzzer -DSC_PACK_FUZZ_ENTRY=$k native/core/qualification/screen_pack_fuzz.cpp "$work"/*.o -o "$work/fuzz-$entry" >>"$log" 2>&1; then
  summary build_failed "linking the $entry fuzzer failed"; finish
 fi
done
mkdir -p "$work/seeds"
if ! SC_PACK_FUZZ_SEED_ROOT="$PWD" SC_PACK_FUZZ_SEED_OUT="$work/seeds" "$work/fuzz-screen" >>"$log" 2>&1; then summary seed_failed "seed writer failed"; finish; fi
pids=()
for entry in "${entries[@]}"; do
 mkdir -p "$work/corpus-$entry" && cp "$work"/seeds/* "$work/corpus-$entry/"
 ( "$work/fuzz-$entry" "$work/corpus-$entry" -max_total_time="$seconds" -max_len=131072 -rss_limit_mb=2048 -malloc_limit_mb=2048 -timeout=10 \
     -print_final_stats=1 -artifact_prefix="$out/$entry-" >"$out/$entry.log" 2>&1; echo $? > "$out/$entry.exit" ) &
 pids+=($!)
done
for p in "${pids[@]}"; do wait "$p"; done
tar czf "$out/corpus.tar.gz" -C "$work" seeds corpus-header corpus-screen corpus-theme
failed=0
for entry in "${entries[@]}"; do [ "$(cat "$out/$entry.exit" 2>/dev/null)" = 0 ] || failed=1; done
if [ $failed = 0 ]; then summary passed "no crash, leak, timeout or out-of-memory in any entry point"; else summary failed "an entry point stopped with a finding"; fi
finish
