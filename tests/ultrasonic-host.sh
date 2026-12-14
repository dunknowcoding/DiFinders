#!/usr/bin/env bash
set -eu
out=$(mktemp)
trap 'rm -f "$out"' EXIT
for test in gy_us42 a02yyuw_frames urm09; do
  c++ -std=c++11 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Itests/host "tests/$test.cpp" -o "$out"
  "$out"
  echo "$test passed"
done
