# DottiOS

A small everyday touch system with its own look: soft smooth-cornered icons, folded light and real glass. Every pixel is drawn by its own code, in C, without a graphics library.

The same source runs in three places:

| Where | What it is | State |
|---|---|---|
| **Android app** (`android/`) | DottiOS as an app, with your real files and photos. Can also be the home screen | 0.7 |
| Browser (`web/`) | A preview without access to your storage | Works |
| Samsung Galaxy A13, SM-A135F ([`a13/`](a13/README.md)) | Open-source Android with DottiOS as its home and system app | Never tested on a real phone |


## New in 0.7

A new design in every app, with icons, wallpapers and signs drawn for DottiOS. A control centre whose tiles can be moved, resized, added and removed. Notifications in groups, a lock screen with widgets, several clock fonts and two quick buttons, and a home screen that is edited in place. 1,906 emoji, 1,002 of them drawn by Nandi. Call and alarm pages in English, Hungarian and German, the proximity sensor during calls, and backups that never hold your PIN. Done, open and untested: [PLAN-0.7.md](PLAN-0.7.md).

## New in 0.6

Liquid Glass drawn by the graphics chip (real refraction, three levels, six sliders), four kinds of dock, a lock screen clock that stretches, fingerprint unlock, Nandi's own Dottimoji in every text, an emoji page with search in three languages, an edge panel and a live bar on the lock screen. What is done and what is not: [PLAN-0.6.md](PLAN-0.6.md).

## Install the Android app

1. On your phone, open [the newest release](https://github.com/ceonandi/DottiOS/releases/latest) and tap **DottiOS.apk**.
2. Open the download. If Android asks, allow your browser to install apps, then tap **Install**.
3. Open DottiOS, finish the welcome screens and tap **Allow access**.

Needs Android 11 or newer. A newer APK installs over the old one and keeps your notes, files and settings.

## Your files

- DottiOS never sends your files anywhere. The internet is only used to look for updates (GitHub), for the weather (Open-Meteo) and for DottiStore (F-Droid), and only the words you type or a version number are sent. Web pages open in your own browser.
- Photos and files are only read, unless you copy, move, rename, edit or delete them yourself.
- Deleting always asks first and moves the file to `DottiOS/Trash` on the same storage. From there you can put it back.
- A copied or saved file only gets its final name once it is complete, and nothing is replaced.

## How it is built

`.github/workflows/android.yml` runs after every change: it builds the APK, starts it in an Android emulator with made-up photos, checks that it works, and publishes it under Releases. The signing key is in the repository secret `DOTTI_KEY` and is never in the code. It is tried on Android 14, on Android 16, and as a 32-bit app on Android 11. Screenshots and logs are on the branches `test-results`, `test-results-36` and `test-results-32`. The version is written in `src/version.h` and nowhere else.

| Path | What |
|---|---|
| `src/gfx.c`, `core.c`, `fs.c`, `look.c`, `shell.c`, `settings.c`, `setup.c`, `apps*.c` | The system and its apps |
| `src/android.c`, `src/host.c`, `android/` | The Android app |
| `src/web.c`, `web/index.html` | The browser version: `sh build.sh` |
| `a13/` | The A13 system image, its guide and its test |
| `src/linux.c`, `build-phone.sh`, `build-a13-image.sh` | The first A13 version, without Android. No longer continued |
| `src/kernel.c`, `build-image.sh` | The PC image |
| `tools/apptest/run.sh` | Tests the app's native half on a computer |

## What the app may ask for

Everything is asked when it is first used. Notifications of other apps, contacts, messages, the call list and the calendar are read on the phone, shown, and never stored or sent. DottiOS only becomes the phone app when you choose it, and emergency calls always go through the phone's own app. DottiMessages never becomes the default: your own messages app keeps receiving everything.

## Licence

GNU General Public License, version 2: see [LICENSE](LICENSE). Versions 0.4.10 and 0.4.11 contained the NetSurf browser engine; its source is in this repository's history at those versions.

## Credits

Fonts: Inter, Anonymous Pro, Lora, Roboto and Comic Relief (SIL Open Font License). Pictures: stb_image and stb_image_write by Sean Barrett (public domain). Map: Natural Earth (public domain). QR codes: ZXing (Apache License 2.0). Word lists: wordfreq by Robyn Speer (CC BY-SA 4.0). Weather: Open-Meteo.com (CC BY 4.0). Not affiliated with Google or Samsung.
