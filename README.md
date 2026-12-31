# DottiOS

A small everyday touch system with its own look: bold flat circles on deep teal. Every pixel is drawn by its own code, in C, without a graphics library.

The same source runs in three places:

| Where | What it is | State |
|---|---|---|
| **Android app** (`android/`) | DottiOS as an app, with your real files and photos. Can also be the home screen | 0.4 preview |
| Browser (`web/`) | A preview without access to your storage | Works |
| Samsung Galaxy A13, SM-A135F (`devices/`) | DottiOS flashed to the recovery partition | Never tested on a real phone |

## Install the Android app

1. On your phone, open [the newest release](https://github.com/ceonandi/DottiOS/releases/latest) and tap **DottiOS.apk**.
2. Open the download. If Android asks, allow your browser to install apps, then tap **Install**.
3. Open DottiOS, finish the welcome screens and tap **Allow access**.

Needs Android 11 or newer. A newer APK installs over the old one and keeps your notes, files and settings.

## Your files

- DottiOS never sends your files anywhere. The internet is only used by DottiSearch, for the pages you open.
- Photos and files are only read, unless you copy, move, rename, edit or delete them yourself.
- Deleting always asks first and moves the file to `DottiOS/Trash` on the same storage. From there you can put it back.
- A copied or saved file only gets its final name once it is complete, and nothing is replaced.

## How it is built

`.github/workflows/android.yml` runs after every change: it builds the APK, starts it in an Android emulator with made-up photos, checks that it works, and publishes it under Releases. The signing key is in the repository secret `DOTTI_KEY` and is never in the code. The emulator's screenshots and logs are on the branch `test-results`.

| Path | What |
|---|---|
| `src/gfx.c`, `core.c`, `fs.c`, `look.c`, `shell.c`, `settings.c`, `setup.c`, `apps*.c` | The system and its apps |
| `src/android.c`, `src/host.c`, `android/` | The Android app |
| `src/web.c`, `web/index.html` | The browser version: `sh build.sh` |
| `src/linux.c`, `build-phone.sh`, `build-a13-image.sh` | The A13 image |
| `src/kernel.c`, `build-image.sh` | The PC image |
| `tools/apptest/run.sh` | Tests the app's native half on a computer |

## DottiSearch and NetSurf

In the Android app, DottiSearch shows pages with [NetSurf](https://www.netsurf-browser.org/), a small browser engine in C. Its full source, with the few changes marked, is in `netsurf/`, and DottiOS's own front end for it is in `netsurf/dotti/`. Android makes the connections and checks the certificates. NetSurf runs without JavaScript here, so pages that need it can be opened in another browser.

## Licence

NetSurf is under the GNU General Public License, version 2. The Android app contains NetSurf, so the app as a whole is distributed under the same licence: see [LICENSE](LICENSE). NetSurf's libraries are under the MIT licence.

## Credits

NetSurf and its libraries: Copyright The NetSurf Browser Project and contributors. 
Fonts: Poppins, Anonymous Pro, Lora, Roboto and Comic Relief (SIL Open Font License). Pictures: stb_image and stb_image_write by Sean Barrett (public domain). Map: Natural Earth (public domain). Not affiliated with Google or Samsung.
