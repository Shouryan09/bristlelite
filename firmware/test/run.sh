#!/bin/sh
# Compiles the real sketch against pretend hardware and runs every check.
cd "$(dirname "$0")" || exit 1
B=$(mktemp -d) && c++ -std=c++17 -Wall -Wextra -Wno-unused-parameter -Imock -include mock/Arduino.h test.cpp -o "$B/t" && "$B/t"; r=$?
rm -rf "$B"; exit $r
