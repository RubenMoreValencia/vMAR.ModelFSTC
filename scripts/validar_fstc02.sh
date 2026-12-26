#!/bin/sh
# Validación directa C. VMAR_SOURCE apunta al código vMAR 0.2.0.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
: "${VMAR_SOURCE:?Defina VMAR_SOURCE con la carpeta del repositorio vMAR 0.2.0}"
CC=${CC:-cc}
OUT=${FSTC_BUILD_DIR:-"$ROOT/build-fstc02-direct"}
mkdir -p "$OUT"
OUT=$(CDPATH= cd -- "$OUT" && pwd)
STD=-std=c2x
if printf 'int main(void){return 0;}\n' | "$CC" -std=c23 -x c -fsyntax-only - >/dev/null 2>&1; then STD=-std=c23; fi
case $(uname -s) in Darwin) SHARED=-dynamiclib; LIB="$OUT/libvmar_modelfstc.dylib";;
*) SHARED=-shared; LIB="$OUT/libvmar_modelfstc.so";; esac
FLAGS="$STD -Wall -Wextra -Werror -pedantic -O2"
SOURCES="$ROOT/src/model.c $ROOT/src/import.c $ROOT/src/xmile.c $ROOT/src/session.c $ROOT/src/visual.c"
"$CC" $FLAGS -fPIC $SHARED -I"$ROOT/include" -I"$VMAR_SOURCE/include" \
  "$ROOT/src/model.c" "$ROOT/src/import.c" "$ROOT/src/xmile.c" "$ROOT/src/session.c" \
  "$ROOT/src/visual.c" "$ROOT/src/vmar_adapter.c" "$VMAR_SOURCE/src/vmar_core.c" \
  -lexpat -lm -o "$LIB"
for name in model balance expression causal delay export import xmile session scientific convergence vmar h02 h02_vmar; do
  "$CC" $FLAGS -UNDEBUG -I"$ROOT/include" -I"$VMAR_SOURCE/include" \
    "$ROOT/tests/test_$name.c" "$LIB" -Wl,-rpath,"$OUT" -lexpat -lm -o "$OUT/test_$name"
  case "$name" in
    session|convergence) "$OUT/test_$name" "$ROOT/examples/lineal.json";;
    scientific) "$OUT/test_$name" "$ROOT/cases/scientific" "$OUT/scientific_bank.csv";;
    h02) "$OUT/test_$name" "$ROOT/cases/scientific/friberg_5.json";;
    h02_vmar) "$OUT/test_$name" "$ROOT/examples/friberg_entrada.json";;
    *) "$OUT/test_$name";;
  esac
  printf '%s PASS\n' "$name"
done
MODELFSTC_LIBRARY="$LIB" PYTHONPATH="$ROOT/bindings/python" PYTHONDONTWRITEBYTECODE=1 \
  python3 "$ROOT/tests/test_h02_python.py" "$ROOT"
printf 'python_h02 PASS\n'
printf 'Validación directa PASS. Biblioteca: %s\n' "$LIB"
