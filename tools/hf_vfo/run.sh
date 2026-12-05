#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
out=$(mktemp)
trap 'rm -f "$out"' EXIT
build() {
    cc -std=c11 -O1 -ffunction-sections -fdata-sections -Itools/fm_broadcast/test_include \
    -Isrc/config -Isrc/hal -Isrc/drivers -Isrc/dmr -Isrc/graphics -Isrc/graphics/fonts \
    -Isrc/ui -Isrc/ui/text -Isrc/ui/widgets -Isrc/services -Isrc/app "$@" -Wl,--gc-sections -o "$out"
}
build tools/hf_vfo/test_vfo.c src/services/codeplug.c src/services/radio_tx.c src/ui/widgets/digit_entry.c
"$out"
build tools/hf_vfo/test_rx.c src/drivers/trx_fd68xx.c src/services/radio_rx.c
"$out"
