#include "pixel.h"
#include <math.h>
#include <string.h>

static void sprite(int x, int y, int n, const char *const *rows, int count, const Color *pal) {
    for (int j = 0; j < count; j++)
        for (int i = 0; rows[j][i]; i++) {
            int k = rows[j][i] - '0';
            if (k > 0)
                box(x + i * n, y + j * n, n, n, pal[k]);
        }
}
#define COUNT(a) ((int)(sizeof(a) / sizeof(*(a))))
void mascot(int x, int y, int n) {
    static const char *const rows[] = {
        "      11111111      ", "     14555555411    ", "    1455544444441   ", "    1544444114411   ",
        "   154444416144161  ", "   144444411144111  ", "   134477444444441  ", "   123444441111111  ",
        "    1234566666118818", " 1111334511111  1888", "1333333451       1 8", "134444345111111     ",
        " 112234445554441    ", "  111234444433341   ", " 1444433333222341   ", "13433322222222231   ",
        "1233333333333321    ", " 11111111111111     "};
    static const Color pal[] = {0,        INK,      0x21705c, 0x45b85d, 0x9ce744,
                                0xe7ff79, 0xfff6cb, 0xff8e85, 0xff5469};
    sprite(x, y, n, rows, COUNT(rows), pal);
}
void apple(int x, int y, bool gold) {
    static const char *const rows[] = {
        "        11 1 ", "      111771 ", "     161771  ", "  111161111  ", " 14444344441 ",
        "1455544444431", "1455444444431", "1444444444331", "1344444443331", "1334444433321",
        " 12333333321 ", "  122212221  ", "   111 111   "};
    static const Color red[] = {0, 0x3b1632, 0xa9214f, 0xe5324b, 0xff5b55, 0xffebbb, 0x965132, 0xb8ee4c};
    static const Color yellow[] = {0,        0x552438, 0xdf6a25, 0xffac32,
                                   0xffda40, 0xfffee2, 0x965132, 0xb8ee4c};
    sprite(x - 6, y - 6, 1, rows, COUNT(rows), gold ? yellow : red);
}
void crown(int x, int y) {
    static const char *const rows[] = {
        "      5      ", "5    545    5", "45   444   54", "3445444445443", " 34444244443 ",
        " 34442224443 ", "  344424443  ", "  333333333  ", "  555555555  ", "  333333333  "};
    static const Color pal[] = {0, INK, 0xe45653, 0xf18a30, GOLD, 0xffffac};
    sprite(x - 6, y - 5, 1, rows, COUNT(rows), pal);
}
void stoneTile(int x, int y) {
    static const char *const rows[] = {
        "   11111111   ", "  1555555551  ", " 155444444431 ", "15444414444331", "15433441144431",
        "15444444344331", "14444434443331", "14434344433321", "13444444332221", "13333333322221",
        " 122232222221 ", "  1222222221  ", "   11111111   "};
    static const Color pal[] = {0, 0x10192b, 0x383756, 0x585978, 0x82849c, 0xc2c5c3};
    sprite(x - 7, y - 6, 1, rows, COUNT(rows), pal);
}
static uint32_t randomSeed;
static int pick(int range) {
    randomSeed = randomSeed * 1664525u + 1013904223u;
    return (int)((randomSeed >> 8) % (unsigned)range);
}
static void pine(int x, int y, int h, Color c, Color light) {
    int s = large(1, h / 44);
    box(x - s, y - h, s * 2, h, c);
    for (int k = 0; k < 7; k++) {
        int d = h * (k + 1) / 10;
        int w = h * (k + 3) / 49;
        int y0 = y - h + h * k / 9;
        for (int j = 0; j <= h / 5; j++) {
            int r = large(1, j * w / (h / 5) + pick(3) - 1);
            box(x - r, y0 + j, r * 2 + 1, 1, c);
            if ((j % 3) == 0)
                box(x + (x < 320 ? r - 2 : -r), y0 + j, 2, 1, light);
        }
        box(x - w, y - h + d, w / 2 + 1, 2, c);
    }
}
static void flower(int x, int y, Color c) {
    box(x - 2, y - 1, 5, 3, c);
    box(x - 1, y - 2, 3, 5, c);
    box(x - 1, y - 1, 2, 2, GOLD);
    dot(x, y, MILK);
}
void sprig(int x, int y, int side) {
    for (int i = 0; i < 5; i++) {
        int xx = x + (i * 4) * side, yy = y + i * i / 3;
        oval(xx, yy, 4, 3, 0x153747);
        oval(xx, yy - 1, 3, 2, i % 2 ? 0x39b77d : 0x258f6e);
        box(xx - 1, yy - 3, 3, 1, i % 2 ? 0xb5e660 : 0x75d06d);
    }
    flower(x + 4 * side, y - 3, 0xff8591);
    flower(x + 11 * side, y, 0xffca4c);
}
static Color scenery[HEIGHT][WIDTH];
void landscape(void) {
    randomSeed = 956;
    /* Dusk washes from violet to peach over distant ridges. */
    for (int y = 0; y < HEIGHT; y++) {
        Color c = y < 58    ? blend(0x4e458e, 0xe47e9f, (y / 3 * 3) * 256 / 58)
                  : y < 106 ? blend(0xe47e9f, 0xffca85, (y - 58) / 3 * 3 * 256 / 48)
                            : blend(0x9972a4, 0x29294e, small(256, (y - 106) * 2));
        box(0, y, WIDTH, 1, c);
    }
    for (int i = 0; i < 105; i++) {
        int x = pick(WIDTH), y = pick(64);
        if (i % 11 == 0)
            sparkle(x, y, 1, 0xffcebb);
        else
            dot(x, y, blend(screen[y][x], MILK, 100 + pick(109)));
    }
    for (int i = 0; i < 31; i++) {
        int x = pick(WIDTH), y = 19 + pick(75), w = 16 + pick(77);
        Color c = blend(screen[y][x], 0xffafaa, 120 + pick(81));
        for (int j = 0; j < 6; j++) {
            int h = pick(5) + 1;
            cut(x + pick(w), y - h * 2, w / 3 + pick(w / 2), 2 * h, h, c);
        }
        box(x, y, w + 15, 2, 0xffa594);
    }
    for (int r = 50; r > 26; r--) {
        for (int y = 0; y < 109; y++)
            for (int x = 340; x < 445; x++) {
                int d = (x - 393) * (x - 393) + (y - 54) * (y - 54);
                if (d <= r * r && d > (r - 1) * (r - 1))
                    screen[y][x] = blend(screen[y][x], 0xffbd74, (51 - r) * 6);
            }
    }
    oval(393, 54, 27, 27, 0xffe4a0);
    for (int y = 28; y <= 78; y++)
        for (int x = 365; x <= 421; x++) {
            if ((x - 393) * (x - 393) + (y - 54) * (y - 54) <= 26 * 26)
                dot(x, y, blend(0xfff8cd, 0xffce74, (y - 28) * 5));
        }
    box(346, 55, 41, 2, 0xffb187);
    box(359, 59, 18, 1, 0xffb187);
    box(408, 44, 28, 2, 0xffb090);
    box(414, 41, 46, 1, 0xffb090);
    box(393, 65, 60, 2, 0xffab82);
    for (int k = 0; k < 3; k++) {
        int walk = 0;
        for (int x = 0; x < WIDTH; x++) {
            if (x % 3 == 0)
                walk = small(5, large(-5, walk + pick(3) - 1));
            int y = 74 + 34 * k + (int)(11 * sin(x * .035 + 2 * k) + 7 * cos(x * .071 + k)) + walk;
            if (x > 347 && x < 433 && !k)
                y += 10;
            Color c = (Color[]){0x805286, 0x4c437d, 0x303967}[k];
            box(x, y, 1, HEIGHT - y, c);
            if (k && pick(8) == 0)
                pine(x, y + 6, 15 + pick(23), c, c);
        }
    }
    for (int edge = 0; edge < 2; edge++)
        for (int k = 0; k < 3; k++) {
            Color c = (Color[]){0x37366a, 0x232752, 0x171e40}[k];
            for (int i = 0; i < 10; i++) {
                int x = pick(92);
                pine(edge ? 639 - x : x, 235 + 48 * k, 95 + pick(67), c, blend(c, 0xa84b79, 56));
            }
            pine(edge ? 633 : 5, 270 + 28 * k, 230 - k * 30, c, blend(c, 0xe76987, 68));
        }
    for (int i = 0; i < 3; i++) {
        Color c = (Color[]){0x1d3050, 0x162442, 0x11162e}[i];
        for (int x = 0; x < WIDTH; x++) {
            int y = 211 + 65 * i + pick(7) + (int)(8 * sin(x * .044 + i));
            box(x, y, 1, HEIGHT - y, c);
            if (pick(9) == 0)
                oval(x, y, 6 + pick(10), 6 + pick(12), c);
        }
    }
    for (int k = 0; k < 3; k++)
        for (int i = 0; i < 180; i++) {
            int x = pick(2) ? pick(58) : 639 - pick(58);
            int y = 237 + 52 * k + pick(86);
            Color c = (Color[]){0x215265, 0x1b4255, 0x13334a}[k];
            Color top = (Color[]){0x308072, 0x237064, 0x266056}[k];
            int w = 3 + pick(7), h = 3 + pick(5);
            oval(x, y, w, h, c);
            box(x - w / 2, y - h + 1, w, 1, top);
            if (pick(8) == 0)
                flower(x, y - h, pick(2) ? 0xfe7387 : 0xf5a859);
        }
    for (int i = 0; i < 7; i++) {
        int x = pick(2) ? 2 + pick(34) : 602 + pick(35);
        int y = 200 + pick(112);
        box(x, y, 2, 4, 0xffdf95);
        cut(x - 4, y - 5, 10, 6, 2, 0xe64875);
        box(x - 2, y - 4, 2, 2, 0xffb78b);
    }
    memcpy(scenery, screen, sizeof screen);
}
void background(unsigned age) {
    memcpy(screen, scenery, sizeof screen);
    for (int i = 0; i < 35; i++) {
        int x = i % 2 ? (i * 139 % 43) : 639 - (i * 47 % 44);
        int y = 88 + (i * 831 % 274) + (int)(3 * sin(age * .0015 + i));
        double f = sin(age * .002 + i * 1.4);
        if (f > 0.5)
            sparkle(x, y, 1, 0xffd574);
        if (f > -0.5)
            dot(x, y, 0xfff7ae);
    }
}
