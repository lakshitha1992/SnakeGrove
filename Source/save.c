#include "save.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <errno.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <io.h>
#define fileOpen _wfopen
#define LIT(t) L##t
#define pathLen wcslen
#define pathAdd wcscat
#define pathCopy wcscpy
#else
#include <unistd.h>
#define fileOpen fopen
#define LIT(t) t
#define pathLen strlen
#define pathAdd strcat
#define pathCopy strcpy
#endif

static void recordKey(char *key, int mode, int speed, int index) {
    if (mode == TRAIL)
        snprintf(key, 48, "%s-trail-%d", speedName[speed], index + 1);
    else
        snprintf(key, 48, "%s-%s%s", speedName[speed], mode == RUSH ? "rush-" : "",
                 index ? "wrap" : "walls");
}
static void skip(char **s) {
    while (isspace((unsigned char)**s))
        ++*s;
}
/* The original game used a flat object of non-negative integer scores.
   Parse that small JSON subset into a temporary profile before committing. */
bool readProfile(FILE *f, Profile *out) {
    char buf[8192], *cur = buf;
    size_t len = fread(buf, 1, sizeof buf - 1, f);
    if (!len || ferror(f) || len == sizeof buf - 1 || memchr(buf, 0, len))
        return false;
    buf[len] = 0;
    Profile p = defaults();
    bool known = false;
    skip(&cur);
    if (*cur++ != '{')
        return false;
    for (;;) {
        skip(&cur);
        if (*cur++ != '"')
            return false;
        char *key = cur, *end = strchr(cur, '"');
        if (!end || end - key > 60)
            return false;
        *end = 0;
        cur = end + 1;
        skip(&cur);
        if (*cur++ != ':')
            return false;
        skip(&cur);
        if (!isdigit((unsigned char)*cur))
            return false;
        long v = strtol(cur, &end, 10);
        if (v > 1000000)
            return false;
        cur = end;
        if (!strcmp(key, "version")) {
            if (v != 1)
                return false;
            known = true;
        } else if (!strcmp(key, "mode") && v < MODES)
            p.mode = (Mode)v;
        else if (!strcmp(key, "speed") && v < SPEEDS)
            p.speed = (int)v;
        else if (!strcmp(key, "stage") && v < STAGES)
            p.stage = (int)v;
        else if (!strcmp(key, "sound"))
            p.sound = v != 0;
        else if (!strcmp(key, "wrap"))
            p.wrap = v != 0;
        else {
            for (int i = 0; i < SPEEDS; i++) {
                char name[48];
                snprintf(name, sizeof name, "%s-cleared", speedName[i]);
                if (!strcmp(key, name) && v <= STAGES)
                    p.cleared[i] = (int)v;
                for (int m = 0; m < MODES; m++)
                    for (int j = 0; j < (m == TRAIL ? STAGES : 2); j++) {
                        recordKey(name, m, i, j);
                        if (!strcmp(name, key)) {
                            p.best[m][i][j] = (int)v;
                            known = true;
                        }
                    }
            }
        }
        skip(&cur);
        if (*cur == '}') {
            cur++;
            break;
        }
        if (*cur++ != ',')
            return false;
    }
    skip(&cur);
    if (*cur || !known)
        return false;
    if (p.stage > p.cleared[p.speed])
        p.stage = p.cleared[p.speed];
    *out = p;
    return true;
}

bool writeProfile(FILE *f, const Profile *p) {
    fprintf(f,
            "{\n  \"version\": 1,\n  \"mode\": %d,\n  \"speed\": %d,\n  \"stage\": %d,"
            "\n  \"sound\": %d,\n  \"wrap\": %d",
            p->mode, p->speed, p->stage, p->sound, p->wrap);
    for (int i = 0; i < SPEEDS; i++) {
        fprintf(f, ",\n  \"%s-cleared\": %d", speedName[i], p->cleared[i]);
        for (int m = 0; m < MODES; m++)
            for (int j = 0; j < (m == TRAIL ? STAGES : 2); j++) {
                char name[48];
                recordKey(name, m, i, j);
                fprintf(f, ",\n  \"%s\": %d", name, p->best[m][i][j]);
            }
    }
    fputs("\n}\n", f);
    return !ferror(f);
}

static bool loadPath(const PathChar *path, Profile *p) {
    FILE *f = fileOpen(path, LIT("rb"));
    if (!f)
        return false;
    bool ok = readProfile(f, p);
    fclose(f);
    return ok;
}
static bool commit(const PathChar *file, const Profile *p) {
    PathChar tmp[1050];
    pathCopy(tmp, file);
    pathAdd(tmp, LIT(".tmp"));
    FILE *f = fileOpen(tmp, LIT("wb"));
    if (!f)
        return false;
    bool ok = writeProfile(f, p) && fflush(f) == 0;
#ifdef _WIN32
    ok = ok && _commit(_fileno(f)) == 0;
#else
    ok = ok && fsync(fileno(f)) == 0;
#endif
    if (fclose(f) != 0)
        ok = false;
#ifdef _WIN32
    if (ok && MoveFileExW(tmp, file, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return true;
    DeleteFileW(tmp);
#else
    if (ok && rename(tmp, file) == 0)
        return true;
    remove(tmp);
#endif
    return false;
}
bool storeProfile(const Storage *s, const Profile *p) {
    if (!*s->path || pathLen(s->path) >= 1024)
        return false;
    if (!commit(s->path, p))
        return false;
    PathChar backup[1040];
    pathCopy(backup, s->path);
    pathAdd(backup, LIT(".bak"));
    commit(backup, p);
    return true;
}
bool openStorage(Storage *s, Profile *p) {
    *p = defaults();
    *s = (Storage){0};
#ifdef _WIN32
    wchar_t dir[MAX_PATH];
    if (FAILED(SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA | CSIDL_FLAG_CREATE, NULL, 0, dir)))
        return false;
    wcscpy(s->path, dir);
    wcscat(s->path, L"\\SnakeGrove");
    if (!CreateDirectoryW(s->path, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) {
        *s->path = 0;
        return false;
    }
    wcscat(s->path, L"\\highscores.json");
#else
    strcpy(s->path, "highscores.json");
#endif
    if (loadPath(s->path, p))
        return true;
    PathChar backup[1040];
    pathCopy(backup, s->path);
    pathAdd(backup, LIT(".bak"));
    if (!loadPath(backup, p)) {
#ifdef _WIN32
        wchar_t old[1100];
        DWORD n = GetModuleFileNameW(NULL, old, 1024);
        if (n > 0 && n < 1024) {
            wchar_t *slash = wcsrchr(old, L'\\');
            if (slash) {
                wcscpy(slash + 1, L"highscores.json");
                Profile legacy;
                if (loadPath(old, &legacy))
                    memcpy(p->best[CLASSIC], legacy.best[CLASSIC], sizeof p->best[CLASSIC]);
            }
        }
#endif
    }
    return storeProfile(s, p);
}
