#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp -o payfix
exec ./payfix "${1:-8080}"
