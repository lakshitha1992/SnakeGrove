#ifndef GROVE_PIXEL_H
#define GROVE_PIXEL_H
#include "app.h"
typedef uint32_t Color;
extern Color screen[HEIGHT][WIDTH];
#define INK 0x10132c
#define MILK 0xfff7da
#define SKY 0xb3c5ee
#define GOLD 0xffd361
#define GREEN 0xb6f35d
#define MINT 0x71e3b2
#define CORAL 0xff8086
#define PANEL 0x242442
#define DIM 0x7e85ad

static inline void dot(int x, int y, Color c) {
    if ((unsigned)x < WIDTH && (unsigned)y < HEIGHT)
        screen[y][x] = c;
}
static inline int small(int a, int b) {
    return a < b ? a : b;
}
static inline int large(int a, int b) {
    return a > b ? a : b;
}
Color blend(Color a, Color b, int t);
void box(int x, int y, int w, int h, Color c);
void cut(int x, int y, int w, int h, int radius, Color c);
void oval(int x, int y, int rx, int ry, Color c);
void fade(int x, int y, int w, int h, Color c, int t);
void sparkle(int x, int y, int r, Color color);
int width(const char *s, int size);
void printAt(int x, int y, const char *s, int size, Color c);
void center(int x, int y, const char *s, int size, Color c);
void wordmark(void);
void mascot(int x, int y, int scale);
void landscape(void);
void background(unsigned age);
void apple(int x, int y, bool golden);
void crown(int x, int y);
void stoneTile(int x, int y);
void sprig(int x, int y, int side);
void drawBoard(const App *a);
void render(const App *a);
#endif
