#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${IDF_PATH:?IDF_PATH auf den verwendeten ESP-IDF-5.5.6-Quellbaum setzen}"
mkdir -p .build/tests
json_path="$IDF_PATH/components/json/cJSON"
gcc -std=c99 -O2 -I"$json_path" -c "$json_path/cJSON.c" -o .build/tests/cjson.o
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I. -I"$json_path" tests/settings_test.cpp firmware/components/mini_auto/settings_json.cpp .build/tests/cjson.o -o .build/tests/settings_test
.build/tests/settings_test
