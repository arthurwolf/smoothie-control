#!/usr/bin/env bash
set -u
cd "$(dirname -- "$0")" || exit 1
printf '%s %s %s\n' "$$" "$(awk '{print $22}' "/proc/$$/stat")" "$(cat /proc/sys/kernel/random/boot_id)" > gateway.identity
background-run bun review-kilo.ts "$@"
status=$?
printf '%s\n' "$status" > gateway.exit.tmp
mv gateway.exit.tmp gateway.exit
exit "$status"
