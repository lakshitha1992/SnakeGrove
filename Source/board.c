#include "pixel.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static int cx(int x) {
    return BX + x * TILE + TILE / 2;
}
static int cy(int y) {
    return BY + y * TILE + TILE / 2;
}
static void arena(const Game *g) {
    int x = BX - 9, y = BY - 9, w = BW + 18, h = BH + 18;
    cut(x - 2, y + 2, w + 4, h + 3, 8, 0x0a1127);
    cut(x - 2, y - 2, w + 4, h + 4, 8, INK);
    cut(x, y, w, h, 6, 0x39385e);
    cut(x, y, w, h - 4, 6, 0x716796);
    cut(x + 1, y + 1, w - 2, h - 7, 5, 0x504d78);
    cut(x + 4, y + 4, w - 8, h - 8, 4, 0x282b50);
    cut(x + 6, y + 6, w - 12, h - 12, 3, 0x0c1929);
    for (int i = 0; i < 2; i++)
        for (int k = 0; k < 2; k++) {
            int a = x + 5 + i * (w - 11), b = y + 5 + k * (h - 11);
            cut(a - 2, b - 2, 5, 5, 1, INK);
            box(a - 1, b - 1, 3, 3, 0xe29c5d);
            box(a - 1, b - 1, 2, 2, GOLD);
        }
    for (int j = 0; j < ROWS; j++)
        for (int i = 0; i < COLS; i++) {
            static const Color tiles[MODES][2] = {
                {0x255b51, 0x22534e}, {0x375948, 0x315242}, {0x25526a, 0x224b63}};
            Color c = tiles[g->mode][(i + j) % 2];
            int v = (i * 1549 + j * 937 + i * j * 11) % 149;
            int xx = BX + i * TILE, yy = BY + j * TILE;
            box(xx, yy, TILE, TILE, c);
            if (v % 5 == 0) {
                int a = xx + 3 + v % 7, b = yy + 4 + v % 8;
                box(a, b, 1, 2, blend(c, 0x70b086, 51));
                dot(a - 1, b, blend(c, 0x70b086, 51));
                dot(a + 2, b, blend(c, 0x70b086, 60));
                dot(a + 3, b - 1, blend(c, 0x70b086, 60));
            }
            if (v % 6 == 0) {
                dot(xx + 4, yy + 9, blend(c, 0x70b086, 45));
                box(xx + 7, yy + 8, 2, 1, blend(c, 0x12182b, 40));
            }
        }
    for (int i = 0; i < 4; i++) {
        fade(BX, BY + i, BW, 1, 0x0e2632, 130 - i * 30);
        fade(BX, BY + BH - i - 1, BW, 1, 0x0e2632, 90 - i * 20);
        fade(BX + i, BY, 1, BH, 0x0e2632, 105 - i * 25);
        fade(BX + BW - i - 1, BY, 1, BH, 0x0e2632, 105 - i * 25);
    }
    if (g->wrap) {
        for (int k = 0; k < 2; k++) {
            for (int j = 0; j < ROWS; j++)
                box(BX - 2 + k * (BW + 2), BY + j * TILE + 3, 2, 8, MINT);
            for (int i = 0; i < COLS; i++)
                box(BX + i * TILE + 3, BY - 2 + k * (BH + 2), 8, 2, MINT);
        }
    }
    for (int j = 0; j < ROWS; j++)
        for (int i = 0; i < COLS; i++)
            if (g->stone[j][i])
                stoneTile(cx(i), cy(j));
    sprig(BX - 17, BY + 1, -1);
    sprig(BX + BW + 15, BY + BH - 6, 1);
}
static void eye(int x, int y, int dx, int dy, bool blink) {
    if (blink) {
        box(x - 2, y, 5, 1, INK);
        return;
    }
    cut(x - 2, y - 3, 5, 6, 1, 0x235449);
    cut(x - 2, y - 3, 5, 5, 1, MILK);
    int a = x + dx, b = y + dy;
    cut(a - 1, b - 2, 3, 4, 1, INK);
    dot(a - 1, b - 1, 0xffffff);
}
static void head(int x, int y, Direction d, unsigned age) {
    int dx = delta[d].x, dy = delta[d].y;
    bool blink = age % 2950 > 2800;
    if (age % 1500 < 530 && x + dx * 14 >= BX && x + dx * 14 < BX + BW && y + dy * 14 >= BY &&
        y + dy * 14 < BY + BH) {
        int len = age % 1500 < 230 ? 6 : 4;
        for (int i = 6; i <= 7 + len; i++)
            box(x + dx * i, y + dy * i, 2, 2, 0xff626e);
        for (int side = -1; side <= 1; side += 2) {
            box(x + dx * (8 + len) + dy * side, y + dy * (8 + len) + dx * side, 2, 2, 0xff626e);
        }
    }
    cut(x - 8, y - 7, 17, 17, 4, 0x123739);
    cut(x - 8, y - 8, 17, 17, 4, 0x0c362e);
    cut(x - 7, y - 7, 15, 15, 3, 0x6ec639);
    cut(x - 7, y - 7, 15, 12, 3, 0xbaef45);
    cut(x - 5, y - 7, 11, 3, 1, 0xe5ff83);
    box(x - 5, y - 5, 2, 1, 0xe5ff83);
    for (int side = -1; side <= 1; side += 2) {
        eye(x + dx * 3 + dy * 4 * side, y + dy * 3 - dx * 4 * side, dx, dy, blink);
        dot(x + dx * 6 + side * dy, y + dy * 6 - side * dx, 0x497e36);
    }
}
static void body(const Point *p, int n, Direction d, unsigned age) {
    /* Layer adjacent cells together. Skip long links across wrap seams. */
    for (int k = 0; k < 4; k++) {
        for (int i = n - 1; i >= 0; i--) {
            int x = cx(p[i].x), y = cy(p[i].y);
            int r = (k < 2 ? 7 : 6) - (i == n - 1 ? 2 : 0);
            int drop = k == 0 ? 2 : k == 3 ? -1 : 0;
            Color c = (Color[]){0x15393b, 0x0d392f, 0x58ae36, 0xa6e743}[k];
            if (k == 3)
                c = blend(0xbaf147, 0x6bce42, small(i * 13, 240));
            if (k == 3)
                r--;
            cut(x - r, y - r + drop, 2 * r + 1, 2 * r + 1, large(1, r - 2), c);
            if (i == 0)
                continue;
            int nx = cx(p[i - 1].x), ny = cy(p[i - 1].y);
            if (abs(nx - x) + abs(ny - y) > TILE)
                continue;
            if (x == nx)
                box(x - r, small(y, ny) + drop, 2 * r + 1, TILE, c);
            else
                box(small(x, nx), y - r + drop, TILE, 2 * r + 1, c);
        }
    }
    for (int i = n - 1; i > 0; i--) {
        int x = cx(p[i].x), y = cy(p[i].y);
        box(x - 2, y - 4 + (i == n - 1), 4, 1, 0xd4fa6d);
        if (i % 2) {
            box(x - 1, y, 3, 2, 0x4fa941);
            box(x - 2, y + 1, 1, 1, 0x4fa941);
            dot(x + 2, y - 1, 0x77c637);
        }
    }
    head(cx(p[0].x), cy(p[0].y), d, age);
}
static void eatEffect(const App *a) {
    int t = a->eventAge;
    if (t >= 570)
        return;
    int x = cx(a->effect.x), y = cy(a->effect.y);
    Color c = a->bonus ? GOLD : MILK;
    for (int j = 0; j < 8 && t < 340; j++) {
        int r = 8 + t / 18;
        int px = x + (int)(cos(j * .785) * r), py = y + (int)(sin(j * .785) * r);
        if (px > BX && px < BX + BW - 1 && py > BY && py < BY + BH - 1)
            sparkle(px, py, t < 140 ? 1 : 0, j % 2 ? GREEN : c);
    }
    x = small(BX + BW - 24, large(BX + 24, x));
    y = y < BY + 36 ? y + 12 + t / 48 : y - 18 - t / 48;
    const char *s = a->bonus ? "+30 +3S" : "+10";
    center(x + 1, y + 1, s, 1, INK);
    center(x, y, s, 1, c);
}

void drawBoard(const App *a) {
    const Game *g = &a->g;
    arena(g);
    int x = cx(g->food.x), y = cy(g->food.y);
    if (g->outcome != CLEARED && g->outcome != FULL) {
        oval(x, y + 6, 6, 2, 0x163e39);
        apple(x, y - (int)(sin(a->age * .005) * 1.3), g->gold);
        if (a->age % 1510 < 910 || g->gold)
            sparkle(x + 6, y - 6, 1 + (a->age % 800 < 300), g->gold ? MILK : GOLD);
        if (g->gold)
            sparkle(x - 7, y + 3, 2, GOLD);
    }
    if (g->state == READY && g->mode != TRAIL) {
        /* Title pose only. A live round always starts with the original three cells. */
        static const Point pose[] = {{12, 10}, {11, 10}, {10, 10}, {10, 9},  {10, 8}, {9, 8},  {8, 8},
                                     {7, 8},   {7, 9},   {7, 10},  {7, 11},  {7, 12}, {8, 12}, {9, 12},
                                     {10, 12}, {11, 12}, {12, 12}, {13, 12}, {13, 13}};
        body(pose, (int)(sizeof pose / sizeof(*pose)), EAST, a->age);
    } else
        body(g->snake, g->length, g->heading, a->age);
    if (g->state == PLAYING)
        eatEffect(a);
}
