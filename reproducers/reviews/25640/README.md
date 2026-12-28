# Peer relevance on macOS

Compared [the common base](https://github.com/qbittorrent/qBittorrent/commit/148efd301f205f763fc059555874c00754d4c834) with [PR 25640 at fe16441](https://github.com/qbittorrent/qBittorrent/pull/25640). Tested on macOS 27.3 arm64 with Qt 6.12.1 and libtorrent 2.1.3.

## Reproduce with the PR's own test

Build the test from the first commit of the PR, 3296cac, then from fe16441, using the same Qt version. In each build, set `MallocScribble` on the test process only.

```sh
cmake --build build --target testbittorrentpeerinfo
MallocScribble=1 ./build/test/testbittorrentpeerinfo
```

In a focused build, ten normal runs passed on both revisions. With allocation fill, the test on the original calculation failed ten times at line 55 with 4 instead of 0. The new calculation passed all ten runs. See [the results](test-results.txt).

## Check the displayed values

These captures are from qBittorrent's PeerListWidget running offscreen with the Fusion style. The harness uses the actual PeerInfo, bitfield conversion, sorting proxy and number formatter. It supplies synthetic peer data and substitutes for the torrent, preferences and other application services. No network session was started. The addresses are from a documentation range. The comma is the system decimal separator.

There are 102,417 pieces and 250 missing locally.

| Missing pieces offered by peer | Before | PR |
| --- | --- | --- |
| 250 | 101.6% | 100.0% |
| 125 | 51.6% | 50.0% |
| 0 | 1.6% | 0.0% |

### Before

![Original relevance values](base.png)

### With the PR

![Corrected relevance values](head.png)

From this directory, run `QBT_SOURCE=/path/to/checkout babash run.sh` with the checkout at fe16441 and the base commit available locally. The script checks the unmodified GUI files against that revision. It compiles the two PeerInfo implementations separately. It needs CMake, Ninja, a C++20 compiler, Qt with private Core headers and libtorrent 2.1. The paths assume Apple Silicon Homebrew. Exact reproduction of the original values depends on allocator behavior.
