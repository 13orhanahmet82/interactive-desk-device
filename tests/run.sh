#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
flags=(-Itests -std=c++11 -Wall -Wextra -Werror -pedantic)
for servo in 0 1; do
  for piezo in 0 1; do
    g++ "${flags[@]}" -DUSE_SERVO="$servo" -DUSE_PIEZO="$piezo" tests/test.cpp -o "$tmp/test"
    "$tmp/test" > "$tmp/jitter.csv"
    diff -u tests/jitter.csv "$tmp/jitter.csv"
  done
done
g++ "${flags[@]}" -Wno-unused-variable tests/sensor.cpp -o "$tmp/sensor"
"$tmp/sensor"
echo 'PASS SensorTest'
