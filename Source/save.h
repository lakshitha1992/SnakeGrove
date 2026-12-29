#ifndef GROVE_SAVE_H
#define GROVE_SAVE_H
#include "game.h"
#include <stdio.h>
#include <wchar.h>

#ifdef _WIN32
typedef wchar_t PathChar;
#else
typedef char PathChar;
#endif
typedef struct {
    PathChar path[1024];
} Storage;
bool readProfile(FILE *f, Profile *out);
bool writeProfile(FILE *f, const Profile *p);
bool openStorage(Storage *s, Profile *p);
bool storeProfile(const Storage *s, const Profile *p);
#endif
