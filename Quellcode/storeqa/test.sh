#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Imock -O2 storage_test.cpp -o storage_test
./storage_test
