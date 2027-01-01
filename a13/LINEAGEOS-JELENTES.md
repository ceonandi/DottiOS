# Jobb alap lenne-e a LineageOS-fa az A13-hoz? (2027. január 1.)

Csak vizsgálat. Ebből nem készült image, és a mostani kiadás nem ebből épül.

**Amit néztem:** `s5e3830-dev/android_device_samsung_a13` (LineageOS 24 készülékfa, SM-A135F), a közös `android_device_samsung_s5e3830-common`, a `proprietary_vendor_samsung_a13` és a `langsdorffkernel-a13` (5.10-es kernel).

## Röviden

Ígéretes, de ma még nem ajánlom alapnak. Az igazi nyereség a 64 bit és az új kernel lenne. Cserébe a gyári vendort és kernelt is lecserélné, és a leírás sehol nem mondja meg, mi működik rajta valódi A13-on.

| | Mostani: AOSP 15, 32 bit | LineageOS-fa |
|---|---|---|
| Mi cserélődik | Csak a `system` partíció | `system`, `vendor`, `boot` (kernel) és társaik |
| Kernel | Gyári, 4.19 | 5.10, közösségi |
| 64 bit | Nem | Igen |
| Android-verzió | 15-ig (a 16 már 5.4-es kernelt kér) | Újabb is lehet |
| Hívás | Bizonytalan | Külön RIL-illesztés van benne, eredmény nincs leírva |
| VoLTE | Valószínűleg nem megy | Valószínűleg nem megy: a Samsung megoldása nem működik AOSP-n |
| Ujjlenyomat | Bizonytalan | Külön 64 bites fájlok vannak hozzá (egy másik Samsungból), eredmény nincs leírva |
| Visszaút | Gyári firmware Odinnal | Ugyanaz, de több partíció változik, ezért több a hibalehetőség |

## Kockázat

- Több partíciót ír, köztük a kernelt. Hibás kernelnél a telefon el sem indul, amíg Odinnal vissza nem állítod.
- A modem és az EFS itt sem nyúlható. Ha egy telepítő ezekhez nyúlna, nem szabad használni.
- A fa nagyon friss és változik; csillaga, külső visszajelzése nincs.
- A segélyhívást minden ilyen rendszeren külön ki kell próbálni szolgáltatóval, mielőtt fő telefon lenne.

## Munka

Körülbelül 250–300 GB tárhely, 32 GB memória és egy build több óra egy erős gépen. A GitHub ingyenes gépén nem fér el. Utána: DottiOS beépítése (ez a kisebb rész), majd hívás, adat, ujjlenyomat, kamera és alvás kipróbálása valódi telefonon, több körben.

## Javaslat

1. Előbb próbáld ki a mostani 32 bites image-et: az csak a `system`-et cseréli.
2. Ha a hívás vagy az ujjlenyomat azon nem megy, kérdezd meg a fa készítőit, mi működik az A135F-en.
3. Csak akkor építsünk rá, ha valódi A135F-en igazolt hívás és segélyhívás van.
