#!/bin/sh
# The engine's own tests, once per game. Needs a C compiler (CC, default clang) and Python 3.
set -eu
cd "$(dirname "$0")/.."
cc=${CC:-clang}
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
python3 tools/addrs.py check games/*/ps2e/game_addrs.h
for game in games/*; do
    flags="-O2 -Wall -fno-strict-aliasing -fwrapv -ffp-contract=off -Iinclude -I$game -Isrc/platform"
    # shellcheck disable=SC2086
    $cc $flags tests/fpbit_test.c src/platform/ps2_fpbit.c tests/guest_stub.c -lm -o "$out/fpbit"
    "$out/fpbit"
    # shellcheck disable=SC2086
    $cc $flags tests/content_digest_test.c src/platform/content_digest.c -o "$out/digest"
    "$out/digest"
    echo "$game: ok"
done
