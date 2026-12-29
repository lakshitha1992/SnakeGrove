#ifndef GROVE_SOUND_H
#define GROVE_SOUND_H
#include "app.h"
enum { RATE = 22050, TONE_CAPACITY = RATE, WAV_BYTES = 44 + 2 * TONE_CAPACITY };
typedef struct {
    unsigned char bytes[WAV_BYTES];
} Wave;
void makeWave(Wave *wav, Sound s);
#endif
