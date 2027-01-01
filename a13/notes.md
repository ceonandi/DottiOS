**Not tested on a real Galaxy A13.** Read [the guide](https://github.com/ceonandi/DottiOS/blob/main/a13/UTMUTATO-HU.md) before you do anything with this file.

DottiOS as the home screen and part of the system of open-source Android 15 (TrebleDroid's AOSP image). Only for the SM-A135F with the Exynos 850 chip. Unlocking the phone erases it and breaks Samsung Knox for good.

32-bit only (arm32_binder64), because Samsung's drivers on the SM-A135F are 32-bit. **Do not use a13-0.6.9 or a13-0.6.7**: 0.6.9 is made from Android 16, whose network loader asks for a newer kernel than the A13 has.
