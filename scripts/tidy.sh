#!/usr/bin/env bash
# Runs clang-tidy on the library and its tests, with the checks in .clang-tidy.
# Any warning is a failure. Linux only.
#
#   sudo scripts/setup-ubuntu.sh --tidy   # once, on Ubuntu
#   scripts/tidy.sh
set -euo pipefail
cd "$(dirname "$0")/.."

case "${1:-}" in
  -h|--help) sed -n '2,6p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
esac

command -v clang-tidy >/dev/null || { echo "no clang-tidy: run scripts/setup-ubuntu.sh --tidy" >&2; exit 1; }

# clang-tidy needs the compile commands and the dependencies' headers.
cmake --preset linux-debug >/dev/null

# One file per process, on every core. xargs fails if any of them does.
find src tests -name '*.cpp' -print0 \
  | xargs -0 -n 1 -P "$(nproc)" clang-tidy -p build/linux-debug --quiet
echo "clang-tidy: ok"
