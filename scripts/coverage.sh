#!/usr/bin/env bash
# Runs every test and checks that they run every line, branch and condition
# (MC/DC) of the libraries, counted by Clang. The rule, and how to leave out a
# line that can't be tested, are in docs/TESTING-AND-CI.md. Linux only.
#
#   sudo scripts/setup-ubuntu.sh --coverage   # once, on Ubuntu
#   scripts/coverage.sh                       # more arguments go to cmake's configure
#
# Report: build/linux-coverage/coverage/html/index.html
set -euo pipefail
cd "$(dirname "$0")/.."

case "${1:-}" in
  -h|--help) sed -n '2,9p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
esac

for tool in clang++ llvm-cov llvm-profdata python3; do
  command -v "$tool" >/dev/null || { echo "no $tool: run scripts/setup-ubuntu.sh --coverage" >&2; exit 1; }
done

build=build/linux-coverage
out=$build/coverage

cmake --preset linux-coverage "$@"
cmake --build --preset linux-coverage
# Counts and reports from an earlier run would hide lines that stopped being tested.
rm -rf "$build/profiles" "$out"
mkdir -p "$out"
ctest --preset linux-coverage

llvm-profdata merge -sparse "$build"/profiles/*.profraw -o "$build/all.profdata"
what=("-instr-profile=$build/all.profdata" "$build/libs/lens/gompeicv_lens_tests"
  -object "$build/libs/detector/gompeicv_detector_tests" -object "$build/libs/solver/gompeicv_solver_tests")
llvm-cov export -format=lcov "${what[@]}" >"$out/lines.info"
llvm-cov export -skip-functions "${what[@]}" >"$out/branches.json"
llvm-cov show -format=html "-output-dir=$out/html" -show-branches=count -show-mcdc -show-instantiations=false \
  '-ignore-filename-regex=(_deps|tests)/|^/(nix|usr)/' "${what[@]}"
# llvm-cov's folders are closed to other users, which gets in the way of later
# CI steps when this runs as root.
find "$out/html" -type d -exec chmod 755 {} +

python3 scripts/check_coverage.py --lines "$out/lines.info" --branches "$out/branches.json"
