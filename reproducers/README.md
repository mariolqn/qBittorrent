# qBittorrent regression checks on macOS

These examples use [a423f85](https://github.com/qbittorrent/qBittorrent/commit/a423f85fc6eac2907716615091979cdde6aa3d3e) as the reference. The test machine ran macOS 27.3 on Apple Silicon with Qt 6.12.1 and libtorrent 2.1.3. No torrents or personal settings are required.

| Check | What to look for |
| --- | --- |
| [Preview selection](preview/) | When the saved sort order is restored, the current row and the selected row should match. |
| [Peer relevance](peers/) | Inverting a map with one missing piece should produce exactly one set bit. |
| [Daemon startup](macos/) | A successful launcher exit should leave a working background process holding the profile lock. |

The examples are on a separate branch so the fixes can be reviewed independently.
