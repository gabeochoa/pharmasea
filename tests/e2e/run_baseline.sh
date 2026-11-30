#!/bin/sh
# Run the 50 pre-migration baseline E2E tests (5 per afterhours target),
# validate every screenshot is non-empty and non-blank, and stitch
# labeled contact sheets (tests/e2e/baseline/sheet_N.png, gitignored).
# Usage: sh tests/e2e/run_baseline.sh [group_filter]
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
EXE=${PHARMASEA_EXE:-$ROOT/pharmasea.exe}
BASE=$ROOT/tests/e2e/baseline
FILTER=${1:-}
JOBS=${BASELINE_JOBS:-2}

scripts=$(find "$BASE" -name "*.e2e" | sort)
if [ -n "$FILTER" ]; then
    scripts=$(printf '%s\n' "$scripts" | grep "$FILTER" || true)
fi
if [ -z "$scripts" ]; then
    echo "no baseline scripts matched '$FILTER'" >&2
    exit 1
fi

total=$(printf '%s\n' "$scripts" | wc -l | tr -d ' ')
echo "Running $total baseline E2E tests (jobs=$JOBS)..."

# Clean old PNGs for matched scripts
for f in $scripts; do
    rm -f "${f%.e2e}.png" "${f%.e2e}_FAIL.png"
done

RES_DIR=$(mktemp -d)
trap 'rm -rf "$RES_DIR"' EXIT INT TERM

printf '%s\n' "$scripts" | xargs -P "$JOBS" -I {} sh -c '
    f="$1"
    exe="$2"
    res="$3"
    root="$4"
    rel="${f#$root/}"
    tag=$(printf "%s" "$rel" | tr "/" "_")
    extra=""
    case "$f" in
        *01_corrupt_save_no_crash.e2e)
            extra="--load-save $root/tests/e2e/fixtures/corrupt_slot.bin"
            ;;
    esac
    if timeout 150 nice -n 15 "$exe" --local --e2e "$f" $extra > "$res/$tag.log" 2>&1; then
        case "$f" in
            */05_models/*)
                if grep -qiE "fallback cube|gltf load failed|LoadModel failed|Skipping Model Loading" "$res/$tag.log"; then
                    echo "[FAIL] $rel (model load error / fallback cube in log)"
                    touch "$res/$tag.fail"
                    exit 0
                fi
                ;;
            */09_warn_once/01_*|*/09_warn_once/02_*|*/09_warn_once/03_*|*/09_warn_once/05_*)
                dup=$(grep "^\[WARN\]" "$res/$tag.log" | sort | uniq -c | awk "\$1 > 3 {print}" || true)
                if [ -n "$dup" ]; then
                    echo "[FAIL] $rel (repeated [WARN] spam in log)"
                    printf "%s\n" "$dup" | head -3 | sed "s/^/  /"
                    touch "$res/$tag.fail"
                    exit 0
                fi
                ;;
        esac
        echo "[PASS] $rel"
    else
        rc=$?
        echo "[FAIL] $rel (exit $rc)"
        grep -E "ERROR|FAIL" "$res/$tag.log" | head -5 | sed "s/^/  /"
        touch "$res/$tag.fail"
    fi
' _ {} "$EXE" "$RES_DIR" "$ROOT"

fails=$(ls "$RES_DIR"/*.fail 2>/dev/null | wc -l | tr -d ' ')
if [ "$fails" -gt 0 ]; then
    echo "[FAIL] $fails / $total baseline tests failed" >&2
    exit 1
fi

# Validate every PNG exists, is non-empty, not solid-colour, and build contact sheets.
python3 - "$BASE" "$FILTER" <<'PY'
import glob, os, sys
from PIL import Image, ImageDraw, ImageStat

base, filt = sys.argv[1], sys.argv[2]
scripts = sorted(glob.glob(os.path.join(base, "*", "*.e2e")))
if filt:
    scripts = [s for s in scripts if filt in s]

pngs = []
bad = []
for s in scripts:
    p = s[:-4] + ".png"
    if not os.path.exists(p) or os.path.getsize(p) == 0:
        bad.append(f"missing/empty: {p}")
        continue
    im = Image.open(p).convert("RGB")
    st = ImageStat.Stat(im)
    if max(st.stddev) < 1.0:
        bad.append(f"blank/solid frame (stddev={st.stddev}): {p}")
        continue
    pngs.append((os.path.relpath(s, base)[:-4], p))

if bad:
    for b in bad:
        print("[FAIL]", b, file=sys.stderr)
    sys.exit(1)

tw, th = 320, 200
cols, rows = 2, 5
per_sheet = cols * rows
for idx in range(0, len(pngs), per_sheet):
    batch = pngs[idx:idx + per_sheet]
    sheet = Image.new("RGB", (cols * tw, rows * th), (24, 26, 30))
    draw = ImageDraw.Draw(sheet)
    for i, (label, path) in enumerate(batch):
        im = Image.open(path).resize((tw, th - 20))
        r, c = divmod(i, cols)
        sheet.paste(im, (c * tw, r * th))
        draw.rectangle([c * tw, r * th + th - 20, (c + 1) * tw, (r + 1) * th],
                       fill=(18, 20, 24))
        draw.text((c * tw + 6, r * th + th - 16), label, fill=(235, 238, 242))
    out = os.path.join(base, f"sheet_{idx // per_sheet}.png")
    sheet.save(out)
print(f"[PASS] validated {len(pngs)} screenshots + wrote {(len(pngs) + per_sheet - 1) // per_sheet} contact sheets in {base}")
PY
