#!/bin/bash
# Ilium progress probe for run.sh (absolute paths only).
D=/media/arthur/build/smoothie-control-docshots
j(){ printf '{"job_id":"docshots","status":"%s","percent":%s,"message":"%s","details":"What: render documentation screenshots of library components with the real web renderer on ni-vm\\nWhy: each manual component page shows pictures beside their YAML\\nNow: %s\\nNext: install the pictures and rebuild the manual\\nWatch: job.exit"%s}\n' "$1" "$2" "$3" "$4" "$5"; }
if [ -f $D/job.exit ]; then c=$(cat $D/job.exit); if [ "$c" = 0 ]; then j done 100 "Documentation screenshots rendered" finished ""; else j error 100 "Screenshot job failed (exit $c)" failed ",\"error\":\"exit $c, see $D/job.log\""; fi; exit 0; fi
pid=$(cat $D/job.pid 2>/dev/null); boot=$(cat $D/job.boot 2>/dev/null)
if [ -z "$pid" ] || [ "$boot" != "$(cat /proc/sys/kernel/random/boot_id)" ] || ! kill -0 "$pid" 2>/dev/null; then j error 0 "Screenshot job process gone without a result (reboot or kill)" gone ',"error":"task process gone without a result (reboot or kill)"'; exit 0; fi
el=$(( $(date +%s) - $(cat $D/job.start) )); p=$(( el/6 )); [ $p -gt 90 ] && p=90
j running $p "Rendering component documentation screenshots on ni-vm - ${el}s elapsed" "${el}s elapsed (percent is a time estimate)"
