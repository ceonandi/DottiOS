/* Samsung Galaxy A13, SM-A135F (Exynos 850). Everything here is specific to this phone:
   a new phone needs its own copy of this file and of samsung-a13.json, nothing else.
   Values come from the public TWRP device tree and the stock 4.19 kernel configuration. */
#define DEV_NAME "Galaxy A13"
#define DEV_RENDER_W 720                     /* drawn at 720 wide, shown at 1080 */
#define DEV_SLOW_W 540                       /* used instead when 720 turns out too slow */
#define DEV_BACKLIGHT "/sys/class/backlight/panel/brightness"
#define DEV_BACKLIGHT_MAX 400                /* the driver accepts more, but TWRP stops here */
#define DEV_BATTERY "/sys/class/power_supply/battery/"
#define DEV_TOUCH_ON "/sys/class/sec/tsp/input/enabled"   /* the touch layer lives inside the panel and may need waking */
#define DEV_TORCH "/sys/devices/virtual/camera/flash/rear_flash"
#define DEV_KEY_POWER 116
#define DEV_KEY_UP 115
#define DEV_KEY_DOWN 114
