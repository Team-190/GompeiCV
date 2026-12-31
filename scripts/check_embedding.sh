#!/usr/bin/env bash
# Uses the libraries from another project, each alone and in pairs, and checks
# that packages get the right licences. Linux only.
#
#   scripts/check_embedding.sh    # more arguments go to cmake's configure
#
# Logs: build/embedding/<case>.log
set -euo pipefail
cd "$(dirname "$0")/.."

case "${1:-}" in
  -h|--help) sed -n '2,7p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
esac

out=$PWD/build/embedding
mkdir -p "$out"

fail() { echo "$*" >&2; return 1; }

# embed <case> <libraries>: builds and runs a program that uses them.
embed() {
  local dir=$out/$1 libraries=$2
  shift 2
  cmake -S tests/embedding -B "$dir" -G Ninja "-DLIBRARIES=$libraries" "$@" &&
    cmake --build "$dir" &&
    "$dir/embedding"
}

# package <case> <package> <first line of its licence>
package() {
  local dir=$out/licenses-$1 name=$2 title=$3 docs
  cmake -S tests/licenses -B "$dir" -G Ninja "-DCASE=$1" &&
    cmake --build "$dir" --target package || return 1
  rm -rf "$dir/unpacked"
  mkdir "$dir/unpacked"
  tar -xzf "$dir/$name.tar.gz" -C "$dir/unpacked" || return 1
  docs=$dir/unpacked/$name/share/doc/app
  grep -qF "$title" <(head -3 "$docs/LICENSE.txt") || fail "wrong licence in the package" || return 1
  grep -qF "detect (BSD-3-Clause)" "$docs/THIRD_PARTY_NOTICES.txt" || fail "detect has no notice" || return 1
  if [[ $1 == gpl ]]; then
    grep -qF "engine (GPL-3.0-only)" "$docs/THIRD_PARTY_NOTICES.txt" || fail "engine has no notice"
  else
    ! grep -qF "engine (" "$docs/THIRD_PARTY_NOTICES.txt" || fail "engine has a notice but isn't linked"
  fi
}

# refused <case> <message>: configuring has to fail, with this message.
refused() {
  local dir=$out/licenses-$1 text
  if text=$(cmake -S tests/licenses -B "$dir" -G Ninja "-DCASE=$1" 2>&1); then
    fail "configuring should have failed"
  else
    echo "$text"
    # CMake wraps long messages.
    tr -s ' \n' ' ' <<<"$text" | grep -qF "$2" || fail "failed for another reason"
  fi
}

declare -A jobs=()
start() {
  local name=$1
  shift
  "$@" >"$out/$name.log" 2>&1 &
  jobs[$name]=$!
}

start lens embed lens lens "$@"
start detector embed detector detector "$@"
start solver embed solver solver "$@"
start detector-solver embed detector-solver "detector;solver" "$@"
start licenses-permissive package permissive app "BSD 3-Clause License"
start licenses-gpl package gpl app-gpl "GNU GENERAL PUBLIC LICENSE"
start licenses-undeclared refused undeclared "extra: no gompeicv_declare_license()"
start licenses-unreviewed refused unreviewed "GPL-2.0-only hasn't been reviewed"
start licenses-late refused late "links more libraries after"

failed=0
for name in $(printf '%s\n' "${!jobs[@]}" | sort); do
  if wait "${jobs[$name]}"; then
    echo "ok: $name"
  else
    failed=1
    echo "FAILED: $name" >&2
    tail -n 25 "$out/$name.log" >&2
  fi
done
exit $failed
