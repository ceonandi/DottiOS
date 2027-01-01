# DottiOS 0.7

State: **E** tested in an Android emulator, **D** tested with the desktop test, **–** not done, **?** cannot be tested without the phone.

| What | State |
|---|---|
| New design: icons, 8 wallpapers, Inter font, lists, switches, sliders, sheets, menus, keyboard | E, D |
| Icon styles: light, dark, paper, tinted, pastel, glow, and glass icons | D |
| Home: widgets, folders, pages, search, four docks, editing by holding an empty place | E, D |
| Lock screen: resizable clock, 5 styles, 5 fonts, colours, glass, widgets, grouped notifications, live bar, two quick buttons | E, D |
| Control centre: move, resize, add, remove | E, D |
| Notification centre: groups, answer, clear | E, D |
| Liquid Glass: refraction, blur, edge light, tilt, sliders, falls back by itself on a slow chip | D; the speed on a Mali-G52 is ? |
| Motion: springs that can be caught halfway, reduced motion | D |
| Emoji: 1,906, search in three languages, categories, recents, favourites | E, D |
| Version written in one place | E |
| Calls: Hold only when the network allows it, three languages, buttons in the notification, a green pill at the top that leads back to the call | E with an emulated call; real calls ? |
| Proximity sensor during calls | ? The emulator only has a speaker for calls, so it never came into play |
| Brightness: DottiOS alone, or the whole phone once Android's permission is given | E |
| Screenshots as full-size pictures in the phone's Screenshots folder | E, D |
| Split screen and recent apps | D, with real touches |
| Large and huge letters, in three languages | D |
| Alarms: closed app, screen off, battery saver, after a restart, three languages | E |
| Backups: no PIN, checked before restoring, old data comes back when something fails, "This phone" choices included | E, D |
| One lock screen after the screen was off | E |
| Android 14 and 16, 32-bit ARM app on Android 11 | E |
| Mobile data, Bluetooth and Wi-Fi switches | They open Android's own panel: Android does not let apps flip them |
| Battery saver switch | The same |
| Receiving SMS as the default app | – on purpose: the phone's own app stays in charge |
| Anything on a real A13 | ? |

Repairs besides these: a file name could be read after it was overwritten (`fs_uniqn`); the alarm receiver could be called by other apps; music went on aloud when headphones were pulled out and did not resume after a call; the lists of notifications and shared files grew without end; a cancelled widget left a number behind; "Done" at the top of the screen was taken for a swipe; a shared text or a dialled number opened DottiOS past its PIN; a tap at the very bottom closed the app; "back" in split screen closed both halves; the brightness slider only darkened the picture; screenshots stayed inside DottiOS at half size. A random test with memory checkers pressed about 18,000 times; it found one number overflow, which is fixed.
