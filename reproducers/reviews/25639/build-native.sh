#!/bin/sh
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
cd "$here"
work=${QBT_SOURCE:?Pass the path of the PR checkout}
build=${QBT_BUILD:?Pass the path of the desktop build}
out="$here/output"
src="$work/src"
prefix=/opt/homebrew
mkdir -p "$out/native"
for name in previewselectdialog.h previewselectdialog.ui previewlistdelegate.cpp \
            previewlistdelegate.h progressbarpainter.cpp progressbarpainter.h
do
    cmp "$src/gui/$name" "$out/pr/src/gui/$name"
done
cmp -s "$src/gui/previewselectdialog.cpp" "$out/adjusted/src/gui/previewselectdialog.cpp" ||
    cmp "$src/gui/previewselectdialog.cpp" "$out/pr/src/gui/previewselectdialog.cpp"
mkdir -p "$out/base/src/gui"
git -C "$work" show 148efd301f205f763fc059555874c00754d4c834:src/gui/previewselectdialog.cpp > "$out/base/src/gui/previewselectdialog.cpp"
# Only the five torrent methods used by PreviewSelectDialog return data.
# Any unexpected dependency fails the experiment instead of silently passing.
awk '
    /^ *virtual .* = 0;/ {
        if ($0 ~ / (name|filePath|fileSize|filesCount|filesProgress)\(/) next
        sub(/^ *virtual /, "        ")
        sub(/ = 0;/, " override { std::abort(); }")
        print
    }
' "$src/base/bittorrent/torrentcontenthandler.h" "$src/base/bittorrent/torrent.h" > "$out/native/unused-torrent-methods.inc"

compile() {
    /usr/bin/c++ -std=c++20 -Wall -Wextra -Wno-unused-parameter -pedantic \
        -DBOOST_ASIO_NO_DEPRECATED -DBOOST_SYSTEM_USE_UTF8 -DENABLE_PLUGINS \
        -DQBT_USES_LIBTORRENT2 -DQT_CORE_LIB -DQT_DISABLE_DEPRECATED_UP_TO=0x060500 \
        -DQT_GUI_LIB -DQT_NETWORK_LIB -DQT_NO_CAST_FROM_ASCII -DQT_NO_CAST_FROM_BYTEARRAY \
        -DQT_NO_CAST_TO_ASCII -DQT_NO_CONTEXTLESS_CONNECT -DQT_NO_DEBUG -DQT_NO_DEBUG_OUTPUT \
        -DQT_NO_NARROWING_CONVERSIONS_IN_CONNECT -DQT_SQL_LIB -DQT_STRICT_ITERATORS \
        -DQT_USE_QSTRINGBUILDER -DQT_WIDGETS_LIB -DQT_XML_LIB -DTORRENT_ABI_VERSION=2 \
        -DTORRENT_LINKING_SHARED -DTORRENT_SSL_PEERS -DTORRENT_USE_LIBCRYPTO \
        -DTORRENT_USE_OPENSSL -D_DARWIN_FEATURE_64_BIT_INODE -DQT_FORCE_ASSERTS -DNDEBUG \
        -I"$out/native" -I"$src" -I"$src/gui" -I"$build/src/gui" \
        -isystem "$prefix/include" -iframework "$prefix/lib" \
        -isystem "$prefix/lib/QtCore.framework/Versions/A/Headers/6.12.1" \
        -isystem "$prefix/lib/QtCore.framework/Versions/A/Headers/6.12.1/QtCore" \
        -isystem "$prefix/include/QtCore" -isystem "$prefix/include/QtGui" \
        -isystem "$prefix/include/QtNetwork" -isystem "$prefix/include/QtSql" \
        -isystem "$prefix/include/QtXml" -isystem "$prefix/include/QtWidgets" \
        -isystem "$prefix/include/QtTest" -O2 -c "$1" -o "$2"
}
compile "$here/native.cpp" "$out/native/test.o"
for branch in base pr adjusted; do
    compile "$out/$branch/src/gui/previewselectdialog.cpp" "$out/native/$branch.o"
    /usr/bin/c++ -Wl,-dead_strip -Wl,-rpath,"$prefix/lib" -F"$prefix/lib" -L"$prefix/lib" \
        "$out/native/test.o" "$out/native/$branch.o" \
        "$build/src/gui/libqbt_gui.a" "$build/src/base/libqbt_base.a" \
        "$build/src/webui/libqbt_webui.a" "$build/src/base/3rdparty/lua/libqbt_lua.a" \
        -framework QtTest -framework QtWidgets -framework QtGui -framework QtCore \
        -framework QtNetwork -framework QtSql -framework QtXml -framework AppKit \
        -framework OpenGL -framework ImageIO -framework Metal -framework UserNotifications \
        -framework Carbon -framework IOKit -framework DiskArbitration -framework UniformTypeIdentifiers \
        -lobjc -ltorrent-rasterbar -lcrypto -lssl -lz -o "$out/native/$branch"
done
