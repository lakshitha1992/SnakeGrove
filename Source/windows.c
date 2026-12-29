/* Platform adapter. The game, clock policy, pixels and audio synthesis are
   independent of Win32 so the same code can also be tested without a display. */
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include "pixel.h"
#include "save.h"
#include "sound.h"
#include "about.h"
#include "update.h"

static const wchar_t className[] = L"SnakeGrove.GameWindow.1";
static App app;
static Storage storage;
static Wave waves[FINISH + 1];
static ULONGLONG lastFrame;
static Rect viewport;
static WINDOWPLACEMENT windowed;
static HCURSOR hand, arrowCursor;
static bool tracking;
static HBRUSH bars;

static void layout(HWND w) {
    RECT r;
    GetClientRect(w, &r);
    int width = r.right, height = r.bottom;
    if (!width || !height) {
        viewport = (Rect){0};
        return;
    }
    int vw = small(width, height * WIDTH / HEIGHT);
    int vh = small(height, width * HEIGHT / WIDTH);
    viewport = (Rect){(width - vw) / 2, (height - vh) / 2, vw, vh};
}
static void paint(HWND w) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(w, &ps);
    Rect v = viewport;
    if (v.w > 0 && v.h > 0) {
        RECT client;
        GetClientRect(w, &client);
        RECT margins[] = {{0, 0, client.right, v.y},
                          {0, v.y + v.h, client.right, client.bottom},
                          {0, v.y, v.x, v.y + v.h},
                          {v.x + v.w, v.y, client.right, v.y + v.h}};
        for (int i = 0; i < 4; i++)
            if (!IsRectEmpty(&margins[i]))
                FillRect(dc, &margins[i], bars);
        BITMAPINFO info = {0};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = WIDTH;
        info.bmiHeader.biHeight = -HEIGHT;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        SetStretchBltMode(dc, COLORONCOLOR);
        StretchDIBits(dc, v.x, v.y, v.w, v.h, 0, 0, WIDTH, HEIGHT, screen, &info, DIB_RGB_COLORS,
                      SRCCOPY);
    }
    EndPaint(w, &ps);
}
static void windowMode(HWND w) {
    if (app.fullscreen) {
        windowed.length = sizeof windowed;
        GetWindowPlacement(w, &windowed);
        MONITORINFO mi = {.cbSize = sizeof mi};
        GetMonitorInfoW(MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST), &mi);
        RECT r = mi.rcMonitor;
        SetWindowLongPtrW(w, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(w, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED);
    } else {
        SetWindowLongPtrW(w, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        SetWindowPlacement(w, &windowed);
        SetWindowPos(w, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
    layout(w);
}
static Button mouseButton(int x, int y) {
    Rect v = viewport;
    if (x < v.x || y < v.y || x >= v.x + v.w || y >= v.y + v.h)
        return NOTHING;
    return hit(&app, (x - v.x) * WIDTH / v.w, (y - v.y) * HEIGHT / v.h);
}
static void finishFrame(HWND w) {
    if (app.dirty) {
        app.failed = !storeProfile(&storage, &app.p);
        app.dirty = false;
    }
    if (app.sound != SILENCE) {
        if (app.p.sound)
            PlaySoundW((LPCWSTR)waves[app.sound].bytes, NULL, SND_ASYNC | SND_MEMORY | SND_NODEFAULT);
        else
            PlaySoundW(NULL, NULL, 0);
        app.sound = SILENCE;
    }
    if (!enabled(&app, app.hover))
        app.hover = NOTHING;
    render(&app);
    InvalidateRect(w, NULL, FALSE);
}
static void tick(void) {
    ULONGLONG now = GetTickCount64(), dt = now - lastFrame;
    lastFrame = now;
    /* A sleep or long system stall should not kill a run. */
    if (dt > 500)
        suspend(&app);
    else
        advance(&app, (unsigned)dt);
}
static void keyDown(WPARAM k) {
    if (app.panel != MAIN) {
        if (k == VK_ESCAPE || k == VK_RETURN || k == VK_SPACE || k == 'H' || k == 'B' || k == VK_F1)
            press(&app, DISMISS);
        return;
    }
    switch (k) {
    case VK_UP:
    case 'W':
        steer(&app, NORTH);
        break;
    case VK_DOWN:
    case 'S':
        steer(&app, SOUTH);
        break;
    case VK_LEFT:
    case 'A':
        steer(&app, WEST);
        break;
    case VK_RIGHT:
    case 'D':
        steer(&app, EAST);
        break;
    case VK_SPACE:
    case VK_RETURN:
        press(&app, ACTION);
        break;
    case 'M':
        press(&app, AUDIO);
        break;
    case 'R':
        press(&app, RESTART);
        break;
    case 'B':
        press(&app, RECORDS);
        break;
    case 'H':
    case VK_F1:
        press(&app, GUIDE);
        break;
    case VK_F11:
        press(&app, FULLSCREEN);
        break;
    case VK_ESCAPE:
        if (app.g.state == PLAYING || app.g.state == PAUSED)
            press(&app, ACTION);
        else if (app.fullscreen)
            press(&app, FULLSCREEN);
        else if (app.g.state == FINISHED)
            press(&app, RESTART);
        break;
    case 'Q':
        press(&app, PREV_MODE);
        break;
    case 'E':
        press(&app, NEXT_MODE);
        break;
    case 'T':
        press(&app, app.p.wrap ? WALLS : WRAP);
        break;
    case '1':
    case '2':
    case '3':
        press(&app, (Button)(EASY + k - '1'));
        break;
    case VK_ADD:
    case VK_OEM_PLUS:
        press(&app, NEXT_STAGE);
        break;
    case VK_SUBTRACT:
    case VK_OEM_MINUS:
        press(&app, PREV_STAGE);
        break;
    }
}
static LRESULT CALLBACK handleWindow(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        lastFrame = GetTickCount64();
        if (!SetTimer(w, 1, 16, NULL))
            return -1;
        return 0;
    case WM_TIMER:
        if (IsWindowEnabled(w) && !IsIconic(w))
            pollUpdates(w, app.panel == MAIN && (app.g.state == READY || app.g.state == FINISHED));
        if (!IsIconic(w)) {
            tick();
            finishFrame(w);
        } else
            lastFrame = GetTickCount64();
        return 0;
    case WM_PAINT:
        paint(w);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *info = (MINMAXINFO *)lp;
        info->ptMinTrackSize.x = WIDTH + 24;
        info->ptMinTrackSize.y = HEIGHT + 52;
        return 0;
    }
    case WM_SIZE:
        layout(w);
        if (wp == SIZE_MINIMIZED)
            suspend(&app);
        InvalidateRect(w, NULL, FALSE);
        return 0;
    case WM_DPICHANGED: {
        if (!app.fullscreen) {
            RECT *r = (RECT *)lp;
            SetWindowPos(w, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
        return 0;
    }
    case WM_KILLFOCUS:
    case WM_ENTERSIZEMOVE:
    case WM_ENTERMENULOOP:
        suspend(&app);
        finishFrame(w);
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) {
            SetCursor(app.hover != NOTHING ? hand : arrowCursor);
            return TRUE;
        }
        break;
    case WM_MOUSEMOVE:
        if (!tracking) {
            TRACKMOUSEEVENT ev = {sizeof ev, TME_LEAVE, w, 0};
            tracking = TrackMouseEvent(&ev) != 0;
        }
        app.hover = mouseButton(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        SetCursor(app.hover == NOTHING ? arrowCursor : hand);
        return 0;
    case WM_MOUSELEAVE:
        tracking = false;
        app.hover = NOTHING;
        return 0;
    case WM_LBUTTONDOWN: {
        bool wasFull = app.fullscreen;
        tick();
        Button b = mouseButton(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (b == ABOUT_GAME) showAbout(w);
        else press(&app, b);
        if (wasFull != app.fullscreen)
            windowMode(w);
        finishFrame(w);
        return 0;
    }
    case WM_KEYDOWN: {
        if (lp & (1L << 30))
            return 0; /* Keep held keys out of the turn queue. */
        bool wasFull = app.fullscreen;
        tick();
        if (wp == VK_F2 && app.panel == MAIN) showAbout(w);
        else keyDown(wp);
        app.hover = NOTHING;
        if (wasFull != app.fullscreen)
            windowMode(w);
        finishFrame(w);
        return 0;
    }
    case WM_DESTROY:
        KillTimer(w, 1);
        if (app.dirty || app.failed)
            storeProfile(&storage, &app.p);
        PlaySoundW(NULL, NULL, 0);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev;
    (void)cmd;
    HANDLE singleton = CreateMutexW(NULL, FALSE, L"Local\\SnakeGrove.Game.1");
    if (singleton && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND old = FindWindowW(className, NULL);
        if (old) {
            if (IsIconic(old))
                ShowWindow(old, SW_RESTORE);
            SetForegroundWindow(old);
        }
        CloseHandle(singleton);
        return 0;
    }
    Profile p;
    bool loaded = openStorage(&storage, &p);
    initApp(&app, &p, (uint32_t)(GetTickCount64() ^ GetCurrentProcessId()));
    app.failed = !loaded;
    landscape();
    render(&app);
    for (int i = 1; i <= FINISH; i++)
        makeWave(waves + i, (Sound)i);
    hand = LoadCursorW(NULL, IDC_HAND);
    arrowCursor = LoadCursorW(NULL, IDC_ARROW);
    bars = CreateSolidBrush(RGB(13, 16, 35));
    WNDCLASSEXW wc = {.cbSize = sizeof wc,
                      .lpfnWndProc = handleWindow,
                      .hInstance = inst,
                      .hIcon = LoadIconW(inst, MAKEINTRESOURCEW(101)),
                      .hCursor = arrowCursor,
                      .lpszClassName = className};
    wc.hIconSm = (HICON)LoadImageW(inst, MAKEINTRESOURCEW(101), IMAGE_ICON, 16, 16, LR_SHARED);
    if (!RegisterClassExW(&wc))
        return 1;
    RECT work;
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0)) {
        work = (RECT){0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
    }
    int ww = work.right - work.left, wh = work.bottom - work.top;
    int units = small((ww - 44) / 8, (wh - 68) / 5);
    units = units >= 240 ? 240 : units >= 160 ? 160 : large(80, units);
    RECT outer = {0, 0, 8 * units, 5 * units};
    AdjustWindowRectEx(&outer, WS_OVERLAPPEDWINDOW, FALSE, 0);
    int w = outer.right - outer.left, h = outer.bottom - outer.top;
    HWND hwnd =
        CreateWindowExW(0, className, L"Snake Grove", WS_OVERLAPPEDWINDOW, work.left + (ww - w) / 2,
                        work.top + (wh - h) / 2, w, h, NULL, NULL, inst, NULL);
    if (!hwnd) {
        MessageBoxW(NULL, L"Could not create the game window.", L"Snake Grove", MB_ICONERROR);
        return 1;
    }
    layout(hwnd);
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);
    checkUpdates(hwnd, FALSE);
    MSG msg = {0};
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    DeleteObject(bars);
    if (singleton)
        CloseHandle(singleton);
    restartUpdatedGame();
    return (int)msg.wParam;
}
