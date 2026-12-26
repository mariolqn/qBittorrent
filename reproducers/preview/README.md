# Preview selection regression check

This local test exercises [qBittorrent issue #25593](https://github.com/qbittorrent/qBittorrent/issues/25593). It compares a clean Git revision to a working tree. It requires CMake 3.24+, a C++20 compiler, Git, and Qt 6.10+ with Widgets, Test, moc, uic, and the offscreen platform plugin. Use the same Qt installation for both runs.

Run `sh run.sh /path/to/qBittorrent a423f85fc6eac2907716615091979cdde6aa3d3e`. The path must refer to a checkout containing the change and the reference commit. The optional `CMAKE_PREFIX_PATH` environment variable can point to a Qt prefix. Use `CHECK_OUTPUT` to change the default `output/` directory.

CMake builds the unchanged dialog implementation, its Designer form, the list delegate and the progress painter from each revision. The fixture supplies an in-memory torrent, settings and application services. No file transfers, external players, user profiles or public GitHub actions are involved. Qt Test drives the real tree view and observes the emitted file index. The two screenshots use the offscreen Fusion style.

The sample torrent has a text file and five previewable clips. The first clip by name is 25% complete. The third is finished. The test sorts by progress descending, closes and reopens the dialog, and checks that both the current item and the selected item refer to the finished clip. It repeats the check for other sort orders, a moved Name column, and a first launch with no saved settings. It also checks keyboard navigation, preview activation, cancellation, double-click and an empty list.

The separate `keypadProbe` cases exercise Qt's own editable combo and standard dialog buttons. They establish a control for keypad Enter. They do not run qBittorrent's full Add Torrent dialog or simulate a physical macOS keyboard.

| Before | After |
| --- | --- |
| ![Keyboard focus on the feature, trailer selected](before.png) | ![Keyboard focus and selection on the feature](after.png) |

## Manual check

1. Open Preview selection for a local test torrent containing at least two media files. The first file by name should be smaller than another file.
2. Click Size to sort largest first. Close the dialog with Cancel.
3. Reopen Preview selection. The largest file should be both selected and focused.
4. Press Down and Up. The highlight and keyboard focus should move together by one row. Press Return to preview the highlighted file.
5. Repeat with the Progress column and with Name moved to another position.
