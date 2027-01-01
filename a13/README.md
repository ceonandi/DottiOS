# DottiOS on a Galaxy A13 (SM-A135F)

Magyarul, EFS-mentéssel: [UTMUTATO-HU.md](UTMUTATO-HU.md)

**This image has never run on a real Galaxy A13.** The build checks that the file system is sound, and an emulator checks that Android accepts DottiOS as part of the system. Neither can say anything about touch, Wi-Fi, calls or the camera on the phone.

## What it is

Open-source Android 15 (AOSP, built by [TrebleDroid](https://github.com/TrebleDroid/treble_experimentations)) with DottiOS inside it: as a system app, as the home screen, and with its own start animation. The apps, notifications, alarms and settings are the same as in the Android app. Samsung's own part of the phone, with the drivers, stays where it is.

It has no Google Play. Banking apps and Google Wallet usually refuse to work on an unlocked phone.

## Read this first

- Only for **SM-A135F** (Exynos 850). Not for the A137F, the A13 5G or any other model.
- Unlocking the bootloader **erases the phone**.
- It also breaks **Samsung Knox for good**: Samsung Wallet, Secure Folder and Samsung Pass never come back, also not with Samsung's own software.
- People who put this kind of image on this phone before [reported that calls and mobile data did not work](https://github.com/phhusson/treble_experimentations/wiki/Samsung-Galaxy-A13-(Exynos-850)). Do not use it as your only phone.
- DottiOS's image only goes into the *system* part. Never flash anything to the bootloader (BL), EFS or modem (CP) yourself.

## Which file

The **32-bit** one (`arm32_binder64`). Samsung's drivers on this phone are 32-bit, even though its processor is 64-bit. The phone's own kernel is 4.19, so the image is made from Android 15: Android 16 asks for 5.4.

## How to install, go back, and what to do when it does not start

The full and current steps are in the Hungarian guide: [UTMUTATO-HU.md](UTMUTATO-HU.md). In short: back up EFS first, patched `vbmeta.tar` from your own firmware in Odin's USERDATA field ([vbmeta.html](vbmeta.html) makes it), TWRP in AP, then `fastboot flash system` from TWRP's fastbootd. Never use TWRP's "Install Image > System Image" on this phone: the system lives inside the super partition.

## Going on from an older DottiOS

Install the newest `DottiOS.apk` over it, or flash the new system again *without* formatting the data. Both were tried in an emulator with Android 15: notes and settings stay. Neither was tried on a real A13.

## Licences

Android's parts keep their own licences (mostly Apache 2.0, some GPL). Their sources: [AOSP](https://source.android.com) and [TrebleDroid](https://github.com/TrebleDroid). `base.txt` next to every image says exactly which file it was made from. How DottiOS is put in: `a13/build.sh`.
