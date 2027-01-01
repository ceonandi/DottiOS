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

## 32-bit or 64-bit

There are two files. In DottiOS on your phone, open Settings, This phone, Updates: the last line says which one fits. Do this before unlocking. The guide linked above used the 32-bit kind on an SM-A135F, so if DottiOS says 64-bit, first make sure that the same line also says SM-A135F. The Android version on the phone must not be newer than 15.

## Before you start

1. Copy photos, contacts, messages and two-factor codes to another place.
2. Write down the build number (Settings, About phone, Software information).
3. Download **Samsung's own firmware for exactly that build or a newer one**, for your region. That is the way back. Samsung does not allow going back to an older one.
4. Charge to at least 60%. Use a Windows PC, Samsung's USB driver, Odin and a good cable.

## Unlock

1. Settings, About phone, Software information: tap Build number seven times.
2. Settings, Developer options: turn on OEM unlocking. If it is missing, stay connected to the internet for up to 7 days.
3. Turn the phone off. Hold Volume up and Volume down, and plug in the cable.
4. Hold Volume up for the unlock page and confirm. **The phone erases itself.**
5. Set it up without an account, connect to the internet and check that OEM unlocking is grey and on.

## Install

1. You need a TWRP recovery made for the SM-A135F and your Android version. TWRP is not part of DottiOS and is not in this repository. TWRP has an [official page for the A13 4G (Exynos)](https://twrp.me/samsung/a13.html); I have not tested it.
2. In Odin, flash the recovery (and the matching vbmeta) in the AP field, with Auto Reboot off. Then go straight into recovery: Volume up and Power, cable plugged in.
3. In TWRP: **Backup**, and copy the backup to an SD card or PC.
4. Wipe, Format Data, type yes. Reboot to recovery.
5. Unpack the right `DottiOS-0.5-A13-system-…bit.img.xz` on the PC (7-Zip) and copy the `.img` to the SD card. Check its SHA-256 against `sha256.txt`.
6. Install, Install Image, pick the file, choose **System Image**, swipe.
7. Many guides for this phone also flash Samsung's "multidisabler" so that the phone does not put its own software back.
8. Wipe Dalvik and Cache, then Reboot, System. The first start can take 10 minutes.

## Back to Samsung's software

Hold Volume up and Volume down with the phone off, plug in the cable, and flash Samsung's full firmware with Odin (BL, AP, CP and CSC from the same package). That erases the phone again and puts everything back except Knox.

## If it does not start

- Longer than 15 minutes on the start animation: hold Volume down and Power for 10 seconds, go back to TWRP, Format Data again.
- Still nothing: flash Samsung's firmware as above.

## Licences

Android's parts keep their own licences (mostly Apache 2.0, some GPL). Their sources: [AOSP](https://source.android.com) and [TrebleDroid](https://github.com/TrebleDroid). `base.txt` next to every image says exactly which file it was made from. How DottiOS is put in: `a13/build.sh`.
