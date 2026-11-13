#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
variant=${1:-base}
case "$variant" in base|extra|full) ;; *) echo "unknown variant: $variant" >&2; exit 2;; esac
export TERM=${TERM:-xterm}
test -c /dev/fuse || { echo 'FUSE device unavailable' >&2; exit 1; }
# The legacy scripts reset ~/ddriver. Refuse to use a pre-existing personal disk.
test ! -e "$HOME/ddriver" || { echo 'Run grade in a disposable container with no personal ~/ddriver' >&2; exit 1; }
scratch=$(mktemp -d /tmp/lab5-grade.XXXXXX)
cleanup() {
    for mountpoint in "$PWD/fs/newfs/tests/mnt" "$PWD/fs/demo/tests/test_mnt"; do
        if mountpoint -q "$mountpoint"; then fusermount -u "$mountpoint"; fi
    done
    rm -f "$HOME/ddriver" "$HOME/ddriver.log"
    rm -rf "$scratch"
}
trap cleanup EXIT
mkdir "$scratch/bin"
cat > "$scratch/bin/ddriver" <<'EOF'
#!/bin/bash
set -e
case "$1" in
    -r) truncate -s 0 "$HOME/ddriver"; truncate -s 4194304 "$HOME/ddriver" ;;
    *) echo 'grade only provides ddriver -r' >&2; exit 2 ;;
esac
EOF
chmod +x "$scratch/bin/ddriver"
export PATH="$scratch/bin:$PATH"
if [[ "$variant" != extra ]]; then
    (cd fs/demo/tests && bash test.sh) | tee "$scratch/demo.log"
    grep -q 'Test Pass!!!' "$scratch/demo.log"
    rm -f "$HOME/ddriver" "$HOME/ddriver.log"
fi
level=N; expected=30
if [[ "$variant" != base ]]; then level=E; expected=34; fi
printf '%s\n' "$level" | bash fs/newfs/tests/test.sh > "$scratch/base.log" 2>&1
cat "$scratch/base.log"
grep -q "Score: $expected/$expected" "$scratch/base.log"
if grep -q 'fail:' "$scratch/base.log"; then exit 1; fi
rm -f "$HOME/ddriver" "$HOME/ddriver.log"
if [[ "$variant" != base ]]; then
    bash fs/newfs/tests/test.sh all
    python3 scripts/test_edges.py
    model_python=${LAB5_MODEL_PYTHON:-python3}
    if [[ -z "${LAB5_MODEL_PYTHON:-}" && -x /opt/lab5-python/bin/python ]]; then
        model_python=/opt/lab5-python/bin/python
    fi
    "$model_python" scripts/test_model.py
fi
echo "PASS make grade ($variant)"
