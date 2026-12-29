#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#include <wincrypt.h>
#include <stdio.h>
#include <string.h>
#include "cJSON.h"
#include "update.h"
#include "version.h"

#define REPO L"/lakshitha1992/SnakeGrove"
enum { FAILED_CHECK, CURRENT, AVAILABLE };
static HANDLE checker;
static BOOL manualCheck, restart;
static char tag[24], digest[65];
static WCHAR original[MAX_PATH], staged[MAX_PATH], backup[MAX_PATH];

// Only stable vMajor.Minor.Patch tags are accepted as URL components.
static BOOL versionNumber(const char *s, ULONGLONG *value) {
    *value = 0;
    if (!s || *s++ != 'v') return FALSE;
    for (int i = 0; i < 3; ++i) {
        if (*s < '0' || *s > '9') return FALSE;
        unsigned part = 0;
        do {
            part = part * 10 + (*s++ - '0');
            if (part > 65535) return FALSE;
        } while (*s >= '0' && *s <= '9');
        *value = (*value << 16) | part;
        if (i < 2 && *s++ != '.') return FALSE;
    }
    return !*s;
}

static DWORD releaseInfo(cJSON *json) {
    const char *name = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(json, "tag_name"));
    ULONGLONG latest, current;
    if (!versionNumber(name, &latest) || !versionNumber("v" GAME_VERSION, &current) ||
        strlen(name) >= sizeof tag) return FAILED_CHECK;
    if (latest <= current) return CURRENT;
    cJSON *asset;
    cJSON_ArrayForEach(asset, cJSON_GetObjectItemCaseSensitive(json, "assets")) {
        char *file = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(asset, "name"));
        if (!file || strcmp(file, "SnakeGrove.exe")) continue;
        char *hash = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(asset, "digest"));
        if (!hash || strncmp(hash, "sha256:", 7) || strlen(hash + 7) != 64 ||
            strspn(hash + 7, "0123456789abcdefABCDEF") != 64) return FAILED_CHECK;
        strcpy(tag, name);
        strcpy(digest, hash + 7);
        return AVAILABLE;
    }
    return FAILED_CHECK;
}

static BYTE *fetch(const WCHAR *host, const WCHAR *path, DWORD limit, DWORD *size) {
    HINTERNET session = WinHttpOpen(L"SnakeGrove/Windows", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                    NULL, NULL, 0);
    HINTERNET server = NULL, request = NULL;
    DWORD status, n = sizeof status, count, used = 0;
    ULONGLONG deadline = GetTickCount64() + 60000;
    BYTE *data = NULL;
    BOOL ok = FALSE;
    if (!session || !WinHttpSetTimeouts(session, 8000, 8000, 8000, 15000)) goto done;
    server = WinHttpConnect(session, host, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!server) goto done;
    request = WinHttpOpenRequest(server, L"GET", path, NULL, NULL, NULL,
                                 WINHTTP_FLAG_SECURE | WINHTTP_FLAG_REFRESH);
    if (!request || !WinHttpSendRequest(request, NULL, 0, NULL, 0, 0, 0) ||
        !WinHttpReceiveResponse(request, NULL) ||
        !WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             NULL, &status, &n, NULL) || status != 200) goto done;
    data = malloc(limit + 1);
    if (!data) goto done;
    while (used <= limit && GetTickCount64() < deadline &&
           WinHttpReadData(request, data + used, limit + 1 - used, &count)) {
        if (!count) {
            data[used] = 0;
            *size = used;
            ok = used > 0;
            break;
        }
        used += count;
    }
done:
    if (request) WinHttpCloseHandle(request);
    if (server) WinHttpCloseHandle(server);
    if (session) WinHttpCloseHandle(session);
    if (!ok) { free(data); return NULL; }
    return data;
}

static DWORD WINAPI query(void *unused) {
    (void)unused;
    DWORD size;
    BYTE *data = fetch(L"api.github.com", L"/repos" REPO L"/releases/latest", 512*1024, &size);
    if (!data) return FAILED_CHECK;
    cJSON *json = cJSON_ParseWithOpts((char *)data, NULL, 1);
    DWORD result = releaseInfo(json);
    cJSON_Delete(json);
    free(data);
    return result;
}

static BOOL matchesDigest(BYTE *data, DWORD size) {
    BYTE hash[32];
    DWORD len = sizeof hash;
    if (!CryptHashCertificate2(L"SHA256", 0, NULL, data, size, hash, &len) || len != 32)
        return FALSE;
    char hex[65];
    for (int i = 0; i < 32; ++i) sprintf(hex + 2*i, "%02x", hash[i]);
    return !_stricmp(hex, digest);
}

static DWORD WINAPI download(void *unused) {
    (void)unused;
    WCHAR path[160];
    swprintf(path, 160, REPO L"/releases/download/%hs/SnakeGrove.exe", tag);
    DWORD size, written;
    BYTE *data = fetch(L"github.com", path, 32*1024*1024, &size);
    if (!data) return FALSE;
    BOOL ok = FALSE;
    DWORD len = GetModuleFileNameW(NULL, original, MAX_PATH);
    if (len && len < MAX_PATH - 16 && matchesDigest(data, size)) {
        swprintf(staged, MAX_PATH, L"%ls.%lu.new", original, GetCurrentProcessId());
        swprintf(backup, MAX_PATH, L"%ls.previous", original);
        HANDLE out = CreateFileW(staged, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (out != INVALID_HANDLE_VALUE) {
            ok = WriteFile(out, data, size, &written, NULL) && written == size && FlushFileBuffers(out);
            CloseHandle(out);
            if (!ok) DeleteFileW(staged);
        }
    }
    free(data);
    return ok;
}

static INT_PTR CALLBACK progress(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    static HANDLE worker;
    (void)wp; (void)lp;
    if (msg == WM_INITDIALOG) {
        if (!SetTimer(w, 1, 100, NULL) || !(worker = CreateThread(NULL, 0, download, NULL, 0, NULL)))
            EndDialog(w, FALSE);
        return TRUE;
    }
    if (msg == WM_TIMER && WaitForSingleObject(worker, 0) == WAIT_OBJECT_0) {
        DWORD ok = FALSE;
        GetExitCodeThread(worker, &ok);
        CloseHandle(worker);
        KillTimer(w, 1);
        EndDialog(w, ok);
        return TRUE;
    }
    return msg == WM_CLOSE || msg == WM_COMMAND;
}

void checkUpdates(HWND owner, BOOL manual) {
    if (restart) return;
    if (!checker) checker = CreateThread(NULL, 0, query, NULL, 0, NULL);
    if (manual) {
        manualCheck = TRUE;
        SetWindowTextW(owner, L"Snake Grove - Checking for updates...");
        if (!checker) {
            manualCheck = FALSE;
            SetWindowTextW(owner, L"Snake Grove");
            MessageBoxW(owner, L"Could not start the update check.", L"Snake Grove", MB_ICONWARNING);
        }
    }
}

void pollUpdates(HWND owner, BOOL idle) {
    if (!checker || (!idle && !manualCheck) || WaitForSingleObject(checker, 0) != WAIT_OBJECT_0)
        return;
    DWORD result = FAILED_CHECK;
    GetExitCodeThread(checker, &result);
    CloseHandle(checker);
    checker = NULL;
    BOOL notify = manualCheck;
    manualCheck = FALSE;
    SetWindowTextW(owner, L"Snake Grove");
    if (result != AVAILABLE) {
        if (notify) MessageBoxW(owner, result == CURRENT ? L"Snake Grove is up to date." :
            L"Could not check for updates. Check your connection and try again later.",
            L"Snake Grove", MB_OK | MB_ICONINFORMATION);
        return;
    }
    WCHAR prompt[320];
    swprintf(prompt, 320, L"Snake Grove %hs is available. Update and restart now?\n\n"
             L"Your scores and settings will stay. Any current run will end.", tag);
    if (MessageBoxW(owner, prompt, L"Update available", MB_YESNO | MB_DEFBUTTON2 |
                    MB_ICONINFORMATION) != IDYES) return;
    if (DialogBoxParamW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(207), owner, progress, 0) != TRUE) {
        MessageBoxW(owner, L"Could not download, verify or save the update. Your game is unchanged.",
                    L"Snake Grove", MB_ICONWARNING);
        return;
    }
    restart = TRUE;
    PostMessageW(owner, WM_CLOSE, 0, 0);
}

static BOOL launch(void) {
    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi;
    si.cb = sizeof si;
    if (!CreateProcessW(original, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) return FALSE;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return TRUE;
}

// Run after profile saving and singleton release. Keep the prior executable for recovery.
void restartUpdatedGame(void) {
    if (!restart) return;
    if (MoveFileExW(original, backup, MOVEFILE_REPLACE_EXISTING)) {
        if (MoveFileW(staged, original)) {
            if (launch()) return;
            if (!MoveFileW(original, staged)) goto recovery;
        }
        if (!MoveFileW(backup, original)) goto recovery;
    }
    DeleteFileW(staged);
    MessageBoxW(NULL, L"Update failed. Check folder permissions and try again.", L"Snake Grove", MB_ICONWARNING);
    launch();
    return;
recovery:
    MessageBoxW(NULL, L"Could not restore the game. The prior version is saved beside it with the .previous suffix.",
                L"Snake Grove", MB_ICONERROR);
}
