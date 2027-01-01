# DottiOS 0.6 terv

Megjelenés: 2027. január 20. A 0.5-re épül; a kinézet, a nevek, a fájlok és a beállítások megmaradnak.

**Állapot:** ✅ kész és az asztali tesztben fut · 🟡 félkész (mellette, hogy mi hiányzik) · ⬜ hiányzik.
„Kész” nem azt jelenti, hogy valódi A13-on futott. Azt külön írom, ha megtörtént.
**Hol:** App = az Android-appban · Image = csak a flashelt A13-on lehetséges · Mindkettő.

Összehasonlítási alap: a One UI 8.5 és a One UI 9 (Android 17) Samsung-féle változáslistája, 2027. január 1-jei állapot. Az A13 (SM-A135F) a One UI 6.1-nél megállt.

## A. GPU-s rajzolás és Liquid Glass

| Funkció | Hol | Állapot |
|---|---|---|
| OpenGL ES 3.0 rajzolás C-ből, tartalékként a régi rajzolás | Mindkettő | ✅ |
| Lencse: SDF-alak, Snell-törés (1,5), színbontás, peremfény | Mindkettő | ✅ |
| Olvasható szöveg minden háttéren (a színezés képpontonként nő) | Mindkettő | ✅ |
| Egymáshoz érő üvegek összefolynak | Mindkettő | ✅ |
| Húzásra nyúlik, visszarugózik | Mindkettő | ✅ |
| Csillogás a telefon döntésére | Mindkettő | 🟡 megírva, valódi telefonon nem próbálva |
| Dokk, gyorsbeállítások, értesítések, mappák, menük, lapok, billentyűzet háttere, widgetek | Mindkettő | ✅ |
| Zárolási óra üvegből | Mindkettő | ✅ |
| Kapcsolók és csúszkák gombja (érintésre üveg) | Mindkettő | ✅ |
| Appok alsó sávja üvegből | Mindkettő | ⬜ |
| Üveg ikonok (Beállítások > Ikonok) | Mindkettő | 🟡 a DottiOS saját appjainál; az Android-appok képe marad |
| Ki / Matt / Liquid Glass, 6 csúszka, élő előnézet, Átlátszóság csökkentése | Mindkettő | ✅ |
| Képidő mérése, lassúnál automatikus minőségcsökkentés | Mindkettő | ✅ a 60 képkocka/mp az A13-on még nincs megmérve |
| Képernyőképen is üveg látszik | Mindkettő | ✅ |

## B. Főképernyő és zárolási képernyő

| Funkció | Hol | Állapot |
|---|---|---|
| Dokk: 2 sor / 1 sor / Ki / Lebegő; app nem vész el | Mindkettő | ✅ |
| Dokk: ikonszám, átlátszóság, sarkok, nevek | Mindkettő | ✅ |
| Óra átméretezése sarokfogóval, fél képernyőig, állandó vonalvastagság | Mindkettő | ✅ |
| Óra: tömör/üveg, 4 vastagság, szín, függőleges hely | Mindkettő | ✅ |
| Az értesítések kitérnek az óra elől | Mindkettő | ✅ |
| Óra betűtípusa | Mindkettő | ⬜ |
| Widgetek a zárolási képernyőn | Mindkettő | ⬜ |
| Több zárolási képernyő | Mindkettő | ⬜ |
| Mélységhatás (a kép eleme az óra előtt) | Mindkettő | ⬜ |
| Ujjlenyomat azonnal a képernyő bekapcsolásakor, gomb nélkül | Mindkettő | ✅ emulátorban az Android valódi ujjlenyomat-kezelőjével |
| 5 rossz ujj vagy újraindítás után PIN | Mindkettő | ✅ |
| Segélyhívás gomb a PIN-lapon | Mindkettő | ✅ a telefon saját tárcsázóját nyitja 112-vel |
| Az Android saját zárolása helyett a DottiOS-é | Image | ⬜ saját Android-építés kell |
| Oldalak hozzáadása, törlése, sorrendje, elrejtése | Mindkettő | 🟡 a sorrend kész; elrejtés nincs |
| Több ikon mozgatása egyszerre | Mindkettő | ⬜ |
| Nagy mappák, widgetcsomagok | Mindkettő | ⬜ |
| Elrendezés zárolása | Mindkettő | ✅ |
| Szabad ikonelhelyezés | Mindkettő | 🟡 rácson szabad, rácson kívül nem |
| Rejtett appok | Mindkettő | 🟡 a DottiStore-ban már van elrejtés |

## C. Emojik (Dottimoji)

| Funkció | Hol | Állapot |
|---|---|---|
| A feltöltött készlet ellenőrzése: 1000 SVG, 0 hibás, 0 hiányzó, 0 ismétlődő | — | ✅ |
| Megjelenés mindenhol a DottiOS-ban (a hiányzó 906 a telefon készletéből) | Mindkettő | ✅ |
| Emojioldal: kategóriák, keresés magyarul, angolul, németül, legutóbbiak, kedvencek | Mindkettő | ✅ |
| Ikonként (DottiOS-appoknál), háttérmintaként, mappajelként | Mindkettő | ✅ |

## D. One UI-funkciók

| Funkció | Hol | Állapot |
|---|---|---|
| Always On Display | Image | ⬜ az appban a képernyő kikapcsol, ott nem lehetséges |
| Élő sáv a zárolási képernyőn: zene, időzítő, stopper | Mindkettő | 🟡 más appok élő értesítései hiányoznak |
| Élpanel a 8 legtöbbet használt appal | Mindkettő | ✅ alapból ki, Beállítások > Főképernyő |
| Egykezes mód | Mindkettő | ⬜ |
| Osztott képernyő | Mindkettő | 🟡 DottiOS-appokkal megy; app-pár mentése hiányzik |
| Lebegő ablakok | Mindkettő | ⬜ |
| Képernyőfelvétel | Mindkettő | ⬜ |
| Görgetős képernyőkép szerkesztővel | Mindkettő | ⬜ |
| Módok és rutinok | Mindkettő | ⬜ |
| Gyorskapcsolók | Mindkettő | 🟡 sorrend megy; átméretezés, külön/közös panel, appankénti hangerő nem |
| Értesítések: válasz, törlés | Mindkettő | ✅ |
| Értesítések: csoport, szundi, előzmény, buborék | Mindkettő | ⬜ |
| Eszközkarbantartás | Mindkettő | 🟡 akku és tárhely van |
| Appzár | Mindkettő | ✅ |
| Biztonsági mappa titkosítással | Mindkettő | ⬜ |
| Engedélynapló, elveszett telefon mód | Mindkettő | ⬜ |
| Digitális jóllét | Mindkettő | 🟡 használati idő van, korlát nincs |
| Képszerkesztés, lomtár | Mindkettő | ✅ |
| Kollázs, videóvágás, OCR, rejtett albumok | Mindkettő | ⬜ |
| Kamera: fotó, videó, QR | Mindkettő | ✅ |
| Kamera: portré, éjszaka, pro, panoráma, időzítő | Mindkettő | ⬜ |
| Billentyűzet: javaslatok | Mindkettő | ✅ |
| Billentyűzet: javítás, csúsztatás, vágólap, témák, egykezes | Mindkettő | ⬜ |
| Hívásszűrés, gyors válaszok, időzített üzenet | Mindkettő | ⬜ |
| Wi-Fi, Bluetooth, hotspot, megosztás, vetítés, nyomtatás, VPN, két SIM | Mindkettő | 🟡 az Android lapjait nyitja |
| Játékmód, gyerekmód, duál app | Mindkettő | ⬜ |
| Világóra, időjárás-riasztás, felvétel leirata | Mindkettő | ⬜ |
| Kisegítő: képernyőolvasó-támogatás, kontraszt, szövegméret | Mindkettő | ✅ |
| Kisegítő: nagyító, felirat, színszűrő, nagy kurzor | Mindkettő | ⬜ |
| Mentés, visszaállítás, frissítés az appban | Mindkettő | 🟡 megvan, telefonon nincs tesztelve |

A Samsung zárt szolgáltatásait (Bixby, Galaxy AI, Samsung Pay, Knox, SmartThings) nem utánozzuk: saját szerverük és szerződésük van.

## E. Testreszabás

| Funkció | Hol | Állapot |
|---|---|---|
| Témák mentése, megosztása, betöltése | Mindkettő | 🟡 mentve az üveggel, dokkal, órával; a megosztott fájlban ezek még nincsenek |
| Időzített téma, animáció és emoji a témában | Mindkettő | ⬜ |
| Színek háttérképből vagy kézzel | Mindkettő | ✅ |
| Saját betűtípus, Android-ikoncsomag | Mindkettő | ⬜ |
| Élő, videós, napi háttérkép | Mindkettő | ⬜ |
| Állapotsor, hangerőpanel, töltés- és ujjlenyomat-animáció, indítókép | Mindkettő | ⬜ |
| Gesztusok | Mindkettő | 🟡 dupla koppintásra zárol; élhúzás, hátkoppintás nincs |
| Visszavonás, részenkénti visszaállítás | Mindkettő | ✅ |
| Keresés a beállításokban | Mindkettő | ⬜ |

## F. A13-image

| Teendő | Állapot |
|---|---|
| 32 vagy 64 bit | 🟡 a telefon 64-et írt. Az image-et ehhez kell választani, de a Samsung-rendszer bitszámát a Beállítások lap teljes utolsó sora dönti el |
| Pontos build-szám a visszaállításhoz | ⬜ a tulajdonostól kell |
| Frissebb alap | 🟡 találat: a TrebleDroid utolsó hivatalos kiadása Android 16, 2025. június (van arm32_binder64); ez 5.4-es kernelt kér, az A13-é 4.19, ezért az image Android 15-re épül. Nem hivatalos LineageOS 23.2 arm32/binder64 van 2026. júniusi javítással. Egyik sincs A13-on kipróbálva |
| Saját Android-építés a valódi zároláshoz és állapotsorhoz | ⬜ |
| Magyar PC-s útmutató, EFS-mentéssel: `a13/UTMUTATO-HU.md` | ✅ megírva, telefonon senki nem járta végig |

A bootloaderhez, az EFS-hez és a modemhez nem nyúlunk. Az A21s image-e soha nem kerül az A13-ra.

## G. Tesztek

| Teszt | Állapot |
|---|---|
| Dokk mind a 4 móddal oda-vissza, app nem vész el | ✅ asztali |
| Óra legkisebb/legnagyobb, 3 nyelv | ✅ asztali |
| Ujjlenyomat: jó, rossz, 5 rossz, PIN | ✅ asztali (a szenzor szimulálva) |
| Ujjlenyomat az Android saját kezelőjével: jó ujj, rossz ujj, 5 rossz, PIN | ✅ emulátor |
| Fénytörés képponton mérve (29 képpont), olvashatóság: 9,1 világos, 5,1 sötét üvegen | ✅ asztali |
| 0.5.15 telepítve, jegyzet írva, 0.6 rátelepítve: megmaradt | ✅ emulátor |
