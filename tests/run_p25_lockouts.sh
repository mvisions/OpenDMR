#!/bin/sh
set -eu

cd "$(dirname "$0")/.."
dir=$(mktemp -d)
trap 'rm -f "$dir/lockouts" "$dir/scan" "$dir/ui" "$dir/dual"; rmdir "$dir"' EXIT

common="-Isrc/app -Isrc/ui -Isrc/ui/text -Isrc/ui/widgets -Isrc/services -Isrc/drivers -Isrc/graphics -Isrc/hal -Isrc/config"

cc -std=c11 -Wall -Wextra -Werror -Itests/stubs -Isrc/services \
    src/services/p25_lockouts.c tests/test_p25_lockouts.c -o "$dir/lockouts"
"$dir/lockouts"

cc -std=c11 -Wall -Wextra -Werror -ffunction-sections -fdata-sections $common -Isrc/dmr \
    src/app/scan.c tests/test_p25_scan.c -Wl,--gc-sections -o "$dir/scan"
"$dir/scan"

cc -std=c11 -Wall -Wextra -Werror $common \
    src/app/p25_lockout_ui.c tests/test_p25_lockout_ui.c -o "$dir/ui"
"$dir/ui"

cc -std=c11 -Wall -Wextra -Werror -ffunction-sections -fdata-sections $common -Isrc/dmr \
    -Isrc/graphics/fonts -Ivocoder/c/ambe -Ip25/c/p25 -Ip25/c/imbe \
    tests/test_p25_dual_watch.c -Wl,--gc-sections -o "$dir/dual"
"$dir/dual"
