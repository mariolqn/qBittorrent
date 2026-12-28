# RSS filtering during a feed refresh

Compare [d2e0711](https://github.com/qbittorrent/qBittorrent/commit/d2e07119af39a9d93b625e5cdc1b2effc821c66b) with [the two-file patch](https://github.com/mariolqn/qBittorrent/commit/5ff35001b2e356273868e06c2760c3a71a8bd350). The tests ran on macOS 27.3 arm64 with Qt 6.12.1, Apple Clang 21 and libtorrent 2.1.3. The screenshots show the desktop reader using an in-memory feed with no downloads.

## Reproduction

1. Open an RSS feed with two Debian articles and one Fedora article. Enter `debian` in **Filter feed items** and select the first match.
2. Refresh the feed while it adds **Debian testing installer** and **Ubuntu Desktop**.
3. Check the list without editing the filter. The existing code also inserts Ubuntu Desktop. Switching to another feed and back removes it again.
4. With the fix, only the matching title appears. The selected article stays selected. Clear the filter to see all five articles.

### Original reader

![The debian filter still shows Ubuntu Desktop after an update](before.png)

### Patched reader

![After the same update only the three Debian articles appear](after.png)

## Run the tests offline

The [focused test](widget/) compiles the original article list, folder, item and article sources with an in-memory feed and a theme stand-in. Use CMake, Ninja, Qt 6.10 or newer with Widgets and Test, and a C++20 compiler. From this directory, run each command separately. The first reproduces the regression and should fail. The second should pass.

```sh
bash widget/run.sh /path/to/original/source /tmp/qbt-rss-before
bash widget/run.sh /path/to/patched/source /tmp/qbt-rss-after
```

The [reader test](reader/) exercises the real **Update all** button, parser, session and widgets with a local replacement for the download manager. It requires corresponding desktop build trees. See [results.txt](results.txt) for the results in the individual feed, All and Unread views.

Both test harnesses are separate from the application change. The change only affects which articles the desktop list displays. It does not alter storage, feed fetching or the auto-downloader.
