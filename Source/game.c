#include "game.h"
#include <string.h>

const char *const modeName[] = {"Classic", "Trail", "Rush"};
const char *const speedName[] = {"Easy", "Normal", "Hard"};
const char *const course[] = {"Twin Pines", "Stone Gate", "Switchback", "Crossroads", "The Ruins"};
const int goals[] = {5, 8, 10, 12, 15};
const int speedMs[] = {150, 105, 70};
const Point delta[] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};

Profile defaults(void) {
    return (Profile){.speed = 1, .sound = true};
}
int *bestFor(Profile *p) {
    return &p->best[p->mode][p->speed][p->mode == TRAIL ? p->stage : (int)p->wrap];
}
static bool same(Point a, Point b) {
    return a.x == b.x && a.y == b.y;
}
static bool between(int x, int a, int b) {
    return a <= x && x <= b;
}

/* Symmetric patterns with an open central launch lane and open perimeter. */
static bool obstacle(int stage, int x, int y) {
    int a = x < COLS / 2 ? x : COLS - 1 - x;
    int b = y < ROWS / 2 ? y : ROWS - 1 - y;
    switch (stage) {
    case 0:
        return (b == 5 && between(a, 5, 9));
    case 1:
        return (a == 5 && between(b, 4, 8)) || (b == 4 && between(a, 6, 9)) || (a == 11 && b == 7);
    case 2:
        return ((y == 4 || y == 13) && between(x, 2, 14)) ||
               ((y == 7 || y == 16) && between(x, 9, 21)) || (y == 10 && between(x, 3, 5));
    case 3:
        return (a == 6 && between(b, 3, 8)) || (b == 6 && between(a, 3, 9)) ||
               (a == 11 && between(b, 1, 4)) || (a == 2 && b == 9);
    case 4:
        return (b == 3 && between(a, 3, 10)) || (a == 3 && between(b, 4, 7)) ||
               (b == 6 && between(a, 7, 11) && a != 9) || (a == 7 && between(b, 7, 8)) ||
               (b == 9 && a == 1);
    }
    return false;
}
static uint32_t nextRandom(Game *g) {
    uint32_t x = g->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return g->rng = x;
}
static void placeFruit(Game *g) {
    bool used[ROWS][COLS];
    memcpy(used, g->stone, sizeof used);
    for (int i = 0; i < g->length; ++i)
        used[g->snake[i].y][g->snake[i].x] = true;
    int pick = (int)(nextRandom(g) % (g->freeCapacity - g->length));
    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < COLS; x++) {
            if (!used[y][x] && pick-- == 0) {
                g->food = (Point){x, y};
                g->gold = g->mode == RUSH && (g->length - 3) % 4 == 3;
                return;
            }
        }
}

void reset(Game *g, const Profile *p, uint32_t seed) {
    *g = (Game){.mode = p->mode,
                .speed = p->speed,
                .stage = p->stage,
                .wrap = p->mode != TRAIL && p->wrap,
                .state = READY,
                .rng = seed ? seed : 1,
                .length = 3,
                .heading = EAST,
                .msLeft = 60000,
                .tickMs = speedMs[p->speed],
                .freeCapacity = CELLS};
    for (int i = 0; i < 3; i++)
        g->snake[i] = (Point){COLS / 2 - i, ROWS / 2};
    if (g->mode == TRAIL) {
        for (int y = 0; y < ROWS; y++)
            for (int x = 0; x < COLS; x++) {
                if (obstacle(g->stage, x, y)) {
                    g->stone[y][x] = true;
                    g->freeCapacity--;
                }
            }
    }
    /* A visible first apple lets new players learn movement before the first turn. */
    g->food = (Point){17, 10};
}

bool turn(Game *g, Direction d) {
    Direction last = g->queued ? g->turns[g->queued - 1] : g->heading;
    if (g->state == FINISHED || g->queued == 2 || d == last || (last + 2) % 4 == (unsigned)d)
        return false;
    g->turns[g->queued++] = d;
    return true;
}

static Event finish(Game *g, Outcome reason) {
    g->outcome = reason;
    g->state = FINISHED;
    return ENDED;
}

Event moveSnake(Game *g) {
    if (g->state != PLAYING)
        return STEP;
    if (g->queued) {
        g->heading = g->turns[0];
        g->turns[0] = g->turns[1];
        g->queued--;
    }
    Point d = delta[g->heading];
    Point head = {g->snake[0].x + d.x, g->snake[0].y + d.y};
    if (g->wrap) {
        head.x = (head.x + COLS) % COLS;
        head.y = (head.y + ROWS) % ROWS;
    } else if (head.x < 0 || head.x >= COLS || head.y < 0 || head.y >= ROWS)
        return finish(g, EDGE);
    if (g->stone[head.y][head.x])
        return finish(g, STONE);
    bool eating = same(head, g->food);
    /* On a normal move the current tail cell becomes free immediately. */
    int keep = g->length - (eating ? 0 : 1);
    for (int i = 0; i < keep; i++)
        if (same(head, g->snake[i]))
            return finish(g, BODY);
    memmove(g->snake + 1, g->snake, (size_t)keep * sizeof(Point));
    g->snake[0] = head;
    if (!eating)
        return STEP;
    g->length++;
    bool bonus = g->gold;
    g->score += bonus ? 30 : 10;
    if (bonus)
        g->msLeft += 3000;
    if (g->mode == TRAIL && g->length - 3 == goals[g->stage])
        return finish(g, CLEARED);
    if (g->length == g->freeCapacity)
        return finish(g, FULL);
    placeFruit(g);
    return bonus ? GOLDEN : ATE;
}

bool updateRecords(Profile *p, Game *g) {
    bool changed = false;
    int *best = bestFor(p);
    if (g->score > *best) {
        *best = g->score;
        changed = g->record = true;
    }
    if (g->outcome == CLEARED && p->cleared[g->speed] < g->stage + 1) {
        p->cleared[g->speed] = g->stage + 1;
        changed = true;
    }
    return changed;
}
