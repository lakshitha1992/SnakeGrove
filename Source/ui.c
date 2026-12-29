#include "pixel.h"
#include <stdio.h>

static void panel(int x, int y, int w, int h) {
    cut(x - 2, y + 2, w + 4, h + 3, 8, 0x0b1227);
    cut(x - 2, y - 2, w + 4, h + 4, 8, INK);
    cut(x, y, w, h, 6, 0x524c79);
    cut(x, y, w, h - 5, 6, 0x8982b1);
    cut(x + 1, y + 2, w - 2, h - 4, 5, 0x363459);
    cut(x + 3, y + 4, w - 6, h - 7, 4, PANEL);
}
static void rule(int x, int y, int w) {
    box(x, y, w, 1, 0x141733);
    box(x, y + 1, w, 1, 0x414168);
}
static void raised(Rect r, Color base, Color rim, Color shadow) {
    cut(r.x - 1, r.y - 1, r.w + 2, r.h + 3, 4, INK);
    cut(r.x, r.y, r.w, r.h, 3, shadow);
    cut(r.x, r.y, r.w, r.h - 3, 3, rim);
    cut(r.x + 1, r.y + 2, r.w - 2, r.h - 6, 2, base);
}
static Color button(const App *a, Button b, bool select) {
    bool hot = a->hover == b && enabled(a, b);
    Rect r = buttons[b];
    if (!select && !enabled(a, b)) {
        cut(r.x, r.y, r.w, r.h - 2, 3, 0x303051);
        return DIM;
    }
    if (select) {
        raised(r, hot ? 0xffe3a4 : GOLD, 0xffed9f, 0xbd703c);
        return 0x332536;
    }
    if (hot)
        raised(r, 0x57598a, 0xb1bef5, 0x34375e);
    else
        raised(r, 0x393b63, 0x606494, 0x20243e);
    return MILK;
}
static void triangle(int x, int y, int side, int h, Color c) {
    for (int i = 0; i < h; i++)
        box(x + side * (i - h / 2), y - h + 1 + i, 1, 2 * (h - i) - 1, c);
}
static void chevron(int x, int y, int side, Color c) {
    for (int i = 0; i < 5; i++) {
        box(x + side * (i - 2), y - 5 + i, 2, 3, c);
        box(x + side * (i - 2), y + 3 - i, 2, 3, c);
    }
}
static void arrow(const App *a, Button b, int side) {
    Rect r = buttons[b];
    Color c = button(a, b, false);
    chevron(r.x + r.w / 2 - 1, r.y + r.h / 2 - 1, side, enabled(a, b) ? c : DIM);
}
static void restartIcon(int x, int y, Color c) {
    box(x - 4, y - 6, 8, 2, c);
    box(x + 3, y - 5, 2, 2, c);
    box(x + 4, y - 4, 2, 8, c);
    box(x + 3, y + 3, 2, 2, c);
    box(x - 4, y + 4, 8, 2, c);
    box(x - 5, y + 3, 2, 2, c);
    box(x - 6, y + 1, 2, 3, c);
    box(x - 5, y - 5, 2, 3, c);
    for (int i = 0; i < 6; i++)
        box(x - 7 + i, y - 7 + i, 1, 6 - i, c);
}
static void trophy(int x, int y) {
    cut(x - 7, y - 6, 15, 7, 2, 0xf69b35);
    box(x - 5, y - 5, 11, 4, 0x393b63);
    cut(x - 4, y - 6, 9, 9, 3, GOLD);
    box(x - 4, y - 6, 9, 4, GOLD);
    box(x - 4, y - 6, 9, 1, MILK);
    box(x - 3, y - 4, 1, 4, MILK);
    box(x - 1, y + 2, 3, 3, 0xf6a33a);
    box(x - 4, y + 5, 9, 2, GOLD);
    dot(x, y - 3, 0xf28830);
}
static void topBar(const App *a) {
    mascot(43, 18, 2);
    wordmark();
    center(414, 33, "About", 1, button(a, ABOUT_GAME, false));
    for (int i = RECORDS; i <= FULLSCREEN; i++) {
        Rect r = buttons[i];
        Color c = button(a, (Button)i, false);
        int x = r.x + r.w / 2, y = r.y + 12;
        if (i == RECORDS)
            trophy(x, y);
        if (i == AUDIO) {
            box(x - 7, y - 2, 4, 5, c);
            for (int j = 0; j < 5; j++)
                box(x - 5 + j, y - 2 - j, 1, 5 + 2 * j, c);
            if (!a->p.sound)
                for (int j = 0; j < 6; j++) {
                    box(x + 2 + j, y - 3 + j, 2, 2, CORAL);
                    box(x + 2 + j, y + 2 - j, 2, 2, CORAL);
                }
            else {
                box(x + 2, y - 2, 2, 5, c);
                box(x + 5, y - 3, 2, 7, c);
                box(x + 4, y - 5, 2, 2, c);
                box(x + 4, y + 4, 2, 2, c);
            }
        }
        if (i == GUIDE)
            center(x, y - 6, "?", 2, c);
        if (i == FULLSCREEN) {
            for (int u = -1; u <= 1; u += 2)
                for (int v = -1; v <= 1; v += 2) {
                    int px = x + 6 * u, py = y + 6 * v;
                    for (int j = 0; j < 5; j++) {
                        box(px - u * j - 1, py, 2, 2, c);
                        box(px - 1, py - v * j, 2, 2, c);
                    }
                }
        }
    }
}
static void stats(const App *a) {
    const Game *g = &a->g;
    int best = a->p.best[g->mode][g->speed][g->mode == TRAIL ? g->stage : (int)g->wrap];
    apple(442, 94, false);
    printAt(454, 91, "Score", 1, SKY);
    crown(526, 94);
    printAt(538, 91, "Best", 1, GOLD);
    char s[32];
    snprintf(s, sizeof s, "%04d", g->score);
    center(462, 106, s, g->score < 10000 ? 3 : 2, MILK);
    snprintf(s, sizeof s, "%04d", best);
    center(546, 106, s, best < 10000 ? 3 : 2, GOLD);
    box(503, 89, 1, 37, 0x444569);
    rule(426, 134, 156);
}
static void meter(int x, int y, int w, int progress, int max, Color c) {
    cut(x, y, w, 7, 2, INK);
    cut(x + 1, y + 1, w - 2, 5, 1, 0x363957);
    int fill = small((progress * (w - 4)) / max, w - 4);
    if (fill > 0) {
        box(x + 2, y + 2, fill, 3, c);
        box(x + 2, y + 2, fill, 1, blend(c, MILK, 90));
    }
}
static void objective(const App *a) {
    const Game *g = &a->g;
    char s[48];
    arrow(a, PREV_MODE, -1);
    arrow(a, NEXT_MODE, 1);
    center(504, 147, modeName[g->mode], 2, MILK);
    if (g->mode == CLASSIC) {
        center(504, 179, "Eat apples to grow.", 1, SKY);
        center(504, 193, "Fill the board to win!", 1, SKY);
    } else if (g->mode == TRAIL) {
        arrow(a, PREV_STAGE, -1);
        arrow(a, NEXT_STAGE, 1);
        snprintf(s, sizeof s, "%d. %s", g->stage + 1, course[g->stage]);
        center(504, 180, s, 1, GOLD);
        snprintf(s, sizeof s, "%d/%d", g->length - 3, goals[g->stage]);
        printAt(426, 201, s, 1, MILK);
        meter(461, 201, 121, g->length - 3, goals[g->stage], GREEN);
    } else {
        int sec = (g->msLeft + 999) / 1000;
        snprintf(s, sizeof s, "%02d:%02d", sec / 60, sec % 60);
        Color c = sec > 10 ? MINT : CORAL;
        printAt(426, 177, s, 1, c);
        meter(459, 177, 123, g->msLeft, 60000, c);
        center(504, 193, "Gold gives +30 and +3s", 1, GOLD);
    }
}
static const char *actionLabel(const Game *g) {
    if (g->state == PLAYING)
        return "Pause";
    if (g->state == PAUSED)
        return "Resume";
    if (g->state == READY)
        return "Play";
    if (g->outcome == CLEARED && g->stage + 1 < STAGES)
        return "Next";
    return "Retry";
}
static void sidebar(const App *a) {
    panel(414, 71, 180, 298);
    stats(a);
    objective(a);
    const Game *g = &a->g;
    printAt(426, 219, "Speed", 1, SKY);
    for (int i = 0; i < SPEEDS; i++) {
        Rect r = buttons[EASY + i];
        Color c = button(a, (Button)(EASY + i), g->speed == i);
        center(r.x + r.w / 2, r.y + 7, speedName[i], 1, c);
    }
    printAt(426, 265, "Borders", 1, SKY);
    if (g->mode == TRAIL)
        printAt(548, 265, "Fixed", 1, DIM);
    for (int i = 0; i < 2; i++) {
        Rect r = buttons[WALLS + i];
        Color c = button(a, (Button)(WALLS + i), g->wrap == i);
        center(r.x + r.w / 2, r.y + 7, i ? "Wrap" : "Walls", 1, g->mode == TRAIL && i ? DIM : c);
    }
    Rect r = buttons[ACTION];
    bool pause = g->state == PLAYING;
    Color c = pause ? 0x82dce6 : GREEN;
    if (a->hover == ACTION)
        c = blend(c, MILK, 82);
    raised(r, c, pause ? 0xbefff8 : 0xe3ffa2, pause ? 0x388ba6 : 0x4b9e46);
    const char *label = actionLabel(g);
    int tx = r.x + r.w / 2 - width(label, 2) / 2 + 8;
    if (pause) {
        box(tx - 18, r.y + 10, 4, 13, INK);
        box(tx - 11, r.y + 10, 4, 13, INK);
    } else
        triangle(tx - 12, r.y + 16, 1, 7, INK);
    printAt(tx, r.y + 9, label, 2, INK);
    restartIcon(566, 334, button(a, RESTART, false));
}
static void key(int x, int y, const char *label) {
    int w = width(label, 1) + 10;
    cut(x - 1, y - 1, w + 2, 16, 2, 0x080f23);
    cut(x, y, w, 14, 2, 0x616585);
    cut(x, y, w, 12, 2, 0x303250);
    printAt(x + 5, y + 3, label, 1, MILK);
}
static void footer(const App *a) {
    if (a->failed) {
        center(320, 383, "Could not save - scores are in memory only", 1, CORAL);
        return;
    }
    int x = 46;
    key(x, 380, "WASD");
    printAt(x + 39, 383, "or arrows", 1, SKY);
    key(176, 380, "Space");
    printAt(222, 383, actionLabel(&a->g), 1, SKY);
    key(301, 380, "R");
    printAt(324, 383, "Reset", 1, SKY);
    if (a->g.state == PLAYING || a->g.state == PAUSED) {
        key(394, 380, "M");
        printAt(417, 383, "Sound", 1, SKY);
    } else {
        key(394, 380, "Q/E");
        printAt(430, 383, "Mode", 1, SKY);
    }
    key(497, 380, "H");
    printAt(520, 383, "How to play", 1, SKY);
}
static void callout(const App *a, const char *action) {
    Rect r = buttonRect(a, CENTER);
    cut(r.x - 1, r.y - 1, r.w + 2, r.h + 3, 5, 0x112e35);
    cut(r.x, r.y, r.w, r.h, 4, a->hover == CENTER ? 0x47476b : 0x19283b);
    const char *k = "Space";
    int wx = width(k, 1) + 10, wt = width(action, 1);
    int x = BX + BW / 2 - (wx + wt + 9) / 2;
    key(x, r.y + 7, k);
    printAt(x + wx + 9, r.y + 11, action, 1, GREEN);
}
static void banner(int x, int y, const char *s, int size, Color color) {
    center(x, y + 3, s, size, INK);
    center(x, y + 1, s, size, blend(color, 0x18764a, 100));
    center(x, y, s, size, color);
}
static void boardMessage(const App *a) {
    const Game *g = &a->g;
    if (g->state == PLAYING)
        return;
    int mid = BX + BW / 2;
    if (g->state == READY) {
        if (g->mode != TRAIL) {
            banner(mid, 135, "Ready?", 3, MILK);
            for (int sign = -1; sign <= 1; sign += 2) {
                sparkle(mid + sign * 70, 147, 3, GOLD);
                sparkle(mid + sign * 78, 141, 1, MINT);
            }
            callout(a, "to start");
        }
        return;
    }
    fade(BX, BY, BW, BH, 0x101631, 119);
    panel(mid - 117, 143, 234, 153);
    bool won = g->outcome == CLEARED || g->outcome == FULL;
    if (g->state == PAUSED) {
        banner(mid, 164, "Paused", 3, MILK);
        center(mid, 205, "Your run is on hold.", 1, SKY);
        center(mid, 222, "R resets the board.", 1, SKY);
        callout(a, "to resume");
    } else {
        const char *title = won                     ? (g->outcome == FULL       ? "You win!"
                                                       : g->stage == STAGES - 1 ? "Trail won!"
                                                                                : "Cleared!")
                            : g->outcome == TIME_UP ? "Time up!"
                                                    : "Game over";
        banner(mid, 161, title, 3, won ? GREEN : g->outcome == TIME_UP ? GOLD : CORAL);
        const char *detail[] = {"",
                                "You hit the wall.",
                                "You ran into your tail.",
                                "You hit a rock.",
                                "The clock ran out.",
                                "Stage complete!",
                                "Every cell is yours!"};
        center(mid, 198,
               g->outcome == CLEARED && g->stage == STAGES - 1 ? "All five stages cleared!"
                                                               : detail[g->outcome],
               1, SKY);
        char s[40];
        snprintf(s, sizeof s, "Score  %d", g->score);
        center(mid, 215, s, 2, MILK);
        if (g->record)
            center(mid, 241, "New best!", 1, GOLD);
        callout(a, g->outcome == CLEARED && g->stage + 1 < STAGES ? "next stage" : "to retry");
    }
}
static void scores(const App *a) {
    const Profile *p = &a->p;
    int start = 310;
    trophy(204, 91);
    center(320, 84, "High scores", 2, GOLD);
    for (int j = 0; j < SPEEDS; j++)
        center(start + 69 * j, 117, speedName[j], 1, SKY);
    rule(163, 130, 314);
    for (int i = 0; i < 9; i++) {
        int m = i < 2 ? CLASSIC : i < 4 ? RUSH : TRAIL;
        int k = i < 4 ? (i % 2) : (i - 4);
        int y = 140 + 18 * i + (i >= 2 ? 5 : 0) + (i >= 4 ? 5 : 0);
        char label[48];
        if (m == TRAIL)
            snprintf(label, sizeof label, "%d. %s", k + 1, course[k]);
        else
            snprintf(label, sizeof label, "%s / %s", modeName[m], k ? "Wrap" : "Walls");
        if (i == 2 || i == 4)
            rule(163, y - 10, 314);
        printAt(164, y, label, 1, m == TRAIL ? MINT : MILK);
        for (int j = 0; j < SPEEDS; j++) {
            char s[24];
            int score = p->best[m][j][k];
            if (m == TRAIL && k > p->cleared[j])
                snprintf(s, sizeof s, "-");
            else
                snprintf(s, sizeof s, "%d", score);
            center(start + 69 * j, y, s, 1,
                   m == TRAIL && k < p->cleared[j] ? GREEN
                   : score                         ? GOLD
                                                   : DIM);
        }
    }
    center(320, 319, "Green = cleared     - = locked", 1, SKY);
}
static void guide(void) {
    center(320, 84, "How to play", 2, GREEN);
    const char *lines[] = {"Classic",
                           "Eat apples for 10 points each. Fill the board.",
                           "Walls end a run. Wrap connects opposite sides.",
                           "Trail",
                           "Clear five courses at each speed. Dodge rocks",
                           "and collect the target number of apples.",
                           "Rush",
                           "Score as much as you can in 60 seconds.",
                           "Every fourth apple gives 30 points and 3 seconds.",
                           "Controls",
                           "Move with arrows or WASD. Avoid your tail.",
                           "Space plays or pauses. R resets the board.",
                           "Q/E mode   1-3 speed   T borders   +/- stage",
                           "B scores   M sound   F11 full screen   Esc back"};
    int y = 115;
    for (size_t i = 0; i < sizeof(lines) / sizeof(*lines); i++) {
        bool header = i <= 9 && i % 3 == 0;
        if (header && i)
            y += 9;
        printAt(165, y, lines[i], 1, header ? GOLD : MILK);
        y += 13;
    }
}
static void overlay(const App *a) {
    fade(0, 0, WIDTH, HEIGHT, INK, 175);
    panel(140, 63, 360, 278);
    Color c = button(a, DISMISS, false);
    for (int i = 0; i < 10; i++) {
        box(477 + i, 79 + i, 2, 2, c);
        box(486 - i, 79 + i, 2, 2, c);
    }
    if (a->panel == SCORES)
        scores(a);
    else
        guide();
}
static void hint(const App *a) {
    Button b = a->hover;
    if (b < RECORDS || b > FULLSCREEN)
        return;
    const char *s[] = {"", "High scores (B)", "Sound (M)", "Help (H)", "Full screen (F11)"};
    int w = width(s[b], 1) + 14, x = buttons[b].x + 15;
    cut(x - w / 2, 55, w, 15, 3, INK);
    center(x, 59, s[b], 1, MILK);
}
void render(const App *a) {
    background(a->age);
    topBar(a);
    drawBoard(a);
    sidebar(a);
    boardMessage(a);
    footer(a);
    if (a->panel != MAIN)
        overlay(a);
    else
        hint(a);
}
