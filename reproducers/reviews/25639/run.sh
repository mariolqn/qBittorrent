#!/bin/sh
set -eu

here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
source=$(CDPATH='' cd -- "${1:-$here/../../..}" && pwd)
checks=$(CDPATH='' cd -- "${2:-$here/../../preview}" && pwd)
ref=af48d7a42e1d140d22f4c19e3d6b2d797f6f2038
out="$here/output"
mkdir -p "$out/pr/src/gui" "$out/adjusted/src/gui"
for name in previewselectdialog.cpp previewselectdialog.h previewselectdialog.ui \
            previewlistdelegate.cpp previewlistdelegate.h progressbarpainter.cpp progressbarpainter.h
do
    file=src/gui/$name
    git -C "$source" show "$ref:$file" > "$out/pr/$file"
    cp "$out/pr/$file" "$out/adjusted/$file"
done
file=src/gui/previewselectdialog.cpp
awk '
    {print}
    /m_ui->previewList->setUniformRowHeights\(true\);/ {
        print "    m_ui->previewList->setEditTriggers(QAbstractItemView::NoEditTriggers);"
        ++matched
    }
    END { if (matched != 1) exit 1 }
' "$out/pr/$file" > "$out/adjusted/$file"
(
    cd "$out"
    flag=0
    diff -u "pr/$file" "adjusted/$file" > comparison.diff || flag=$?
    [ "$flag" -eq 1 ]
    cat comparison.diff
)
if [ -z "${CMAKE_PREFIX_PATH:-}" ] && [ -d /opt/homebrew/opt/qtbase ]; then
    export CMAKE_PREFIX_PATH=/opt/homebrew/opt/qtbase
fi
export QT_QPA_PLATFORM=offscreen
export QT_STYLE_OVERRIDE=Fusion
for branch in pr adjusted; do
    build="$out/build-$branch"
    cmake -S "$checks" -B "$build" "-DQBT_SOURCE=$out/$branch" \
          -DCMAKE_BUILD_TYPE=Release -DCMAKE_AUTOGEN_PARALLEL=1
    cmake --build "$build" --parallel 1
    cmp "$out/$branch/$file" "$build/gui/previewselectdialog.cpp"
    status=0
    "$build/check-preview" selection sortWhileOpen activation previewButton doubleClick cancel noPreviewableFiles \
        > "$out/$branch.txt" 2>&1 || status=$?
    grep -E '^Config:|^QINFO|^PASS +: .*activation|^FAIL!|^ *Actual|^ *Expected|^Totals:' "$out/$branch.txt" || true
    if [ "$branch" = pr ]; then
        [ "$status" -eq 4 ]
        for key in return enter down-return down-enter; do
            grep -Eq "^FAIL! +: CheckPreview::activation\\($key\\)" "$out/pr.txt"
        done
        [ "$(grep -cE 'Actual +\(preview.size\(\)\): 0' "$out/pr.txt")" -eq 4 ]
    else
        [ "$status" -eq 0 ]
    fi
done
printf 'Verified all four activation failures on %s and no failures after NoEditTriggers.\n' "$ref"
