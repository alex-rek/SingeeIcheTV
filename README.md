# SingeeIcheTV

A native YouTube client for TV and desktop, for Linux and Windows. It is a C++20 / Qt 6 (QML) / libmpv
reimplementation of the ideas of [SmartTube](https://github.com/yuliskov/SmartTube) (the Android TV client),
written from scratch and driven entirely with a D-pad or the keyboard.

Developed by Artic Fox Apps. Russian readme: [README.ru.md](README.ru.md).

> **Unofficial.** SingeeIcheTV is not affiliated with, endorsed by or sponsored by YouTube or Google. It talks to
> YouTube's undocumented InnerTube API as the TV web client does, so it can break whenever YouTube changes that API.
> Use it with your own account and at your own risk. The interface is in Russian.

## Features

- Home with rows that load more as you scroll, Subscriptions, History, Playlists (incl. Watch later and Liked),
  Channels (a list of your subscriptions next to their videos), Your videos, and the topic sections Sports,
  Music and Kids (Kids is a set of searches: YouTube offers no Kids feed to the TV client).
- Sign-in with the device-code flow (`google.com/device`); the Google password is never typed into the app.
  Several accounts, including brand channels.
- Playback through mpv: real video and audio format lists, quality, speed, subtitles (colour, background, size,
  position), zoom, buffer size, sleep timer, comments, like/dislike, subscribe, queue and suggestions.
- SponsorBlock (per-category action: nothing / skip / skip with a notice / ask) and DeArrow, queried through the
  k-anonymity hash-prefix API so the service never learns which video you watch.
- SmartTube-style playback modes (continuous, repeat, shuffle, playlist only, reverse, pause, stop after one video)
  and a configurable exit by Back (never / double / single).
- Live streams are played from their HLS manifest. This works on Linux; on Windows it is unreliable and the
  "Live" section is hidden for now.
- Shorts are intentionally left out.

## Build on Debian 13 / Ubuntu 24.04

```sh
sudo apt install build-essential cmake pkg-config qt6-base-dev qt6-declarative-dev \
    qml6-module-qtquick qml6-module-qtquick-window qml6-module-qtquick-controls \
    qml6-module-qtquick-layouts qml6-module-qtqml-workerscript \
    libmpv-dev libquickjs qt6-image-formats-plugins
cmake -S . -B build
cmake --build build -j
ctest --test-dir build            # parser unit tests, no network needed
./build/singeeichetv              # or: ./build/singeeichetv <videoId> / --fullscreen
cd build && cpack -G DEB          # optional: a .deb package
```

`qt6-image-formats-plugins` lets the app show DeArrow's WebP thumbnails. Stream URLs are decoded in-process
(the `n` parameter is solved by the yt-dlp/ejs solver inside QuickJS). Signed out, YouTube serves only the first
megabytes of some streams, so playback then falls back to mpv's yt-dlp hook, which needs a **current** yt-dlp (the
Debian/Ubuntu package is too old). The `.deb` takes care of it: when it is installed it checks for a yt-dlp from
2026 or later and otherwise downloads the official standalone build from the yt-dlp releases (verified against the
published SHA2-256SUMS) to `/usr/local/bin/yt-dlp`. Update it later with `sudo yt-dlp -U`.

## Build on Windows

Requirements: Visual Studio 2022 Build Tools, Ninja, Qt 6.5+ (MSVC), an `mpv-dev` archive (libmpv) and a
[quickjs-ng](https://github.com/quickjs-ng/quickjs) build. Set `QT_ROOT`, `MPV_ROOT`, `QUICKJS_ROOT` and run
`scripts\build-windows.bat`; then run `windeployqt --qmldir qml build-win\singeeichetv.exe` and put
`libmpv-2.dll` (and optionally `yt-dlp.exe`) next to the exe.

## Controls

| Where | Key | Action |
|---|---|---|
| Lists | arrows, Enter | move, open / play |
| Left edge of any page | Left | open the section menu |
| Any page | Esc / Back | one level up; at the top level exits per Settings → General → Exit |
| Video card | Menu or `C` | open the channel |
| Player | Left / Right | seek (step in Settings) |
| Player | Up / Down | show the player controls; with the panel shown, move between the button rows |
| Player | Enter / Space | pause, activate the selected button |
| Player | `F` | fullscreen |
| Player | Esc / Back | close the panel, then stop and return to the cards |

## Privacy and data

- Refresh tokens are stored in the user's settings file (`~/.config/Artic Fox Apps/SingeeIcheTV.conf` on Linux,
  mode 0600, plain text); "Sign out" removes them. Nothing is sent anywhere except to YouTube, SponsorBlock and
  DeArrow (`sponsor.ajay.app`).
- Debug aids: `SINGEEICHETV_DUMP_FEEDS=1` writes raw browse replies to `/tmp` (never the token),
  `SINGEEICHETV_MPV_LOG=<file>`, `SINGEEICHETV_NO_YTDL=1`, `SINGEEICHETV_HWDEC=no`.

## License

GPL-3.0-or-later, see [LICENSE](LICENSE). Third-party and ported material is listed in [NOTICE](NOTICE).
Contributions: see [CONTRIBUTING.md](CONTRIBUTING.md).
