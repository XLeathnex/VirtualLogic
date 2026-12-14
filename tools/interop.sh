#!/bin/sh
# Optional cross-repository check, no network or private CI token required.
set -eu
cd "$(dirname "$0")/.."
vio="${1:?Pfad zum VioLogic-Checkout angeben}"
cmp protocol.sha256 "$vio/protocol.sha256"
cmake -S . -B build-interop -DBAND_APP=OFF -DCMAKE_BUILD_TYPE=Release
cmake -S "$vio" -B "$vio/build-interop" -DVIOLINMIDI_BUILD_APP=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-interop --target band_tests --parallel 2
cmake --build "$vio/build-interop" --target publisher_tests --parallel 2
"$vio/build-interop/publisher_tests" --dump >build-interop/publisher.bin
python3 docs/protocol/simulator.py >build-interop/independent.bin
build-interop/band_tests build-interop/publisher.bin build-interop/independent.bin
