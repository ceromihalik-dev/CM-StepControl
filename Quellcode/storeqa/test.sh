#!/bin/bash
set -euo pipefail
# Optionaler Vergleich mit dem ursprünglichen Firmwareordner der 1.10.1
# bash storeqa/test.sh ../../CM-StepControl-1.10.1/Quellcode/CM_StepControl
old=""
if [[ $# -eq 1 ]]; then
  old=$(cd -- "$1" && pwd -P)
  test -f "$old/Settings.h"
fi
cd "$(dirname "$0")"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
build=(g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Imock -O2)
"${build[@]}" storage_test.cpp -o "$work/storage_test"
"$work/storage_test"
if [[ -n "$old" ]]; then
  "${build[@]}" -I"$old" -DWRITER_1101 interop.cpp -o "$work/writer"
  "${build[@]}" -I../CM_StepControl interop.cpp -o "$work/reader"
  "$work/writer" | "$work/reader"
fi
