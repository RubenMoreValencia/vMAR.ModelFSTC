#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="${FSTC_BUILD_DIR:-$(mktemp -d "${TMPDIR:-/tmp}/fstc-linux.XXXXXX")}"
mkdir -p "$build"
cc="${CC:-cc}"
flags=(-std=c2x -Wall -Wextra -Werror -pedantic -I"$root/include")
if [[ "${MF_SANITIZE:-0}" == 1 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
else
  flags+=(-O2)
fi
for test in model balance expression causal delay export import xmile session scientific convergence; do
  "$cc" "${flags[@]}" "$root/src/model.c" "$root/src/import.c" "$root/src/xmile.c" \
    "$root/src/session.c" "$root/tests/test_${test}.c" -lexpat -lm -o "$build/$test"
  case "$test" in
    session|convergence) "$build/$test" "$root/examples/lineal.json" ;;
    scientific) "$build/$test" "$root/cases/scientific" "$build/scientific_bank.csv" ;;
    *) "$build/$test" ;;
  esac
  echo "$test PASS"
done
echo "Evidencia local: $build"
