#include "app.h"

const Rect buttons[CONTROL_COUNT] = {
    [RECORDS] = {454, 24, 30, 28},     [AUDIO] = {491, 24, 30, 28},
    [GUIDE] = {528, 24, 30, 28},       [FULLSCREEN] = {565, 24, 30, 28},
    [PREV_MODE] = {426, 141, 23, 26},  [NEXT_MODE] = {559, 141, 23, 26},
    [EASY] = {426, 234, 47, 24},       [NORMAL] = {476, 234, 56, 24},
    [HARD] = {535, 234, 47, 24},       [WALLS] = {426, 280, 76, 24},
    [WRAP] = {506, 280, 76, 24},       [PREV_STAGE] = {426, 175, 19, 19},
    [NEXT_STAGE] = {563, 175, 19, 19}, [ACTION] = {426, 318, 119, 35},
    [RESTART] = {550, 318, 32, 35},    [DISMISS] = {470, 73, 24, 24},
    [ABOUT_GAME] = {382, 24, 65, 28}, [CENTER] = {137, 285, 170, 28}};

void initApp(App *a, const Profile *p, uint32_t seed) {
    *a = (App){.p = *p, .eventAge = 999};
    reset(&a->g, p, seed);
}
static void fresh(App *a) {
    reset(&a->g, &a->p, a->g.rng + 0x9e3779b9u + a->age);
    a->stepClock = 0;
    a->eventAge = 999;
}
static bool configurable(const App *a) {
    return a->g.state == READY || a->g.state == FINISHED;
}
bool enabled(const App *a, Button b) {
    if (b <= NOTHING || b >= CONTROL_COUNT)
        return false;
    if (a->panel != MAIN)
        return b == DISMISS;
    switch (b) {
    case DISMISS:
        return false;
    case CENTER:
        return a->g.state != PLAYING && (a->g.state != READY || a->g.mode != TRAIL);
    case PREV_STAGE:
        return configurable(a) && a->p.mode == TRAIL && a->p.stage > 0;
    case NEXT_STAGE:
        return configurable(a) && a->p.mode == TRAIL && a->p.stage < STAGES - 1 &&
               a->p.stage < a->p.cleared[a->p.speed];
    case WRAP:
    case WALLS:
        return configurable(a) && a->p.mode != TRAIL;
    case EASY:
    case NORMAL:
    case HARD:
    case PREV_MODE:
    case NEXT_MODE:
        return configurable(a);
    default:
        return true;
    }
}
Rect buttonRect(const App *a, Button b) {
    Rect r = buttons[b];
    if (b == CENTER && a->g.state != READY)
        r.y = 259;
    return r;
}
Button hit(const App *a, int x, int y) {
    for (int i = 1; i < CONTROL_COUNT; i++) {
        Rect r = buttonRect(a, (Button)i);
        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h && enabled(a, (Button)i))
            return (Button)i;
    }
    return NOTHING;
}
void suspend(App *a) {
    if (a->g.state == PLAYING)
        a->g.state = PAUSED;
}
static void begin(App *a) {
    a->g.state = PLAYING;
    a->stepClock = 0;
    a->sound = START;
}
void press(App *a, Button b) {
    if (!enabled(a, b))
        return;
    Profile *p = &a->p;
    Game *g = &a->g;
    a->sound = CLICK;
    switch (b) {
    case RECORDS:
    case GUIDE:
        suspend(a);
        a->panel = (b == RECORDS ? SCORES : HELP);
        break;
    case DISMISS:
        a->panel = MAIN;
        break;
    case AUDIO:
        p->sound = !p->sound;
        a->dirty = true;
        break;
    case FULLSCREEN:
        a->fullscreen = !a->fullscreen;
        break;
    case RESTART:
        fresh(a);
        break;
    case PREV_MODE:
    case NEXT_MODE:
        p->mode = (Mode)((p->mode + (b == NEXT_MODE ? 1 : MODES - 1)) % MODES);
        fresh(a);
        a->dirty = true;
        break;
    case EASY:
    case NORMAL:
    case HARD:
        p->speed = (int)b - EASY;
        if (p->stage > p->cleared[p->speed])
            p->stage = p->cleared[p->speed];
        fresh(a);
        a->dirty = true;
        break;
    case WALLS:
    case WRAP:
        p->wrap = (b == WRAP);
        fresh(a);
        a->dirty = true;
        break;
    case NEXT_STAGE:
    case PREV_STAGE:
        p->stage += b == NEXT_STAGE ? 1 : -1;
        fresh(a);
        a->dirty = true;
        break;
    case CENTER:
    case ACTION:
        if (g->state == PLAYING) {
            suspend(a);
            break;
        }
        if (g->state == FINISHED) {
            if (g->outcome == CLEARED && p->stage + 1 < STAGES) {
                p->stage++;
                a->dirty = true;
                fresh(a); /* Let the player inspect the new stage first. */
                break;
            }
            fresh(a);
        }
        begin(a);
        break;
    default:
        break;
    }
}

void steer(App *a, Direction d) {
    Game *g = &a->g;
    if (a->panel != MAIN || g->state == FINISHED)
        return;
    if (g->state != PLAYING)
        begin(a);
    turn(g, d);
}

/* Elapsed time is active time. Expiry takes priority over a simultaneous move. */
void advance(App *a, unsigned elapsed) {
    a->age += elapsed;
    if (a->eventAge < 1000 && a->g.state != PAUSED)
        a->eventAge += (int)elapsed;
    Game *g = &a->g;
    while (g->state == PLAYING && elapsed) {
        unsigned until = (unsigned)g->tickMs - a->stepClock;
        unsigned dt = elapsed < until ? elapsed : until;
        elapsed -= dt;
        if (g->mode == RUSH && (g->msLeft -= (int)dt) <= 0) {
            g->msLeft = 0;
            g->state = FINISHED;
            g->outcome = TIME_UP;
            a->sound = FINISH;
            break;
        }
        a->stepClock += dt;
        if (a->stepClock < (unsigned)g->tickMs)
            break;
        a->stepClock = 0;
        Event ev = moveSnake(g);
        if (ev == STEP)
            continue;
        if (updateRecords(&a->p, g))
            a->dirty = true;
        if (ev == ENDED)
            a->sound = (g->outcome == FULL || g->outcome == CLEARED) ? VICTORY : CRASH;
        else {
            a->eventAge = 0;
            a->effect = g->snake[0];
            a->bonus = ev == GOLDEN;
            a->sound = a->bonus ? BONUS : BITE;
        }
    }
}
