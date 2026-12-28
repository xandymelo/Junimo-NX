#!/usr/bin/env bash
# Tests the mod list, the set-up file and the button handling on a computer (no Switch needed).
set -euo pipefail
cd "$(dirname "$0")"; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
${CC:-cc} -Wall -Wextra -fsanitize=address,undefined -Isource -o "$T/t" tests/test_mods.c source/mods.c source/setup.c source/lang.c
"$T/t"
