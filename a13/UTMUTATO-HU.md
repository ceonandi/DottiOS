# DottiOS a Galaxy A13-ra (SM-A135F), PC-vel

**Ez az image még soha nem futott valódi A13-on.** A fájlrendszert és az indulást ellenőriztük egy emulátorban, de az semmit nem mond az érintésről, a hívásról, a mobilnetről, a kameráról vagy az ujjlenyomatról.

Aki eddig hasonló rendszert tett erre a telefonra, [azt írta, hogy a hívás és a mobilnet nem ment](https://github.com/phhusson/treble_experimentations/wiki/Samsung-Galaxy-A13-(Exynos-850)). Ne az egyetlen telefonodon próbáld.

## Mit veszítesz el biztosan

- A feloldás **mindent töröl** a telefonról.
- A **Samsung Knox végleg tönkremegy**: a Samsung Wallet, a Biztonságos mappa és a Samsung Pass többé nem működik, a gyári rendszerrel sem.
- A banki appok és a Google Wallet általában nem fut feloldott telefonon.

## 1. Mentés, mielőtt bármihez nyúlsz

1. Másold át PC-re a képeket, videókat, dokumentumokat, névjegyeket, üzeneteket. A kétlépcsős kódokat (Authenticator) tedd át egy másik eszközre.
2. Tárcsázd: `*#06#`. Fényképezd le mindkét **IMEI-számot**.
3. Írd fel: Beállítások > A telefonról > Szoftverinformáció > **Összeállítás száma** (Build number), és az alapsáv verzióját. Az ötödik betű a végétől számolva a bootloader szintje. Ennél régebbi gyári rendszer nem tehető vissza.
4. Töltsd le a Samsung **pontosan ilyen vagy újabb** gyári rendszerét a te régiódhoz. Ez a visszaút. Amíg nincs a gépeden, ne kezdj neki.
5. A DottiOS-ban: Beállítások > Ez a telefon > Frissítések. Az utolsó sor mondja meg, hogy a 32 vagy a 64 bites fájl kell.

Az EFS (benne az IMEI) mentéséhez recovery kell, azért az a 3. rész első lépése. Addig az EFS-hez semmi nem nyúl.

## 2. Feloldás

1. Windowsos PC, a Samsung USB-illesztője, Odin, jó kábel, legalább 60% töltöttség.
2. Koppints hétszer az Összeállítás számára, majd Fejlesztői beállítások > **OEM feloldás** be. Ha nincs ott, legyen a telefon pár napig interneten.
3. Kapcsold ki. Tartsd nyomva a hangerő fel és le gombot, és dugd be a kábelt.
4. Tartsd nyomva a hangerő felt, és hagyd jóvá. **A telefon kitörli magát.**
5. Indítsd el fiók nélkül, csatlakozz Wi-Fi-re, és nézd meg, hogy az OEM feloldás szürke és be van kapcsolva.

## 3. Recovery, EFS-mentés, telepítés

1. Recovery: a [TWRP hivatalos oldala az A13 4G (Exynos) modellhez](https://twrp.me/samsung/a13.html). Mi nem próbáltuk; nézd meg, hogy a te Android-verziódhoz való-e.
2. Odinban az **AP** mezőbe tedd, az Auto Reboot legyen kikapcsolva. Utána rögtön a recoverybe indíts: hangerő fel + bekapcsoló, bedugott kábellel. A BL, CP és CSC mezőt hagyd üresen.
3. **Első dolog a TWRP-ben: Backup.** Jelöld be: **EFS**, Boot, Super, Data (ha olvasható). Mentsd SD-kártyára, majd másold PC-re **két helyre**. Ha az EFS nincs a listában, állj meg itt, és írd meg.
4. Wipe > Format Data > yes. Indítsd újra a recoveryt.
5. Csomagold ki a PC-n a neked való `DottiOS-…-system-….img.xz` fájlt (7-Zip), ellenőrizd a SHA-256-ot, és másold az SD-kártyára.
6. Install > Install Image > a fájl > **System Image**. Mást ne jelölj be: sem bootloadert, sem EFS-t, sem modemet.
7. Wipe Dalvik/Cache, Reboot System. Az első indulás 10 perc is lehet.

## 4. Ha baj van

| Mit látsz | Mit tegyél |
|---|---|
| 15 perce az indítóképen áll | Hangerő le + bekapcsoló 10 mp, TWRP, Format Data még egyszer |
| Mindig a recoverybe indul | Rossz bitszámú fájl. Próbáld a másikat |
| Mindig a letöltési módba indul | A vbmeta nem engedi. Tedd vissza a gyári rendszert |
| Nincs hálózat vagy eltűnt az IMEI | Ne flashelj semmit a modemre. Gyári rendszer vissza, aztán a TWRP-vel az EFS-mentés |

## 5. Vissza a Samsung rendszerére

Kikapcsolt telefonon hangerő fel + le, kábel be. Odinban a BL, AP, CP és CSC mezőbe ugyanabból a gyári csomagból. Ez is mindent töröl, és a Knoxon kívül mindent visszahoz.
