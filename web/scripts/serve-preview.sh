#!/usr/bin/env bash
# Serve already compiled assets; compilation stays on the authorized remote route.
set -euo pipefail
web_root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
preview_port=${PORT:-18474}
if ! [[ "$preview_port" =~ ^[0-9]+$ ]] || (( preview_port < 1024 || preview_port > 65535 )); then
 printf '%s\n' 'PORT must be a user TCP port between 1024 and 65535.' >&2
 exit 2
fi
if ! test -s "$web_root/dist/index.html"; then
 printf '%s\n' 'Compiled web/dist assets are missing. Obtain the authorized remote web build first.' >&2
 exit 1
fi
printf 'Smoothie Control preview: http://127.0.0.1:%s/\nChoose Printer demo in the header; use the toolbar for display size and style. Ctrl+C stops this server.\n' "$preview_port"
exec python3 -m http.server "$preview_port" --bind 127.0.0.1 --directory "$web_root/dist"
