#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
repo=${QBT_SOURCE:?Set QBT_SOURCE to a qBittorrent checkout containing the base and PR commits}
base=148efd301f205f763fc059555874c00754d4c834
head=fe1644173bec73b32747e5cae9303ffb7cf147cb
git -C "$repo" show "$base:src/base/bittorrent/peerinfo.cpp" >base.cpp
git -C "$repo" show "$head:src/base/bittorrent/peerinfo.cpp" >head.cpp
for file in src/gui/properties/{peerlistwidget,peerlistsortmodel}.{cpp,h} src/base/bittorrent/{peerinfo.h,ltqbitarray.cpp,peeraddress.cpp} src/base/utils/string.cpp; do
  git -C "$repo" show "$head:$file" | cmp - "$repo/$file"
done
cmake -S . -B build -G Ninja -DQBT_SOURCE="$repo" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/opt/homebrew
cmake --build build --parallel 1
for revision in base head; do
  echo "$revision"
  QT_QPA_PLATFORM=offscreen QT_STYLE_OVERRIDE=Fusion QT_SCALE_FACTOR=2 MallocScribble=1 \
    "build/show-$revision" "$revision" "$revision.png"
done
