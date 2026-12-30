#!/usr/bin/env bash
# Installs the GompeiLens build and lint toolchain on Ubuntu 26.04, at the
# versions pinned in versions.json. Used by CI and by developers who aren't
# on NixOS. Needs root (run with sudo, or as root in a container).
#
# Usage: scripts/setup-ubuntu.sh [--lint] [--coverage] [--tidy]
#   --lint      also install the lint tools (clang-format, gersemi, actionlint)
#   --coverage  also install Clang and LLVM, for scripts/coverage.sh
#   --tidy      also install clang-tidy, for scripts/tidy.sh
set -euo pipefail
cd "$(dirname "$0")/.."

LINT=0
COVERAGE=0
TIDY=0
for arg in "$@"; do
  case "$arg" in
    --lint) LINT=1 ;;
    --coverage) COVERAGE=1 ;;
    --tidy) TIDY=1 ;;
    -h|--help) sed -n '2,9p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
    *) echo "unknown argument: $arg" >&2; exit 2 ;;
  esac
done

SUDO=""
if [[ $(id -u) -ne 0 ]]; then SUDO="sudo"; fi
export DEBIAN_FRONTEND=noninteractive

$SUDO apt-get update -q
$SUDO apt-get install -y -q --no-install-recommends \
  build-essential cmake ninja-build git ca-certificates curl python3 python3-venv jq

ver() { jq -r "$1" versions.json; }

# Check the minimums from versions.json.
version_ge() { [[ "$(printf '%s\n%s\n' "$2" "$1" | sort -V | head -1)" == "$2" ]]; }
check() {
  local name=$1 have=$2 want=$3
  if version_ge "$have" "$want"; then
    echo "ok: $name $have (>= $want)"
  else
    echo "error: $name $have is older than $want (versions.json)" >&2
    exit 1
  fi
}
check cmake "$(cmake --version | head -1 | awk '{print $3}')" "$(ver .toolchain.cmake_min)"
check gcc "$(gcc -dumpfullversion)" "$(ver .toolchain.gcc_min)"
check ninja "$(ninja --version)" "$(ver .toolchain.ninja_min)"

if [[ $COVERAGE == 1 ]]; then
  $SUDO apt-get install -y -q --no-install-recommends clang llvm libclang-rt-dev
fi

if [[ $TIDY == 1 ]]; then
  # Exactly this version: newer ones add checks, which would fail CI by themselves.
  ct_major=$(ver .tools.clang_tidy_major)
  $SUDO apt-get install -y -q --no-install-recommends "clang-tidy-$ct_major"
  $SUDO ln -sf "/usr/bin/clang-tidy-$ct_major" /usr/local/bin/clang-tidy
fi

if [[ $LINT == 1 ]]; then
  cf_major=$(ver .tools.clang_format_major)
  if $SUDO apt-get install -y -q --no-install-recommends "clang-format-$cf_major"; then
    $SUDO ln -sf "/usr/bin/clang-format-$cf_major" /usr/local/bin/clang-format
  else
    echo "warning: clang-format-$cf_major isn't packaged; using the default clang-format" >&2
    $SUDO apt-get install -y -q --no-install-recommends clang-format
  fi

  # The CMake formatter, at the exact version (formatting changes between
  # releases), in its own venv.
  python3 -m venv .venv-lint
  .venv-lint/bin/pip install -q "gersemi==$(ver .tools.gersemi)"
  $SUDO ln -sf "$PWD/.venv-lint/bin/gersemi" /usr/local/bin/gersemi

  # actionlint: official release binary, at the pinned version.
  al=$(ver .tools.actionlint)
  curl -fsSL "https://github.com/rhysd/actionlint/releases/download/v${al}/actionlint_${al}_linux_amd64.tar.gz" \
    | $SUDO tar -xz -C /usr/local/bin actionlint
  actionlint --version | head -1
fi
