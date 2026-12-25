#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
for speed in 80000000 160000000; do
  echo "ESP8266 simulation at $speed Hz"
  g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Imock -DF_CPU=${speed}UL -O2 tests.cpp -o ircheck
  ./ircheck
done
