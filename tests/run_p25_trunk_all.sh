#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d)
trap 'rm -f "$dir/lockouts.o" "$dir/test"; rmdir "$dir"' EXIT
cc -std=gnu11 -O2 -Wall -ffunction-sections -fdata-sections \
    -Itests/stubs -Isrc/services -c src/services/p25_lockouts.c -o "$dir/lockouts.o"
cc -std=gnu11 -O2 -Wall -ffunction-sections -fdata-sections \
    -Isrc/config -Isrc/hal -Isrc/drivers -Isrc/dmr -Isrc/graphics -Isrc/graphics/fonts \
    -Isrc/ui -Isrc/ui/text -Isrc/ui/widgets -Isrc/services -Isrc/app \
    -Isrc/freertos/include -Isrc/freertos/portable/CK803 \
    -Ivocoder/c/ambe -Ip25/c/p25 -Ip25/c/imbe \
    tests/test_p25_trunk_all.c p25/c/p25/p25_trunking.c "$dir/lockouts.o" \
    -Wl,--gc-sections -o "$dir/test"
"$dir/test"
