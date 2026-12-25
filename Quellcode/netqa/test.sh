#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
g++ -std=c++17 -Wall -Wextra -Werror -Imock -O2 tests.cpp -o netcheck
./netcheck | tee netcheck.log
