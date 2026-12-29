#define _POSIX_C_SOURCE 200809L
#include "../app.h"
#include "../pixel.h"
#include "../sound.h"
#include "../save.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static App freshApp(void) {
    App a;
    Profile p = defaults();
    initApp(&a, &p, 123456);
    return a;
}
static void rules(void) {
    App a = freshApp();
    Game *g = &a.g;
    assert(g->state == READY && g->length == 3 && g->tickMs == 105 && !g->wrap);
    assert(!turn(g, WEST) && !turn(g, EAST));
    assert(turn(g, NORTH) && !turn(g, SOUTH) && turn(g, WEST) && !turn(g, NORTH));
    press(&a, ACTION);
    advance(&a, 104);
    assert(g->queued == 2);
    advance(&a, 1);
    assert(g->heading == NORTH && g->snake[0].y == 9);
    advance(&a, 105);
    assert(g->heading == WEST && g->snake[0].x == 11);
    press(&a, RESTART);
    steer(&a, EAST);
    advance(&a, 525);
    assert(g->length == 4 && g->score == 10 && g->record && a.dirty && *bestFor(&a.p) == 10);
    assert(a.sound == BITE);
    advance(&a, 900);
    assert(g->outcome == EDGE && g->state == FINISHED);
    press(&a, ACTION);
    assert(g->state == PLAYING && g->score == 0 && *bestFor(&a.p) == 10);
    press(&a, RESTART);
    press(&a, WRAP);
    press(&a, ACTION);
    advance(&a, 12 * 105);
    assert(g->snake[0].x == 0 && g->state == PLAYING && g->wrap);
    press(&a, RESTART);
    press(&a, HARD);
    assert(g->tickMs == 70 && *bestFor(&a.p) == 0);
    press(&a, EASY);
    assert(g->tickMs == 150);
    press(&a, ACTION);
    g->snake[0] = (Point){2, 2};
    g->snake[1] = (Point){2, 3};
    g->snake[2] = (Point){3, 3};
    g->snake[3] = (Point){3, 2};
    g->length = 4;
    g->heading = EAST;
    assert(moveSnake(g) == STEP && g->snake[0].x == 3); /* vacated tail */
    g->length = 5;
    g->snake[4] = (Point){4, 3};
    assert(turn(g, SOUTH) && moveSnake(g) == ENDED && g->outcome == BODY);
    press(&a, RESTART);
    press(&a, ACTION);
    g->food = (Point){1, 0};
    g->snake[0] = (Point){0, 0};
    g->length = 1;
    for (int i = 2; i < CELLS; i++)
        g->snake[g->length++] = (Point){i % COLS, i / COLS};
    assert(moveSnake(g) == ENDED && g->outcome == FULL && g->length == CELLS);
    puts("PASS  Classic rules, timing, turn queue, collisions, wrap, full-board win");
}

static void controls(void) {
    App a = freshApp();
    assert(hit(&a, 477, 325) == ACTION && hit(&a, 218, 290) == CENTER);
    assert(hit(&a, 0, 0) == NOTHING);
    press(&a, PREV_MODE);
    assert(a.g.mode == RUSH);
    press(&a, ACTION);
    press(&a, HARD);
    press(&a, NEXT_MODE);
    press(&a, WRAP);
    assert(a.g.speed == 1 && !a.g.wrap && a.g.mode == RUSH);
    advance(&a, 321);
    assert(a.g.msLeft == 59679);
    suspend(&a);
    advance(&a, 2537);
    assert(a.g.msLeft == 59679);
    press(&a, GUIDE);
    assert(a.panel == HELP);
    steer(&a, NORTH);
    assert(a.g.state == PAUSED);
    assert(hit(&a, 480, 86) == DISMISS);
    press(&a, DISMISS);
    press(&a, CENTER);
    assert(a.g.state == PLAYING);
    press(&a, RECORDS);
    assert(a.g.state == PAUSED && a.panel == SCORES);
    press(&a, DISMISS);
    press(&a, RESTART);
    press(&a, ACTION);
    for (int i = 1; i <= 4; i++) {
        a.g.food = (Point){12 + i, 10};
        assert(a.g.gold == (i == 4));
        advance(&a, 105);
    }
    assert(a.g.score == 60 && a.g.msLeft == 62580 && a.sound == BONUS);
    a.g.msLeft = 105;
    advance(&a, 105);
    assert(a.g.outcome == TIME_UP && a.g.msLeft == 0);
    press(&a, AUDIO);
    assert(!a.p.sound);
    press(&a, NEXT_MODE);
    press(&a, NEXT_MODE);
    assert(a.g.mode == TRAIL && !enabled(&a, NEXT_STAGE) && !enabled(&a, WRAP));
    press(&a, ACTION);
    a.g.snake[0] = (Point){4, 5};
    advance(&a, 105);
    assert(a.g.outcome == STONE);
    puts("PASS  Click targets, mode changes, pause, timer, bonus, stage locks and rocks");
}

/* Flood-fill each map, then simulate real games with a simple route planner.
   No teleports, food changes or other game-state edits during these runs. */
static int cell(Point p) {
    return p.y * COLS + p.x;
}
static int flood(const Game *g, int *dist, bool blockBody) {
    Point q[CELLS];
    int start = 0, n = 0;
    for (int i = 0; i < CELLS; i++)
        dist[i] = -1;
    if (blockBody)
        for (int i = 1; i < g->length; i++)
            dist[cell(g->snake[i])] = -2;
    Point root = blockBody ? g->food : g->snake[0];
    q[n++] = root;
    dist[cell(root)] = 0;
    while (start < n) {
        Point p = q[start++];
        for (int k = 0; k < 4; k++) {
            Point v = {p.x + delta[k].x, p.y + delta[k].y};
            if (v.x < 0 || v.x >= COLS || v.y < 0 || v.y >= ROWS || g->stone[v.y][v.x] ||
                dist[cell(v)] != -1)
                continue;
            dist[cell(v)] = dist[cell(p)] + 1;
            q[n++] = v;
        }
    }
    return n;
}
static bool pilot(App *a) {
    int dist[CELLS];
    int moves = 0;
    press(a, ACTION);
    while (a->g.state == PLAYING && moves++ < 2000) {
        Game *g = &a->g;
        assert(!g->stone[g->food.y][g->food.x]);
        for (int i = 0; i < g->length; i++)
            assert(cell(g->food) != cell(g->snake[i]));
        flood(g, dist, true);
        Point h = g->snake[0];
        if (dist[cell(h)] <= 0)
            return false;
        for (int k = 0; k < 4; k++) {
            Point v = {h.x + delta[k].x, h.y + delta[k].y};
            if (v.x >= 0 && v.x < COLS && v.y >= 0 && v.y < ROWS && dist[cell(v)] == dist[cell(h)] - 1) {
                steer(a, (Direction)k);
                break;
            }
        }
        advance(a, (unsigned)g->tickMs);
    }
    return a->g.outcome == CLEARED;
}
static void trail(void) {
    int dist[CELLS];
    App a = freshApp();
    press(&a, NEXT_MODE);
    for (int speed = 0; speed < SPEEDS; speed++) {
        press(&a, (Button)(EASY + speed));
        for (int stage = 0; stage < STAGES; stage++) {
            assert(a.g.stage == stage);
            int count = flood(&a.g, dist, false);
            if (count != a.g.freeCapacity)
                fprintf(stderr, "%s reachable %d of %d\n", course[stage], count, a.g.freeCapacity);
            assert(count == a.g.freeCapacity);
            bool solved = false;
            for (int i = 0; i < 40 && !solved; i++) {
                press(&a, RESTART);
                solved = pilot(&a);
            }
            assert(solved && *bestFor(&a.p) == 10 * goals[stage]);
            assert(a.p.cleared[speed] == stage + 1 && a.g.score == 10 * goals[stage]);
            render(&a);
            if (stage < STAGES - 1)
                press(&a, ACTION);
            else
                press(&a, RESTART);
        }
    }
    puts("PASS  All free cells connected and all 5 Trail stages cleared at all 3 speeds");
}
static void storageTest(void) {
    char dir[] = "/tmp/snake-grove-test-XXXXXX", old[4096];
    assert(getcwd(old, sizeof old) && mkdtemp(dir) && !chdir(dir));
    Storage s;
    Profile p;
    assert(openStorage(&s, &p));
    p.mode = TRAIL;
    p.speed = 2;
    p.cleared[2] = 5;
    p.stage = 4;
    p.wrap = true;
    p.sound = false;
    for (int i = 0; i < MODES; i++)
        for (int j = 0; j < SPEEDS; j++)
            for (int k = 0; k < (i == TRAIL ? STAGES : 2); k++)
                p.best[i][j][k] = i * 100 + j * 10 + k;
    assert(storeProfile(&s, &p));
    Profile readback;
    for (int i = 0; i < 2; i++) {
        if (i) {
            FILE *bad = fopen(s.path, "wb");
            assert(bad);
            fputs("{\"version\":1,\"mode\":", bad);
            fclose(bad);
        }
        assert(openStorage(&s, &readback));
        assert(!memcmp(readback.best, p.best, sizeof p.best) && readback.speed == p.speed);
        assert(readback.stage == 4 && readback.mode == TRAIL && readback.wrap && !readback.sound);
        assert(readback.cleared[2] == 5);
    }
    FILE *f = fopen("legacy.json", "wb+");
    assert(f);
    fputs("{\"Easy-walls\": 80, \"Normal-wrap\": 130, \"Hard-walls\": 20}", f);
    rewind(f);
    assert(readProfile(f, &readback));
    fclose(f);
    assert(readback.best[CLASSIC][0][0] == 80 && readback.best[CLASSIC][1][1] == 130 &&
           readback.best[CLASSIC][2][0] == 20 && readback.best[RUSH][2][0] == 0);
    remove("legacy.json");
    remove(s.path);
    remove("highscores.json.bak");
    assert(!chdir(old) && !rmdir(dir));
    puts("PASS  27 records, settings, progress, backup recovery and original JSON compatibility");
}
static void visuals(void) {
    App a = freshApp();
    for (int i = 1; i <= FINISH; i++) {
        Wave w;
        makeWave(&w, (Sound)i);
        assert(!memcmp(w.bytes, "RIFF", 4) && !memcmp(w.bytes + 8, "WAVE", 4));
        assert(w.bytes[40] || w.bytes[41]);
    }
    unsigned seed = 23;
    for (int i = 0; i < 2500; i++) {
        seed = seed * 1664525u + 1013904223u;
        if (i % 7 == 0)
            press(&a, (Button)(1 + seed % (CONTROL_COUNT - 1)));
        if (i % 11 == 0 && a.panel != MAIN)
            press(&a, DISMISS);
        if (a.g.state == FINISHED)
            press(&a, ACTION);
        if (i % 2 == 0)
            steer(&a, (Direction)(seed >> 30));
        advance(&a, seed % 275);
        if (i % 7 == 0)
            render(&a);
        assert(a.g.length >= 3 && a.g.length <= CELLS && a.g.queued <= 2);
    }
    puts("PASS  Audio buffers and randomized input/renderer stress test");
}
int main(void) {
    landscape();
    rules();
    controls();
    trail();
    storageTest();
    visuals();
    return 0;
}
