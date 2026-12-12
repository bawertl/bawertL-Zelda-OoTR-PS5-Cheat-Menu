#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -pedantic menu.cpp tests/test_menu.cpp -o "$build/ui_test"
"$build/ui_test" "$build/language.txt"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -pedantic menu.cpp tests/test_extended.cpp -o "$build/extended_test"
"$build/extended_test" "$build/language.txt"
