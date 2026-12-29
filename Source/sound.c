#include "sound.h"
#include <math.h>
#include <string.h>

static void put16(unsigned char *dest, unsigned v) {
    dest[0] = (unsigned char)v;
    dest[1] = (unsigned char)(v >> 8);
}
static void put32(unsigned char *dest, unsigned v) {
    put16(dest, v);
    put16(dest + 2, v >> 16);
}
/* Short monophonic chimes, rendered once into persistent PCM buffers. */
void makeWave(Wave *wav, Sound s) {
    static const int pitches[][7] = {{0},
                                     {590, 0},
                                     {392, 523, 784, 0},
                                     {880, 1319, 0},
                                     {784, 988, 1175, 1568, 0},
                                     {330, 247, 196, 147, 0},
                                     {523, 659, 784, 1047, 988, 1319, 0},
                                     {659, 784, 523, 0}};
    static const int noteMs[] = {0, 35, 61, 45, 62, 93, 98, 125};
    int perNote = noteMs[s] * RATE / 1000;
    unsigned char *p = wav->bytes;
    unsigned count = 0;
    for (int i = 0; pitches[s][i]; i++) {
        for (int j = 0; j < perNote && count < TONE_CAPACITY; j++) {
            double u = (double)j / perNote, phase = 6.28318530718 * pitches[s][i] * j / RATE;
            double env = fmin(1.0, u * 12) * (1.0 - u);
            int v = (int)(5400 * env * (sin(phase) + .21 * sin(phase * 3) + .16 * sin(phase * 2)));
            put16(p + 44 + 2 * count++, (unsigned)v);
        }
    }
    memcpy(p, "RIFF", 4);
    put32(p + 4, 36 + count * 2);
    memcpy(p + 8, "WAVEfmt ", 8);
    put32(p + 16, 16);
    put16(p + 20, 1);
    put16(p + 22, 1);
    put32(p + 24, RATE);
    put32(p + 28, RATE * 2);
    put16(p + 32, 2);
    put16(p + 34, 16);
    memcpy(p + 36, "data", 4);
    put32(p + 40, count * 2);
}
