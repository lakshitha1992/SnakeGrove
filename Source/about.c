#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <shellapi.h>
#include <winhttp.h>
#include <string.h>
#include "about.h"
#include "version.h"
#include "update.h"
#include "cJSON.h"

enum { DOWNLOAD = 201, EMAIL, LICENSE_KEY, STATUS_TEXT, CHECK_UPDATE };
enum { UNAVAILABLE, INVALID_LICENSE, VALID_LICENSE };

static DWORD licenseResult(char *reply, DWORD size) {
    if (memchr(reply, 0, size)) return UNAVAILABLE;
    reply[size] = 0;
    cJSON *json = cJSON_ParseWithOpts(reply, NULL, 1);
    cJSON *valid = cJSON_GetObjectItemCaseSensitive(json, "valid");
    DWORD result = cJSON_IsTrue(valid) ? VALID_LICENSE :
                   cJSON_IsFalse(valid) ? INVALID_LICENSE : UNAVAILABLE;
    cJSON_Delete(json);
    return result;
}

static DWORD WINAPI checkLicense(void *payload) {
    char *body = payload;
    DWORD length = (DWORD)strlen(body), result = UNAVAILABLE;
    HINTERNET session = WinHttpOpen(L"SnakeGrove/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                    NULL, NULL, 0);
    HINTERNET host = NULL, request = NULL;
    DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER, status, bytes = sizeof status;
    char reply[65537];
    DWORD used = 0, count;
    if (!session || !WinHttpSetTimeouts(session, 10000, 10000, 10000, 10000)) goto done;
    host = WinHttpConnect(session, L"pulseware.online", INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!host) goto done;
    request = WinHttpOpenRequest(host, L"POST", L"/api/verify?product=8", NULL,
                                 NULL, NULL, WINHTTP_FLAG_SECURE);
    if (!request ||
        !WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof policy) ||
        !WinHttpSendRequest(request, L"Content-Type: application/json\r\n", (DWORD)-1,
                            body, length, length, 0) ||
        !WinHttpReceiveResponse(request, NULL) ||
        !WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             NULL, &status, &bytes, NULL) || status < 200 || status >= 300)
        goto done;
    while (used < sizeof reply) {
        if (!WinHttpReadData(request, reply + used, sizeof reply - used, &count)) break;
        if (!count) {
            result = licenseResult(reply, used);
            break;
        }
        used += count;
    }
done:
    if (request) WinHttpCloseHandle(request);
    if (host) WinHttpCloseHandle(host);
    if (session) WinHttpCloseHandle(session);
    SecureZeroMemory(body, length);
    cJSON_free(body);
    return result;
}

static BOOL addField(HWND w, cJSON *obj, int id, const char *name) {
    WCHAR input[513];
    char utf8[2053];
    GetDlgItemTextW(w, id, input, 513);
    BOOL ok = input[0] && WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, input, -1,
                                               utf8, sizeof utf8, NULL, NULL) &&
              cJSON_AddStringToObject(obj, name, utf8);
    SecureZeroMemory(input, sizeof input);
    SecureZeroMemory(utf8, sizeof utf8);
    return ok;
}

static void busy(HWND w, BOOL value) {
    EnableWindow(GetDlgItem(w, EMAIL), !value);
    EnableWindow(GetDlgItem(w, LICENSE_KEY), !value);
    EnableWindow(GetDlgItem(w, IDOK), !value);
}

// A single modal dialog owns the thread handle. The worker never accesses the window.
static INT_PTR CALLBACK aboutDialog(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    static HANDLE worker;
    static ULONGLONG started;
    (void)lp;
    if (msg == WM_INITDIALOG) {
        SendDlgItemMessageW(w, EMAIL, EM_SETLIMITTEXT, 320, 0);
        SendDlgItemMessageW(w, LICENSE_KEY, EM_SETLIMITTEXT, 512, 0);
        SetDlgItemTextA(w, 211, "Snake Grove  " GAME_VERSION "   /   Pulseware");
        SetFocus(GetDlgItem(w, EMAIL));
        return FALSE;
    }
    if (msg == WM_TIMER && worker) {
        DWORD result = UNAVAILABLE;
        if (WaitForSingleObject(worker, 0) == WAIT_OBJECT_0)
            GetExitCodeThread(worker, &result);
        else if (GetTickCount64() - started < 10000) return TRUE;
        CloseHandle(worker);
        worker = NULL;
        KillTimer(w, 1);
        busy(w, FALSE);
        SetDlgItemTextW(w, STATUS_TEXT, result == VALID_LICENSE ? L"License verified." :
            result == INVALID_LICENSE ? L"Invalid license. Check your email and key." :
            L"License service unavailable. Try again later.");
        return TRUE;
    }
    if (msg == WM_DESTROY) {
        if (worker) CloseHandle(worker);
        worker = NULL;
    }
    if (msg != WM_COMMAND) return FALSE;
    switch (LOWORD(wp)) {
    case IDCANCEL:
        EndDialog(w, 0);
        return TRUE;
    case CHECK_UPDATE:
        EndDialog(w, CHECK_UPDATE);
        return TRUE;
    case DOWNLOAD:
        if ((INT_PTR)ShellExecuteW(w, L"open",
                L"https://pulseware.online/snake-grove",
                                   NULL, NULL, SW_SHOWNORMAL) <= 32)
            MessageBoxW(w, L"Could not open your browser.", L"Snake Grove", MB_OK);
        return TRUE;
    case EMAIL:
    case LICENSE_KEY:
        if (HIWORD(wp) == EN_CHANGE)
            SetDlgItemTextW(w, STATUS_TEXT, L"Optional. You can play offline.");
        return TRUE;
    case IDOK: {
        if (worker) return TRUE;
        cJSON *obj = cJSON_CreateObject();
        BOOL ok = obj && addField(w, obj, EMAIL, "email") &&
                         addField(w, obj, LICENSE_KEY, "key");
        char *body = ok ? cJSON_PrintUnformatted(obj) : NULL;
        cJSON_Delete(obj);
        started = GetTickCount64();
        if (body && SetTimer(w, 1, 100, NULL))
            worker = CreateThread(NULL, 0, checkLicense, body, 0, NULL);
        if (!worker) {
            KillTimer(w, 1);
            if (body) cJSON_free(body);
            SetDlgItemTextW(w, STATUS_TEXT, ok ? L"Could not start verification." :
                                               L"Enter both email and license key.");
        } else {
            SetFocus(GetDlgItem(w, IDCANCEL));
            busy(w, TRUE);
            SetDlgItemTextW(w, STATUS_TEXT, L"Checking license...");
        }
        return TRUE;
    }
    }
    return FALSE;
}

void showAbout(HWND owner) {
    if (DialogBoxParamW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(200), owner, aboutDialog, 0) == CHECK_UPDATE)
        checkUpdates(owner, TRUE);
}
