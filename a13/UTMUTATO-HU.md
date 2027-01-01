# DottiOS a Galaxy A13-ra (SM-A135F), PC-vel

**Ez az image még soha nem futott valódi A13-on.** Emulátorban ellenőriztük, hogy az Android elindul vele, de az semmit nem mond a hívásról, a mobilnetről, a kameráról vagy az ujjlenyomatról.

Aki korábban hasonló rendszert tett erre a telefonra, [azt írta, hogy a hívás és a mobilnet nem ment](https://github.com/phhusson/treble_experimentations/wiki/Samsung-Galaxy-A13-(Exynos-850)). Ha nem megy a hívás, **a segélyhívás sem megy**. Legyen nálad másik működő telefon.

**Csak SM-A135F-re.** A137F-re, A13 5G-re és más modellre nem való.

## Mit veszítesz el biztosan

- A feloldás és a telepítés **mindent töröl** a telefonról.
- A **Samsung Knox végleg tönkremegy**: a Samsung Wallet, a Biztonságos mappa és a Samsung Pass a gyári rendszerrel sem működik többé.
- A banki appok és a Google Wallet általában nem fut feloldott telefonon. Google Play nincs benne.

## 0. Ami kell

| Fájl vagy eszköz | Honnan |
|---|---|
| Windowsos PC, jó USB-kábel, 60% fölötti töltöttség | |
| SD-kártya, legalább 16 GB | a mentéshez, mert a Format Data a belső tárat törli |
| Samsung USB-illesztő és Odin | |
| **Gyári szoftver** a te build-számodhoz és régiódhoz (BL, AP, CP, CSC) | például SamFw vagy Frija |
| TWRP az SM-A135F-hez, `.tar` | [twrp.me, Galaxy A13 4G Exynos](https://twrp.me/samsung/a13.html) |
| `vbmeta.tar` | te készíted, 2. rész |
| Platform-Tools (`adb`, `fastboot`) és a Google USB-illesztő | developer.android.com |
| `DottiOS-…-A13-system-32bit.img.xz` | [Releases](https://github.com/ceonandi/DottiOS/releases), a legújabb `a13-` kiadás |

**32 bites image kell** (`arm32_binder64`), mert a Samsung illesztőprogramjai ezen a modellen 32 bitesek. Ezt az sem cáfolja, ha a DottiOS 64-et ír a processzorra.

**Az `a13-0.6.9` kiadást ne használd.** Android 16-ra épül, ami 5.4-es kernelt kér, az A13 gyári kernele pedig 4.19-es.

## 1. Mentés, mielőtt bármihez nyúlsz

1. Másold PC-re a képeket, dokumentumokat, névjegyeket, üzeneteket. A kétlépcsős kódokat tedd át másik eszközre.
2. Tárcsázd: `*#06#`. Fényképezd le mindkét **IMEI-számot**.
3. Beállítások > A telefonról > Szoftverinformáció: fényképezd le az **Összeállítás számát** és az **Alapsáv verzióját**. A build-szám végétől számolt ötödik karakter a bootloader szintje (például `A135FXXU`**`E`**`EZF3`: E). Ennél alacsonyabb szintű gyári szoftver nem tehető fel.
4. Töltsd le a gyári szoftvert **pontosan ehhez a buildhez** vagy újabbhoz. Ez a visszaút, és ebből készül a `vbmeta.tar`. Amíg nincs a gépeden, ne kezdj neki.
5. Ellenőrizd az image SHA-256-ját PowerShellben: `Get-FileHash DottiOS-…-32bit.img -Algorithm SHA256`. Egyeznie kell a kiadás leírásában lévővel. Előtte csomagold ki az `.xz`-t 7-Zippel.

## 2. vbmeta.tar készítése

A telefon ettől engedi elindulni a nem Samsung által aláírt rendszert. Csak a **saját** gyári szoftvered AP fájljából készítsd.

**Egyszerűen:** töltsd le a [`vbmeta.html`](https://github.com/ceonandi/DottiOS/blob/main/a13/vbmeta.html) fájlt (Download raw file), nyisd meg böngészőben, válaszd ki az `AP_A135F….tar.md5` fájlt, és mentsd el a `vbmeta.tar`-t. Internet nem kell hozzá.

**Kézzel:** az AP fájlból vedd ki a `vbmeta.img.lz4`-et, bontsd ki (`lz4 -d vbmeta.img.lz4 vbmeta.img`), hexaszerkesztőben a **123. bájtot** (nullától számolva, hexában `7B`) írd `03`-ra, majd: `tar --format=ustar -cf vbmeta.tar vbmeta.img`.

## 3. Feloldás

1. Koppints hétszer az Összeállítás számára, majd Fejlesztői beállítások > **OEM feloldás** be. Ha nincs ott, a telefon legyen pár napig interneten.
2. Kapcsold ki. Tartsd nyomva a hangerő fel és le gombot, és dugd be a PC-be kötött kábelt.
3. Tartsd nyomva a hangerő felt, és hagyd jóvá. **A telefon kitörli magát.**
4. Indítsd el fiók nélkül, csatlakozz Wi-Fi-re, és nézd meg, hogy az OEM feloldás szürke és be van kapcsolva.

## 4. TWRP

1. Újra letöltési mód: kikapcsolva hangerő fel + le, kábel be, majd hangerő fel egyszer.
2. Odin > Options: az **Auto Reboot legyen kikapcsolva**.
3. **AP**: a TWRP `.tar`. **USERDATA**: a `vbmeta.tar`. A **BL, CP és CSC maradjon üresen**.
4. Start. Várd meg a zöld **PASS** feliratot.
5. **Rögtön recovery:** kábel bedugva, hangerő le + bekapcsoló, amíg elsötétül, majd azonnal hangerő fel + bekapcsoló, amíg a TWRP meg nem jelenik. Ha közben a Samsung rendszere indul el, visszaírja a saját recoveryjét, és a 4. részt elölről kell kezdeni.

## 5. EFS-mentés: itt dől el, hogy folytathatod-e

1. TWRP > **Backup** > Select Storage: **Micro SD card**.
2. Jelöld be: **EFS**, **CPEFS** (vagy Modem EFS), **Boot**, **Super**. Mást nem kell.
3. Húzd el a csúszkát, és várd meg a sikeres befejezést, piros hibasor nélkül.
4. Másold át a `TWRP/BACKUPS` mappát a PC-re, és egy második helyre is. Nézd meg, hogy az EFS-fájlok nem 0 bájtosak.

> **Ha az EFS mentése hibát ad, 0 bájtos, vagy nincs a listában: ÁLLJ MEG.** Ne menj tovább. Ebben van az IMEI, és pótolni nem lehet. Ilyenkor Reboot > Recovery, próbáld újra. Ha másodszorra sem megy, tedd vissza a gyári rendszert (8. rész).

## 6. Telepítés

1. TWRP > **Wipe > Format Data**, írd be: `yes`.
2. TWRP > **Reboot > Fastboot**. Egy „fastbootd” képernyőnek kell megjelennie. Ez **nem** a letöltési mód.
3. PC-n, a Platform-Tools mappában nyiss PowerShellt:

   ```
   .\fastboot devices
   .\fastboot getvar is-userspace
   ```

   Az elsőnek ki kell írnia a telefont, a másodiknak ezt: `is-userspace: yes`. **Ha nem `yes`, állj meg**, és indítsd újra a TWRP-ből a Fastbootot. Ha a telefon nem látszik: Eszközkezelő > a telefon > illesztőprogram > „Android Bootloader Interface”.
4. Írd fel a rendszert:

   ```
   .\fastboot flash system DottiOS-…-A13-system-32bit.img
   ```

5. **Csak akkor**, ha ezt írja: `Not enough space to resize partition`:

   ```
   .\fastboot delete-logical-partition product
   .\fastboot flash system DottiOS-…-A13-system-32bit.img
   ```

   Ez a Samsung egyik mellékrészét törli a rendszerterületről. A gyári szoftver visszarakja. Más hibánál ne add ki.
6. `.\fastboot reboot`. Az első indulás 10 percig is tarthat.

Mást ne flashelj. A bootloaderhez, a modemhez és az EFS-hez ez az útmutató sehol nem nyúl, az EFS-t csak olvassa.

### Ha már fent van egy régebbi DottiOS

- **Elég az APK:** a telefonon töltsd le a legújabb `DottiOS.apk`-t, és telepítsd a meglévőre. A jegyzetek és a beállítások megmaradnak.
- **Új image** csak akkor kell, ha maga az Android-rész is változott: TWRP > Reboot > Fastboot, majd a 6. rész 4. lépése, **Format Data nélkül**.

Mindkettőt emulátorban próbáltuk ki, valódi A13-on nem.

## 7. Ha nem indul el

Ebben a sorrendben:

1. **15 percnél tovább áll vagy újraindul:** hangerő le + bekapcsoló 10 másodpercig, majd azonnal hangerő fel + bekapcsoló a TWRP-hez. Wipe > **Format Data** újra, Reboot > System.
2. **Még mindig nem:** TWRP > Advanced > Terminal, és írd be: `multidisabler`, majd még egyszer. Ez a Samsung titkosítását és visszaírását kapcsolja ki. Ha a TWRP-d nem ismeri a parancsot, a külön multidisabler zip kell. Utána **Format Data** és Reboot > System. Egyes felhasználók szerint egyes újabb Android-verziókon épp ez okozott hibát, ezért csak most próbáld.
3. **Mentsd el a naplót**, mielőtt visszaállsz. TWRP-ben, kábellel a PC-n:

   ```
   .\adb shell "cat /proc/last_kmsg > /external_sd/last_kmsg.txt; cat /sys/fs/pstore/* > /external_sd/pstore.txt; dmesg > /external_sd/dmesg.txt"
   .\adb pull /external_sd/last_kmsg.txt
   .\adb pull /external_sd/pstore.txt
   .\adb pull /tmp/recovery.log
   ```

   Ha valamelyik fájl nincs meg, az nem baj. Ha az indítóképig eljut, indulás közben `.\adb logcat -d > logcat.txt` is sokat segít.
4. Tedd vissza a gyári rendszert, és küldd el a naplókat.

| Mit látsz | Mit tegyél |
|---|---|
| Mindig a letöltési módba indul, „vbmeta” vagy „verification” hibával | A `vbmeta.tar` hiányzik, vagy nem ehhez a buildhez való. 2. és 4. rész újra |
| Mindig a TWRP indul | Format Data, majd Reboot > System |
| Elindul, de nincs hálózat | Nézd meg az IMEI-t: `*#06#`. Ha megvan, a rendszer hibája, gyári rendszerrel helyreáll. Ha üres: gyári rendszer vissza, utána nézd meg újra |
| A gyári rendszerrel is üres az IMEI | TWRP > Restore > **csak EFS és CPEFS**, kizárólag az ugyanerről a telefonról készült mentésből |

## 8. Vissza a Samsung rendszerére

1. Kikapcsolva hangerő fel + le, kábel be, hangerő fel egyszer.
2. Odin, minden mező **ugyanabból** a gyári csomagból: **BL**, **AP**, **CP**, és a **CSC** mezőbe a `CSC_…` fájl (ez töröl) és nem a `HOME_CSC_…`. A USERDATA maradjon üresen. Az Auto Reboot most legyen bekapcsolva.
3. Start, PASS, és az első indulás pár perc.
4. Ellenőrizd az IMEI-t (`*#06#`), egy hívást és a mobilnetet.

**A bootloadert csak akkor zárd vissza, ha a teljes gyári rendszer már hibátlanul elindult.** Módosított rendszerrel visszazárva a telefon nem indul el. A Knox a visszaállás után sem jön vissza.

A bootloader szintje nem csökkenthető: `E` szintről csak `E` vagy magasabb szintű gyári szoftver tehető fel.
