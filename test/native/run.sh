#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
test_dir=$(mktemp -d "${TMPDIR:-/tmp}/awtrix-reconnect.XXXXXX")
trap 'rm -rf "$test_dir"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror \
    -I"$project_dir/test/native/stubs" -I"$project_dir/src" \
    -include "$project_dir/test/native/stubs/AppDependencies.h" \
    "$project_dir/test/native/reconnect_test.cpp" \
    "$project_dir/src/WiFiManagerWrapper.cpp" "$project_dir/src/MqttHandler.cpp" \
    -o "$test_dir/reconnect_test"
"$test_dir/reconnect_test"
