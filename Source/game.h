#ifndef GROVE_GAME_H
#define GROVE_GAME_H
#include <stdbool.h>
#include <stdint.h>

enum { COLS = 24, ROWS = 20, CELLS = COLS * ROWS, STAGES = 5, SPEEDS = 3 };
typedef enum { CLASSIC, TRAIL, RUSH, MODES } Mode;
typedef enum { EAST, SOUTH, WEST, NORTH } Direction;
typedef enum { READY, PLAYING, PAUSED, FINISHED } State;
typedef enum { NONE, EDGE, BODY, STONE, TIME_UP, CLEARED, FULL } Outcome;
typedef enum { STEP, ATE, GOLDEN, ENDED } Event;
typedef struct {
    int x, y;
} Point;
typedef struct {
    Mode mode;
    int speed, stage;
    bool wrap, sound;
    int best[MODES][SPEEDS][STAGES]; /* Last index is stage or wall setting. */
    int cleared[SPEEDS];
} Profile;
typedef struct {
    Point snake[CELLS], food;
    int length, score, freeCapacity;
    bool stone[ROWS][COLS];
    Direction heading, turns[2];
    int queued;
    Mode mode;
    int speed, stage, msLeft, tickMs;
    bool wrap, gold, record;
    State state;
    Outcome outcome;
    uint32_t rng;
} Game;

extern const char *const modeName[MODES], *const speedName[SPEEDS], *const course[STAGES];
extern const int goals[STAGES], speedMs[SPEEDS];
extern const Point delta[4];
Profile defaults(void);
int *bestFor(Profile *p);
void reset(Game *g, const Profile *p, uint32_t seed);
bool turn(Game *g, Direction d);
Event moveSnake(Game *g);
bool updateRecords(Profile *p, Game *g);
#endif
