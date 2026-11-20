#!/usr/bin/env bash
set -euo pipefail
g++ -std=c++17 -O2 -ffp-contract=off -Icontracts/native/include -Inative/core/include -Inative/core/src native/core/src/*.cpp native/core/qualification/decode_bench.cpp -o /tmp/decode_bench_$$
/tmp/decode_bench_$$ demos/3d-printer/settings.yaml demos/3d-printer/home.yaml demos/3d-printer/live-iss.yaml demos/3d-printer/printing.yaml demos/3d-printer/about.yaml
