#!/bin/bash
set -euo pipefail
if [ "$#" -gt 0 ]; then file="$(realpath "$1")"; fi
legacy=()
if [ "$#" -gt 1 ]; then legacy=("$(realpath "$2")"); fi
cd "$(dirname "$0")"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
python3 -B fixture.py "$work/test.cmu"
g++ -std=c++17 -Wall -Wextra -Werror -Imock -O2 tests.cpp -lcrypto -o "$work/tests"
"$work/tests" "$work/test.cmu"
if [ "$#" -gt 0 ]; then
 echo "Prüfe Paket $(basename "$file")"
 "$work/tests" "$file" "${legacy[@]}"
fi
