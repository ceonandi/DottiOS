#pragma once
/* What the core hands to the graphics chip: the layers it painted and where glass lies between them. Pixels are 0xAARRGGBB, rows from the top. */
#define GLAY 4
#define GMAX 48
typedef struct { float x,y,w,h,r,al; int light,lv,ns; const float *seg; float sx,sy,sk; int c[4]; } GGlass;          /* in pixels. light: the words on it are light. ns strokes instead of a rectangle; c: only inside this */
typedef struct { int n,w,h; const unsigned *px[GLAY]; int ng; GGlass g[GMAX]; int nr; const int *rc; float bright; int warm; float set[8]; int mode,off; } GFrame;      /* n layers; glass with lv k lies under layer k. set: clear refraction blur tint shine motion */
