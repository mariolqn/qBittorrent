#!/bin/sh
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
worktree=$(CDPATH='' cd -- "${1:-$here/../..}" && pwd)
ref=${2:-a423f85fc6eac2907716615091979cdde6aa3d3e}
reference=$(git -C "$worktree" rev-parse --verify --end-of-options "$ref^{commit}")
out=${CHECK_OUTPUT:-"$here/output"}
mkdir -p "$out/reference/src/gui"
out=$(CDPATH='' cd -- "$out" && pwd)
for file in previewselectdialog.cpp previewselectdialog.h previewselectdialog.ui \
            previewlistdelegate.cpp previewlistdelegate.h progressbarpainter.cpp progressbarpainter.h
do
    git -C "$worktree" show "$reference:src/gui/$file" > "$out/reference/src/gui/$file"
done

if [ -z "${CMAKE_PREFIX_PATH:-}" ] && [ -d /opt/homebrew/opt/qtbase ]; then
    export CMAKE_PREFIX_PATH=/opt/homebrew/opt/qtbase
fi
export QT_QPA_PLATFORM=offscreen
export QT_SCALE_FACTOR=${QT_SCALE_FACTOR:-2}
export QT_STYLE_OVERRIDE=${QT_STYLE_OVERRIDE:-Fusion}

build_check() {
    cmake -S "$here" -B "$out/build-$1" "-DQBT_SOURCE=$2" -DCMAKE_BUILD_TYPE=Release
    cmake --build "$out/build-$1" --parallel "${BUILD_JOBS:-1}"
}

build_check before "$out/reference"
build_check after "$worktree"
printf '\nUpstream version %s (the selection check should fail)\n' "$reference"
status=0
PREVIEW_PNG="$out/before.png" "$out/build-before/check-preview" > "$out/before.txt" 2>&1 || status=$?
cat "$out/before.txt"
if [ "$status" -eq 0 ] || [ "$status" -gt 127 ] || ! grep -Fq 'FAIL!  : CheckPreview::selection(progress-desc)' "$out/before.txt"; then
    printf '%s\n' 'The upstream failure was not reproduced. Check the log.' >&2
    exit 1
fi
printf '\nCurrent worktree (all checks should pass)\n'
status=0
PREVIEW_PNG="$out/after.png" "$out/build-after/check-preview" > "$out/after.txt" 2>&1 || status=$?
cat "$out/after.txt"
[ "$status" -eq 0 ] && [ -s "$out/before.png" ] && [ -s "$out/after.png" ] || exit 1
printf '\nVerified the failure and the fix. Logs and dialog captures are in %s\n' "$out"
