/* stage B placeholder for the new apps */
static void apps_tick(void){} static void apps_init(void){} static void app_reset(int a){ (void)a; }
static void app_left(int a){ if(a==A_PAINT) paint_keep(); }
static void (*AFN[NAPP])(void)={app_clock,app_calc,app_snake,app_beats,app_notes,app_cal,app_paint,app_set};
