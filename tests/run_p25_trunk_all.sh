#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT HUP INT TERM
cc -std=gnu11 -O2 -Wall -ffunction-sections -fdata-sections \
    -Isrc/config -Isrc/hal -Isrc/drivers -Isrc/dmr -Isrc/graphics -Isrc/graphics/fonts \
    -Isrc/ui -Isrc/ui/text -Isrc/ui/widgets -Isrc/services -Isrc/app \
    -Isrc/freertos/include -Isrc/freertos/portable/CK803 \
    -Ivocoder/c/ambe -Ip25/c/p25 -Ip25/c/imbe \
    tests/test_p25_trunk_all.c p25/c/p25/p25_trunking.c \
    -Wl,--gc-sections -o "$binary"
"$binary"
