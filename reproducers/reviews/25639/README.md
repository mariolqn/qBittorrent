# Preview selection on macOS

[PR 25639 at af48d7a](https://github.com/qbittorrent/qBittorrent/pull/25639) keeps keyboard focus and the selected file together after restoring the saved sort. The issue below is separate and also occurs on the base revision.

Tested on macOS 27.3 arm64 with Qt 6.12.1 and QMacStyle. A Qt Test harness runs the actual dialog with a synthetic torrent and a temporary profile. The list has keyboard focus and Preview is the default button. The harness sends events to the Cocoa window, checks which widgets receive them and counts the fileSelected signal. These are simulated key events.

| Revision | Return | Keypad Enter | Down then Return | Down then keypad Enter |
| --- | --- | --- | --- | --- |
| [Base, default sort](base-default-cocoa.txt) | 0 | 0 | 0 | 0 |
| [PR, default sort](pr-default-cocoa.txt) | 0 | 0 | 0 | 0 |
| [PR, saved progress sort](pr-cocoa.txt) | 0 | 0 | 0 | 0 |
| [PR with edit triggers disabled](adjusted-cocoa.txt) | 1 | 1 | 1 | 1 |

Each cell is the number of fileSelected emissions. The mouse control worked throughout. With the additional line below, all four activations selected the expected file exactly once.

```cpp
m_ui->previewList->setEditTriggers(QAbstractItemView::NoEditTriggers);
```

The line goes next to setUniformRowHeights in the dialog constructor. The list delegate already provides no editor.

The [native test source](native.cpp) uses the application libraries and a stand-in for Torrent. The [offscreen harness](../../preview/) also tests sort order and selection. To reproduce manually, open Preview selection for a torrent with multiple previewable files. Leave focus in the list. Try Return or keypad Enter on the initial row, then try again after moving down one row. Compare with clicking Preview.

## Run the tests

The offscreen test requires CMake, Git and Qt with Widgets and Test. Use a checkout containing af48d7a and 148efd3. Run from this folder.

```sh
sh run.sh /path/to/checkout
```

The native test uses a full desktop build of the PR or of the one-line adjustment. The build script assumes the Apple Silicon Homebrew layout, Qt 6.12.1 and libtorrent 2.1.3. It generates the unused Torrent methods from the headers. After the offscreen check, run the following while the desktop is available for temporary test dialogs.

```sh
QBT_SOURCE=/path/to/checkout QBT_BUILD=/path/to/build sh build-native.sh
sh check-native.sh cocoa
```
