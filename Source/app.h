#ifndef GROVE_APP_H
#define GROVE_APP_H
#include "game.h"
enum { WIDTH = 640, HEIGHT = 400, TILE = 14, BX = 54, BY = 80, BW = TILE * COLS, BH = TILE * ROWS };
typedef enum { MAIN, SCORES, HELP } Panel;
typedef enum {
    NOTHING,
    RECORDS,
    AUDIO,
    GUIDE,
    FULLSCREEN,
    PREV_MODE,
    NEXT_MODE,
    EASY,
    NORMAL,
    HARD,
    WALLS,
    WRAP,
    PREV_STAGE,
    NEXT_STAGE,
    ACTION,
    RESTART,
    DISMISS,
    ABOUT_GAME,
    CENTER,
    CONTROL_COUNT
} Button;
typedef enum { SILENCE, CLICK, START, BITE, BONUS, CRASH, VICTORY, FINISH } Sound;
typedef struct {
    int x, y, w, h;
} Rect;

typedef struct {
    Profile p;
    Game g;
    Panel panel;
    Button hover;
    Sound sound;
    bool dirty, failed, fullscreen;
    unsigned age, stepClock;
    int eventAge;
    Point effect;
    bool bonus;
} App;

extern const Rect buttons[CONTROL_COUNT];
Rect buttonRect(const App *a, Button b);
void initApp(App *a, const Profile *p, uint32_t seed);
bool enabled(const App *a, Button b);
Button hit(const App *a, int x, int y);
void press(App *a, Button b);
void steer(App *a, Direction d);
void suspend(App *a);
void advance(App *a, unsigned elapsed);
#endif
