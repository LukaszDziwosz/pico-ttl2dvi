#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/pico"
printf '%s\n' '#pragma once' 'typedef unsigned int uint;' > "$tmp/pico/types.h"
printf '%s\n' '#include "types.h"' '#define __not_in_flash_func(x) x' > "$tmp/pico/stdlib.h"
${CC:-cc} -DTTL_C128_PACKED=1 -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined \
    -I"$tmp" -Isrc/config -Isrc/capture -Isrc/video -Isrc/view \
    tests/rgbi4/test.c src/view/view.c -o "$tmp/test"
"$tmp/test"
