# Check the RSS title filter during a refresh

The desktop RSS list should apply the current title filter to incoming articles. This test drives the **Filter feed items...** field and **Update all** button in qBittorrent’s real RSS widget. It checks the individual feed, All and Unread views.

## Run

Use two qBittorrent source trees and their corresponding completed GUI builds. Both builds need the same Qt installation as the test, including Qt Test, CorePrivate, SVG and the offscreen platform plugin. The runner uses a POSIX shell, CMake 3.24 or later, a C++20 compiler and qBittorrent’s development dependencies. It expects a single-configuration build directory for each revision.

Run the following from this directory, replacing all four paths.

```sh
sh run.sh /path/to/original/source /path/to/original/build \
          /path/to/patched/source /path/to/patched/build
```

The runner builds one test target at a time and stores screenshots and logs in `evidence/`. Set `CHECK_OUTPUT` to use a different output directory. A successful comparison requires the original code to exhibit the specific mismatch and the patched code to pass every check.

## What to look for

The initial feed contains three items. Typing `debian` leaves **Debian stable installer** and **Debian live desktop**. The next refresh adds **Debian testing installer** and **Ubuntu Desktop**. The test checks that the feed emitted two new articles and the filter text never changed.

| After Update all | Visible titles, newest first |
| --- | --- |
| Original | Ubuntu Desktop, Debian testing installer, Debian stable installer, Debian live desktop |
| Patched | Debian testing installer, Debian stable installer, Debian live desktop |

Switching views rebuilds the list and returns the same three matching titles in both versions. Pressing Escape in the filter restores all five items in the individual feed.

## Test boundaries

Each run uses a temporary profile and Qt’s offscreen Fusion style. The fixture replaces the download manager with two in-memory XML responses. The RSS session, parser, feed, widgets and Qt signals use qBittorrent code. The harness submits no network requests, starts no BitTorrent session, and leaves existing profiles alone. It was tested on macOS 27.3 arm64 with Qt 6.12.1.
