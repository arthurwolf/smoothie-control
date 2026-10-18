#!/usr/bin/env bash
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Use ni-build whole-job route.}"
source_root=$PWD
work_root="$(dirname "$source_root")/interface-redesign-browser-work"
mkdir "$work_root"
cp -R "$source_root/." "$work_root/"
cd "$work_root"
export PATH="/home/arthur/.bun/bin:$PATH" BUN_INSTALL_CACHE_DIR="$work_root/.bun-cache"
bun install --ignore-scripts --frozen-lockfile > install.log 2>&1
build_status=0
bun --bun ./web/node_modules/vite/bin/vite.js build --config web/scripts/interface-redesign-harness/vite.config.ts > build.log 2>&1 || build_status=$?
browser_status=125
if test "$build_status" -eq 0;then browser_status=0;bun web/scripts/qualify-interface-redesign.ts > browser.log 2>&1 || browser_status=$?;fi
# Keep the bounded dispatcher return below 350 MiB, retaining reports and failure evidence first.
python3 - <<'PYBUDGET'
import pathlib,json
root=pathlib.Path('interface-redesign-artifacts');root.mkdir(exist_ok=True);files=list(root.rglob('*'));total=sum(p.stat().st_size for p in files if p.is_file());removed=[]
for p in sorted(root.glob('corpus-*.jpg'),reverse=True):
 if total<=350*1024*1024:break
 total-=p.stat().st_size;removed.append(p.name);p.unlink()
if removed:
 report=root/'report.json';data=json.loads(report.read_text());data['result']='failed';data['failures'].append({'stage':'artifact','subject':'return-budget','message':f'{len(removed)} corpus images omitted to respect dispatcher return budget'});report.write_text(json.dumps(data));print(json.dumps({'type':'error','message':'Capture budget exceeded','omitted':len(removed)}))
(root/'artifact-budget.json').write_text(json.dumps({'bytes':total,'cap':350*1024*1024,'omitted':removed}))
PYBUDGET
mkdir "$source_root/redesign-browser-output"
cp install.log build.log "$source_root/redesign-browser-output/"
if test -f browser.log;then cp browser.log "$source_root/redesign-browser-output/";fi
if test -d web/dist-redesign;then tar -czf "$source_root/redesign-browser-output/dist.tgz" -C web/dist-redesign .;fi
if test -d interface-redesign-artifacts;then cp -R interface-redesign-artifacts "$source_root/redesign-browser-output/";fi
printf '{"build_exit":%s,"browser_exit":%s}\n' "$build_status" "$browser_status" > "$source_root/redesign-browser-output/result.json"
tail -20 build.log
if test -f browser.log;then tail -20 browser.log;fi
