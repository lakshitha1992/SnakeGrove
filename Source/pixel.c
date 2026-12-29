#include "pixel.h"
#include <string.h>
#include <ctype.h>

Color screen[HEIGHT][WIDTH];

Color blend(Color a, Color b, int t) {
    return (((((a & 0xff00ff) * (256 - t) + (b & 0xff00ff) * t) >> 8) & 0xff00ff) |
            ((((a & 0x00ff00) * (256 - t) + (b & 0x00ff00) * t) >> 8) & 0x00ff00));
}
void box(int x, int y, int w, int h, Color c) {
    int end = small(WIDTH, x + w), bottom = small(HEIGHT, y + h);
    x = large(x, 0);
    for (int j = large(y, 0); j < bottom; j++)
        for (int i = x; i < end; i++)
            screen[j][i] = c;
}
void cut(int x, int y, int w, int h, int radius, Color c) {
    int r = small(radius, small((w - 1) / 2, (h - 1) / 2));
    box(x, y + r, w, h - r * 2, c);
    for (int i = 0; i < r; i++) {
        box(x + r - i, y + i, w - 2 * (r - i), 1, c);
        box(x + r - i, y + h - 1 - i, w - 2 * (r - i), 1, c);
    }
}
void oval(int x, int y, int rx, int ry, Color c) {
    for (int j = -ry; j <= ry; j++) {
        int i = rx;
        while (i > 0 && i * i * ry * ry + j * j * rx * rx > rx * rx * ry * ry)
            i--;
        box(x - i, y + j, 2 * i + 1, 1, c);
    }
}
void fade(int x, int y, int w, int h, Color c, int t) {
    for (int j = large(y, 0); j < small(HEIGHT, y + h); j++)
        for (int i = large(x, 0); i < small(WIDTH, x + w); i++)
            screen[j][i] = blend(screen[j][i], c, t);
}
void sparkle(int x, int y, int r, Color color) {
    box(x - r, y, 2 * r + 1, 1, color);
    box(x, y - r, 1, r * 2 + 1, color);
    if (r > 2)
        box(x - 1, y - 1, 3, 3, color);
}

/* Hand-drawn five-column uppercase bitmap alphabet. */
static const unsigned char glyph[128][7] = {
    ['A'] = {14, 17, 17, 31, 17, 17, 17}, ['B'] = {30, 17, 17, 30, 17, 17, 30},
    ['C'] = {15, 16, 16, 16, 16, 16, 15}, ['D'] = {30, 17, 17, 17, 17, 17, 30},
    ['E'] = {31, 16, 16, 30, 16, 16, 31}, ['F'] = {31, 16, 16, 30, 16, 16, 16},
    ['G'] = {15, 16, 16, 23, 17, 17, 15}, ['H'] = {17, 17, 17, 31, 17, 17, 17},
    ['I'] = {28, 8, 8, 8, 8, 8, 28},      ['J'] = {7, 2, 2, 2, 2, 18, 12},
    ['K'] = {17, 18, 20, 24, 20, 18, 17}, ['L'] = {16, 16, 16, 16, 16, 16, 31},
    ['M'] = {17, 27, 21, 21, 17, 17, 17}, ['N'] = {17, 25, 25, 21, 19, 19, 17},
    ['O'] = {14, 17, 17, 17, 17, 17, 14}, ['P'] = {30, 17, 17, 30, 16, 16, 16},
    ['Q'] = {14, 17, 17, 17, 21, 18, 13}, ['R'] = {30, 17, 17, 30, 20, 18, 17},
    ['S'] = {15, 16, 16, 14, 1, 1, 30},   ['T'] = {31, 4, 4, 4, 4, 4, 4},
    ['U'] = {17, 17, 17, 17, 17, 17, 14}, ['V'] = {17, 17, 17, 17, 17, 10, 4},
    ['W'] = {17, 17, 17, 21, 21, 21, 10}, ['X'] = {17, 17, 10, 4, 10, 17, 17},
    ['Y'] = {17, 17, 10, 4, 4, 4, 4},     ['Z'] = {31, 1, 2, 4, 8, 16, 31},
    ['0'] = {14, 17, 19, 21, 25, 17, 14}, ['1'] = {4, 12, 4, 4, 4, 4, 14},
    ['2'] = {30, 1, 1, 14, 16, 16, 31},   ['3'] = {30, 1, 1, 14, 1, 1, 30},
    ['4'] = {2, 6, 10, 18, 31, 2, 2},     ['5'] = {31, 16, 16, 30, 1, 1, 30},
    ['6'] = {14, 16, 16, 30, 17, 17, 14}, ['7'] = {31, 1, 2, 4, 8, 8, 8},
    ['8'] = {14, 17, 17, 14, 17, 17, 14}, ['9'] = {14, 17, 17, 15, 1, 1, 14},
    ['!'] = {16, 16, 16, 16, 16, 0, 16},  ['?'] = {14, 17, 1, 6, 4, 0, 4},
    ['.'] = {0, 0, 0, 0, 0, 0, 16},       [':'] = {0, 16, 16, 0, 16, 16, 0},
    [','] = {0, 0, 0, 0, 0, 16, 16},      ['-'] = {0, 0, 0, 31, 0, 0, 0},
    ['+'] = {0, 4, 4, 31, 4, 4, 0},       ['/'] = {1, 1, 2, 4, 8, 16, 16},
    ['<'] = {2, 4, 8, 16, 8, 4, 2},       ['>'] = {16, 8, 4, 2, 4, 8, 16},
    ['='] = {0, 0, 31, 0, 31, 0, 0},      ['%'] = {25, 25, 2, 4, 8, 19, 19},
    ['('] = {8, 16, 16, 16, 16, 16, 8},   [')'] = {16, 8, 8, 8, 8, 8, 16}};
static int step(int c) {
    if (c == ' ' || c == 'I')
        return 4;
    if (c == '!' || c == '.' || c == ':' || c == ',')
        return 2;
    if (c == '(' || c == ')')
        return 3;
    return 6;
}
int width(const char *s, int size) {
    int w = 0;
    while (*s)
        w += step(toupper((unsigned char)*s++));
    return w ? (w - 1) * size : 0;
}
void printAt(int x, int y, const char *s, int size, Color c) {
    for (; *s; s++) {
        int ch = toupper((unsigned char)*s);
        if (ch < 128)
            for (int j = 0; j < 7; j++)
                for (int i = 0; i < 5; i++)
                    if (glyph[ch][j] & (16 >> i))
                        box(x + size * i, y + size * j, size + (size > 1), size, c);
        x += size * step(ch);
    }
}
void center(int x, int y, const char *s, int size, Color c) {
    printAt(x - width(s, size) / 2, y, s, size, c);
}

/* Each logo letter occupies an 8 by 9 tile. */
static const unsigned char title[][9] = {
    {62, 127, 96, 120, 62, 15, 3, 127, 126},    {99, 115, 115, 123, 127, 111, 103, 103, 99},
    {28, 62, 119, 99, 99, 127, 127, 99, 99},    {99, 103, 110, 124, 120, 124, 110, 103, 99},
    {127, 127, 96, 126, 126, 96, 96, 127, 127}, {62, 127, 96, 96, 111, 103, 99, 127, 62},
    {126, 127, 99, 99, 127, 124, 110, 103, 99}, {62, 127, 99, 99, 99, 99, 99, 127, 62},
    {99, 99, 99, 99, 99, 119, 62, 62, 28},      {127, 127, 96, 126, 126, 96, 96, 127, 127}};
void wordmark(void) {
    for (int pass = 0; pass < 3; pass++)
        for (int n = 0; n < 10; n++) {
            for (int j = 0; j < 9; j++)
                for (int i = 0; i < 7; i++) {
                    if (!(title[n][j] & (64 >> i)))
                        continue;
                    int x = 93 + n * 24 + (n > 4 ? 9 : 0) + i * 3 + (8 - j) / 2, y = 21 + 3 * j;
                    Color base = n < 5 ? MILK : GREEN;
                    Color shade = n < 5 ? 0xffcb87 : 0x63d86e;
                    if (pass == 0)
                        box(x - 2, y - 2, 7, 12, INK);
                    if (pass == 1)
                        box(x, y + 3, 3, 4, n < 5 ? 0xce766d : 0x269575);
                    if (pass == 2) {
                        box(x, y, 3, 3, j >= 6 ? shade : base);
                        if (!j || !(title[n][j - 1] & (64 >> i)))
                            box(x, y, 3, 1, n < 5 ? 0xffffff : 0xf1ffac);
                    }
                }
        }
}
