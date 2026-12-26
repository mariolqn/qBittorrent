# qbittorrent-nox startup on macOS

[The reference crash](baseline.txt) occurs after the original process exits successfully. In this case the daemon aborted while Qt was locating its TLS backend. The macOS file manager rejected a call in a forked process that had not called exec.

A foreground run with the same build, profile settings and sandbox stayed alive until SIGTERM. Both runs used fresh temporary profiles with no torrents, IP traffic blocked, and peer discovery disabled. The launcher exit code alone cannot distinguish these outcomes.

The related [macOS CI warning](https://github.com/qbittorrent/qBittorrent/issues/15630) comes from the call to `daemon(1, 0)` in `src/app/main.cpp`.

[The patched build](https://github.com/mariolqn/qBittorrent/commit/3980c178d0476915c0c34a166dd15af679b4f395) passed [the same startup checks](patched.txt) with the default descriptor limit and with an unlimited soft limit. The checks also verified the session, standard streams, an inherited file descriptor, duplicate launch rejection and clean shutdown after SIGTERM. All 26 CTest targets passed.

To check the behavior, build with `-DGUI=OFF -DTESTING=ON` and use a new temporary profile with networking restricted. Run `qbittorrent-nox -d --profile=<temporary-directory>` and check the PID in `qBittorrent/config/lockfile` under the profile. The PID should belong to the new process. Repeating the command should fail without changing the PID. After stopping that test process, its lock should disappear.
