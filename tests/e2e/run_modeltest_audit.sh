#!/bin/sh
# ModelTest (museum) visual audit: enter the museum, visit every exhibit
# and screenshot it, verify zero model load errors / fallback cubes /
# unexpected box fallbacks, and build labeled contact sheets.
# Excluded from the default run_e2e.sh set (the script is @slow).
# Usage: sh tests/e2e/run_modeltest_audit.sh
# Output: tests/e2e/modeltest_NNN_<name>.png, modeltest_sheet_N.png,
# and tests/e2e/modeltest_manifest.txt (all gitignored).
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
EXE=${PHARMASEA_EXE:-$ROOT/pharmasea.exe}
OUT=$ROOT/tests/e2e

rm -f "$OUT"/modeltest_*.png "$OUT"/modeltest_manifest.txt
LOG=$(mktemp)
trap 'rm -f "$LOG"' EXIT INT TERM

# Do not pipe through tee directly (POSIX sh would mask $EXE's exit code).
status=0
timeout "${E2E_TIMEOUT:-900}" "$EXE" --local --e2e tests/e2e/18_modeltest_audit.e2e > "$LOG" 2>&1 || status=$?
cat "$LOG"
if [ "$status" -ne 0 ]; then
    echo "[FAIL] 18_modeltest_audit.e2e exited with status $status" >&2
    exit 1
fi

grep "modeltest:" "$LOG" | sed 's/.*modeltest:/modeltest:/' > "$OUT/modeltest_manifest.txt" || true

# 1. Verify zero fallback cubes or model load failures.
if grep -iE "fallback cube|gltf load failed|LoadModel failed" "$LOG"; then
    echo "[FAIL] model load failure / fallback cube detected" >&2
    exit 1
fi

# 2. Verify every exhibit renders a model (only TriggerArea & Face billboard may be 'box').
bad_boxes=$(grep " box$" "$OUT/modeltest_manifest.txt" | grep -vE "TriggerArea|Face" || true)
if [ -n "$bad_boxes" ]; then
    echo "[FAIL] unexpected box-fallback exhibits:" >&2
    echo "$bad_boxes" >&2
    exit 1
fi

# 3. Verify all 65 screenshots exist and are non-empty.
count=$(ls "$OUT"/modeltest_[0-9][0-9][0-9]_*.png 2>/dev/null | wc -l | tr -d ' ')
if [ "$count" -ne 65 ]; then
    echo "[FAIL] expected 65 screenshots (overview + 64 exhibits), got $count" >&2
    exit 1
fi
for f in "$OUT"/modeltest_[0-9][0-9][0-9]_*.png; do
    test -s "$f" || { echo "[FAIL] empty screenshot: $f" >&2; exit 1; }
done
test -s "$OUT/modeltest_manifest.txt" || { echo "[FAIL] empty manifest" >&2; exit 1; }

# 4. Assemble labeled contact sheets (4x4 per sheet, cropped around centre).
python3 - "$OUT" <<'PY'
import glob, os, sys
from PIL import Image, ImageDraw

out_dir = sys.argv[1]
shots = sorted(glob.glob(os.path.join(out_dir, "modeltest_[0-9][0-9][0-9]_*.png")))
# Skip 000_overview for the per-exhibit sheets (64 exhibits -> 4 sheets of 4x4)
exhibits = [s for s in shots if not os.path.basename(s).startswith("modeltest_000_")]
tw, th = 320, 220
cols, rows = 4, 4
per_sheet = cols * rows
for s_idx in range(0, len(exhibits), per_sheet):
    batch = exhibits[s_idx:s_idx + per_sheet]
    sheet = Image.new("RGB", (cols * tw, rows * th), (24, 26, 30))
    draw = ImageDraw.Draw(sheet)
    for i, path in enumerate(batch):
        im = Image.open(path)
        w, h = im.size
        # Crop central 55% around the exhibit (just north of player)
        cw, ch = int(w * 0.50), int(h * 0.55)
        x0 = (w - cw) // 2
        y0 = int(h * 0.14)
        crop = im.crop((x0, y0, x0 + cw, y0 + ch)).resize((tw, th - 22))
        r, c = divmod(i, cols)
        sheet.paste(crop, (c * tw, r * th))
        label = os.path.splitext(os.path.basename(path))[0].replace("modeltest_", "")
        draw.rectangle([c * tw, r * th + th - 22, (c + 1) * tw, (r + 1) * th],
                       fill=(20, 22, 26))
        draw.text((c * tw + 6, r * th + th - 17), label, fill=(235, 238, 242))
    out_png = os.path.join(out_dir, f"modeltest_sheet_{s_idx // per_sheet}.png")
    sheet.save(out_png)
print(f"wrote {(len(exhibits) + per_sheet - 1) // per_sheet} contact sheets in {out_dir}")
PY

echo "[PASS] $count screenshots, 0 load errors, 0 unexpected boxes + contact sheets in $OUT"
