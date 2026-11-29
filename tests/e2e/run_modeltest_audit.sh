#!/bin/sh
# ModelTest (museum) visual audit: enter the museum, visit every exhibit
# and screenshot it, one PNG per exhibit. Excluded from the default
# run_e2e.sh set (the script is @slow).
# Usage: sh tests/e2e/run_modeltest_audit.sh
# Output: tests/e2e/modeltest_NNN_<name>.png (gitignored) and
# tests/e2e/modeltest_manifest.txt (the dump_modeltest spawn manifest).
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
EXE=${PHARMASEA_EXE:-$ROOT/pharmasea.exe}
OUT=$ROOT/tests/e2e

rm -f "$OUT"/modeltest_*.png "$OUT"/modeltest_manifest.txt
LOG=$(mktemp)
trap 'rm -f "$LOG"' EXIT INT TERM

timeout "${E2E_TIMEOUT:-1500}" "$EXE" --local --e2e tests/e2e/18_modeltest_audit.e2e 2>&1 | tee "$LOG"

grep "modeltest:" "$LOG" | sed 's/.*modeltest:/modeltest:/' > "$OUT/modeltest_manifest.txt" || true

count=$(ls "$OUT"/modeltest_*.png 2>/dev/null | wc -l | tr -d ' ')
if [ "$count" -ne 65 ]; then
    echo "[FAIL] expected 65 screenshots (overview + 64 exhibits), got $count" >&2
    exit 1
fi
test -s "$OUT/modeltest_manifest.txt" || { echo "[FAIL] empty manifest" >&2; exit 1; }
echo "[PASS] $count screenshots + manifest in $OUT"
