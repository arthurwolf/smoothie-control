#!/bin/sh
set -eu
. "$1"
for mask in 3 60000000000000 8000000000000003; do
    smoothie_touch_has_axes "$mask" || { printf 'Expected touch axes: %s\n' "$mask" >&2; exit 1; }
done
for mask in 0 1 2 20000000000000 40000000000000 20000000000002 40000000000001 abcdefgh 10000000000000000 ''; do
    if smoothie_touch_has_axes "$mask"; then printf 'Unexpected touch axes: %s\n' "$mask" >&2; exit 1; fi
done
printf '%s\n' '{"type":"result","suite":"pi-touch-axes","cases":13,"status":"passed"}'
