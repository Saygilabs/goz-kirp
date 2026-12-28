#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <shellapi.h>
#include <math.h>
#include <stdio.h>
#include <stdint.h>

static DWORD colorAt(double x, double y, double open) {
    double u = fabs(x) / 30.0, q = 1 - u * u, side = fabs(x) - 30;
    if (q < 0)
        q = 0;
    double upper = (8 - 24 * open) * q, lower = (8 + 8 * open) * q;
    double outer = fmax(side, fmax(upper - y, y - lower));
    if (side > 0)
        outer = sqrt(side * side + y * y);
    const DWORD navy = 0x10223C, white = 0xF7FDFF;
    if (outer > 3.6)
        return 0;
    if (outer > 2.2)
        return 0xff000000 | white;
    if (outer > -1.75)
        return 0xff000000 | navy;
    double d = x * x + y * y;
    if (d > 13 * 13)
        return 0xff000000 | white;
    if ((x + 4) * (x + 4) + (y + 5) * (y + 5) < 8.6 || (x - 4) * (x - 4) + (y - 3) * (y - 3) < 1.5)
        return 0xffffffff;
    if (d > 11.6 * 11.6 || d < 6.7 * 6.7)
        return 0xff000000 | navy;
    int k = (int)((y + 12) * 4);
    return 0xff000000 | ((DWORD)(14 + k / 2) << 16) | ((DWORD)(139 + k) << 8) |
           (DWORD)(184 + k / 2);
}
static void draw(DWORD *pixels, int size, double open, int icon) {
    int aa = 4;
    for (int j = 0; j < size; j++)
        for (int i = 0; i < size; i++) {
            int r = 0, g = 0, b = 0, n = 0;
            for (int sy = 0; sy < aa; sy++)
                for (int sx = 0; sx < aa; sx++) {
                    double x = ((i + (sx + .5) / aa) / size - .5) * 72;
                    double y = ((j + (sy + .5) / aa) / size - .5) * 72;
                    DWORD v = colorAt(x, y, open);
                    if (v) {
                        n++;
                        r += (v >> 16) & 255;
                        g += (v >> 8) & 255;
                        b += v & 255;
                    }
                }
            int div = icon && n ? n : aa * aa;
            pixels[j * size + i] = ((DWORD)((n * 255 + 8) / 16) << 24) | ((r / div) << 16) |
                                   ((g / div) << 8) | (b / div);
        }
}
#ifdef MAKE_ICON
#pragma pack(push, 1)
typedef struct {
    BYTE w, h, pal, res;
    WORD planes, bits;
    DWORD bytes, offset;
} ENTRY;
#pragma pack(pop)
int main(void) {
    int sizes[] = {16, 24, 32, 48, 64, 128};
    WORD head[] = {0, 1, 6};
    ENTRY table[6];
    DWORD off = 6 + sizeof table;
    FILE *out = fopen("build/eye.ico", "wb");
    if (!out)
        return 1;
    for (int i = 0; i < 6; i++) {
        int n = sizes[i];
        DWORD bytes = 40 + n * n * 4 + n * ((n + 31) / 32) * 4;
        table[i] = (ENTRY){n, n, 0, 0, 1, 32, bytes, off};
        off += bytes;
    }
    fwrite(head, sizeof head, 1, out);
    fwrite(table, sizeof table, 1, out);
    for (int i = 0; i < 6; i++) {
        int n = sizes[i];
        DWORD data[128 * 128];
        draw(data, n, 1, 1);
        BITMAPINFOHEADER h = {.biSize = 40,
                              .biWidth = n,
                              .biHeight = n * 2,
                              .biPlanes = 1,
                              .biBitCount = 32,
                              .biSizeImage = n * n * 4};
        fwrite(&h, 40, 1, out);
        for (int j = n - 1; j >= 0; j--)
            fwrite(data + j * n, 4, n, out);
        for (int j = n - 1; j >= 0; j--) {
            BYTE mask[16] = {0};
            for (int k = 0; k < n; k++)
                if (!data[j * n + k])
                    mask[k / 8] |= 128 >> (k % 8);
            fwrite(mask, 4, (n + 31) / 32, out);
        }
    }
    fclose(out);
    return 0;
}
#else
#define TRAY (WM_APP + 5)
#define WAKE (WM_APP + 6)
enum {
    REMIND = 1,
    ANIMATE,
    RESTORE,
    BREAK_DUE,
    SECOND,
    PAUSE = 10,
    EXITAPP,
    ONLY,
    PREVIEW,
    PASS,
    AUTO_BREAK,
    BREAK_NOW,
    CENTER,
    SPEED = 20
};
static const int intervals[] = {5, 10, 15, 30, 60};
static const wchar_t *labels[] = {L"5 saniye", L"10 saniye", L"15 saniye", L"30 saniye",
                                  L"1 dakika"};
static const wchar_t cls[] = L"GozKirp.Win32.128.1";
static NOTIFYICONDATAW tray;
static UINT taskbar;
static int paused, only = 1, pass = 1, center = 1, idx = 1, added, animating, last = -1, side,
                   margin;
static ULONGLONG started;
static HDC mem;
static HBITMAP bmp, prev;
static DWORD *bits;

// Breaks use the same non-activating window as the eye. No browser or polling loop.
enum { EVERY_MS = 20 * 60 * 1000, DURATION_MS = 20000 };
static BOOL automatic = TRUE, resting = FALSE;
static ULONGLONG breakStart;
static int seconds;
static void reset(HWND win);

static int px(int value, int dpi) { return MulDiv(value, dpi, 96); }

static void label(HDC dc, int dpi, int x, int y, int height, int weight, COLORREF color,
                  LPCWSTR text) {
    HFONT font = CreateFontW(-px(height, dpi), 0, 0, 0, weight, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HFONT before = SelectObject(dc, font);
    SetTextColor(dc, color);
    TextOutW(dc, px(x, dpi), px(y, dpi), text, lstrlenW(text));
    SelectObject(dc, before);
    DeleteObject(font);
}

static void fill(HDC dc, int dpi, int x, int y, int width, int height, COLORREF color) {
    RECT r = {px(x, dpi), px(y, dpi), px(x + width, dpi), px(y + height, dpi)};
    SetDCBrushColor(dc, color);
    FillRect(dc, &r, GetStockObject(DC_BRUSH));
}

static BOOL card(HWND win, int left, BOOL exportPreview) {
    int dpi = exportPreview ? 192 : (int)GetDpiForWindow(win);
    if (!dpi)
        dpi = 96;
    int w = px(384, dpi), h = px(164, dpi);
    BITMAPINFO bi = {.bmiHeader = {.biSize = sizeof(BITMAPINFOHEADER),
                                   .biWidth = w,
                                   .biHeight = -h,
                                   .biPlanes = 1,
                                   .biBitCount = 32}};
    DWORD *data = NULL;
    HBITMAP surface = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, (void **)&data, NULL, 0);
    if (!surface)
        return FALSE;
    HBITMAP old = SelectObject(mem, surface);
    SetBkMode(mem, TRANSPARENT);
    const COLORREF mint = RGB(105, 231, 206), white = RGB(248, 252, 255), pale = RGB(205, 222, 237);
    fill(mem, dpi, 0, 0, 384, 164, RGB(16, 34, 60));
    DrawIconEx(mem, px(17, dpi), px(8, dpi), tray.hIcon, px(32, dpi), px(32, dpi), 0, NULL,
               DI_NORMAL);
    label(mem, dpi, 57, 14, 14, 600, mint, L"Göz molası");
    wchar_t count[16];
    swprintf(count, 16, L"%02d sn", left);
    label(mem, dpi, 316, 12, 17, 600, mint, count);
    label(mem, dpi, 18, 43, 21, 600, white, L"Yaklaşık 6 metre uzağa bak.");
    label(mem, dpi, 19, 80, 15, 400, pale, L"Gözlerini sıkmadan tamamen kapatıp aç.");
    label(mem, dpi, 19, 104, 15, 400, pale, L"Ekranı göz hizanın biraz altına yerleştir.");
    fill(mem, dpi, 20, 141, 344, 4, RGB(52, 76, 100));
    fill(mem, dpi, 20, 141, 344 * left / 20, 4, mint);
    GdiFlush();
    // Convert the opaque GDI drawing to premultiplied alpha at rounded corners.
    int radius = px(16, dpi);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int dx = radius - min(x, w - x - 1), dy = radius - min(y, h - y - 1);
            DWORD *v = &data[y * w + x];
            if (dx > 0 && dy > 0 && dx * dx + dy * dy > radius * radius)
                *v = 0;
            else
                *v |= 0xff000000;
        }
    BOOL ok = FALSE;
    if (exportPreview) {
        FILE *out = fopen("build/preview.bgra", "wb");
        if (out) {
            ok = fwrite(data, 4, (size_t)w * h, out) == (size_t)w * h;
            fclose(out);
        }
    } else {
        RECT rc;
        if (SystemParametersInfoW(SPI_GETWORKAREA, 0, &rc, 0)) {
            POINT pos = {rc.right - w - px(16, dpi), rc.bottom - h - px(16, dpi)}, src = {0};
            SIZE len = {w, h};
            BLENDFUNCTION mix = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
            ok = UpdateLayeredWindow(win, NULL, &pos, &len, mem, &src, 0, &mix, ULW_ALPHA);
            if (ok)
                SetWindowPos(win, HWND_TOPMOST, 0, 0, 0, 0,
                             SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        }
    }
    SelectObject(mem, old);
    DeleteObject(surface);
    return ok;
}

static void schedule(HWND win) {
    KillTimer(win, BREAK_DUE);
    if (!paused && automatic)
        SetTimer(win, BREAK_DUE, EVERY_MS, NULL);
}

static void endBreak(HWND win) {
    KillTimer(win, SECOND);
    resting = FALSE;
    reset(win);
}

static int remaining(ULONGLONG elapsed) {
    return elapsed >= DURATION_MS ? 0 : (int)((DURATION_MS - elapsed + 999) / 1000);
}

static void startBreak(HWND win) {
    if (paused || resting)
        return;
    KillTimer(win, ANIMATE);
    KillTimer(win, REMIND);
    animating = 0;
    schedule(win);
    resting = TRUE;
    seconds = 20;
    breakStart = GetTickCount64();
    if (!card(win, seconds, FALSE) || !SetTimer(win, SECOND, 1000, NULL))
        endBreak(win);
}

static void tickBreak(HWND win) {
    if (!resting)
        return;
    seconds = remaining(GetTickCount64() - breakStart);
    if (!seconds || !card(win, seconds, FALSE))
        endBreak(win);
}

static int prepare(HWND win) {
    UINT dpi = GetDpiForWindow(win);
    if (!dpi)
        dpi = 96;
    int n = MulDiv(center ? 54 : 64, dpi, 96);
    margin = MulDiv(12, dpi, 96);
    if (n == side && bits)
        return 1;
    BITMAPINFO bi = {.bmiHeader = {.biSize = sizeof(BITMAPINFOHEADER),
                                   .biWidth = n,
                                   .biHeight = -n,
                                   .biPlanes = 1,
                                   .biBitCount = 32}};
    DWORD *p = NULL;
    HBITMAP fresh = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, (void **)&p, NULL, 0);
    if (!fresh)
        return 0;
    HBITMAP old = SelectObject(mem, fresh);
    if (bmp)
        DeleteObject(old);
    else
        prev = old;
    bits = p;
    bmp = fresh;
    side = n;
    last = -1;
    return 1;
}
static void frame(HWND win, int openness) {
    if (resting || paused || (!animating && only))
        return;
    if (!prepare(win))
        return;
    if (last != openness) {
        GdiFlush();
        draw(bits, side, openness / 100., 0);
        last = openness;
    }
    RECT rc;
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &rc, 0))
        return;
    POINT pos = {rc.right - side - margin, rc.bottom - side - margin + side / 7}, src = {0};
    if (center) {
        pos.x = (GetSystemMetrics(SM_CXSCREEN) - side) / 2;
        pos.y = (GetSystemMetrics(SM_CYSCREEN) - side) / 2;
    }
    SIZE len = {side, side};
    BLENDFUNCTION mix = {AC_SRC_OVER, 0, center ? 218 : 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(win, NULL, &pos, &len, mem, &src, 0, &mix, ULW_ALPHA);
    SetWindowPos(win, HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
static void trayRefresh(HWND win) {
    lstrcpyW(tray.szTip, paused ? L"Göz Kırp • Duraklatıldı" : L"Göz Kırp • Sağ tık ile ayarlar");
    if (added && Shell_NotifyIconW(NIM_MODIFY, &tray))
        return;
    added = Shell_NotifyIconW(NIM_ADD, &tray);
    if (!added)
        SetTimer(win, RESTORE, 3000, NULL);
    else
        KillTimer(win, RESTORE);
}
static void showBlink(HWND win) {
    if (paused || resting)
        return;
    started = GetTickCount64();
    animating = 1;
    frame(win, 100);
    SetTimer(win, ANIMATE, 30, NULL);
}
static int amount(ULONGLONG t) {
    if (t < 160 || t >= 570)
        return 100;
    t -= 160;
    if (t < 125)
        return 100 - (int)t * 100 / 125;
    if (t < 220)
        return 0;
    return (int)(t - 220) * 100 / 190;
}
static void reset(HWND win) {
    KillTimer(win, ANIMATE);
    KillTimer(win, REMIND);
    animating = 0;
    if (paused)
        ShowWindow(win, SW_HIDE);
    else {
        SetTimer(win, REMIND, intervals[idx] * 1000, NULL);
        showBlink(win);
    }
    trayRefresh(win);
}
static void command(HWND win, UINT cmd) {
    switch (cmd) {
    case EXITAPP:
        DestroyWindow(win);
        return;
    case PAUSE:
        paused = !paused;
        schedule(win);
        if (resting) {
            endBreak(win);
            return;
        }
        break;
    case AUTO_BREAK:
        automatic = !automatic;
        schedule(win);
        if (!automatic && resting)
            endBreak(win);
        return;
    case BREAK_NOW:
        if (resting)
            endBreak(win);
        else if (!paused)
            startBreak(win);
        return;
    case CENTER:
        center = !center;
        break;
    case ONLY:
        only = !only;
        break;
    case PASS: {
        pass = !pass;
        LONG_PTR s = GetWindowLongPtrW(win, GWL_EXSTYLE);
        SetWindowLongPtrW(win, GWL_EXSTYLE, pass ? s | WS_EX_TRANSPARENT : s & ~WS_EX_TRANSPARENT);
        return;
    }
    case PREVIEW:
        if (paused) {
            paused = 0;
            schedule(win);
        }
        if (resting) {
            endBreak(win);
            return;
        }
        break;
    default:
        if (cmd < SPEED || cmd >= SPEED + 5)
            return;
        idx = cmd - SPEED;
    }
    if (!resting)
        reset(win);
}
static void menu(HWND win) {
    HMENU m = CreatePopupMenu(), s = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, PAUSE, paused ? L"Devam et" : L"Duraklat ve gizle");
    AppendMenuW(m, MF_STRING, PREVIEW, L"Şimdi göz kırp");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING | (paused ? MF_GRAYED : 0), BREAK_NOW,
                resting ? L"Molayı bitir" : L"Şimdi 20 saniye mola ver");
    AppendMenuW(m, MF_STRING | (automatic ? MF_CHECKED : 0), AUTO_BREAK,
                L"20 dakikada bir göz molası");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    for (int i = 0; i < 5; i++)
        AppendMenuW(s, MF_STRING, SPEED + i, labels[i]);
    CheckMenuRadioItem(s, SPEED, SPEED + 4, SPEED + idx, MF_BYCOMMAND);
    AppendMenuW(m, MF_POPUP, (UINT_PTR)s, L"Göz kırpma aralığı");
    AppendMenuW(m, MF_STRING | (center ? MF_CHECKED : 0), CENTER, L"Gözü ekranın ortasında göster");
    AppendMenuW(m, MF_STRING | (only ? MF_CHECKED : 0), ONLY, L"Yalnızca hatırlatırken göster");
    AppendMenuW(m, MF_STRING | (pass ? MF_CHECKED : 0), PASS, L"Tıklamaları arkaya geçir");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, EXITAPP, L"Tamamen kapat");
    POINT p;
    GetCursorPos(&p);
    SetForegroundWindow(win);
    int id = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_RIGHTALIGN | TPM_BOTTOMALIGN,
                            p.x, p.y, 0, win, NULL);
    DestroyMenu(m);
    PostMessageW(win, WM_NULL, 0, 0);
    if (id)
        command(win, id);
}
static LRESULT CALLBACK proc(HWND win, UINT msg, WPARAM w, LPARAM l) {
    if (taskbar && msg == taskbar) {
        added = 0;
        trayRefresh(win);
        return 0;
    }
    switch (msg) {
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_RBUTTONUP:
        menu(win);
        return 0;
    case WM_LBUTTONUP:
        if (resting)
            menu(win);
        else
            showBlink(win);
        return 0;
    case TRAY:
        if (l == WM_RBUTTONUP || l == WM_LBUTTONUP)
            menu(win);
        return 0;
    case WAKE:
        command(win, PREVIEW);
        return 0;
    case WM_COMMAND:
        command(win, LOWORD(w));
        return 0;
    case WM_DISPLAYCHANGE:
    case WM_SETTINGCHANGE:
    case WM_DPICHANGED:
        if (resting)
            tickBreak(win);
        else if (mem)
            frame(win, 100);
        return 0;
    case WM_POWERBROADCAST:
        if (w == PBT_APMRESUMEAUTOMATIC) {
            if (resting)
                endBreak(win);
            schedule(win);
        }
        return TRUE;
    case WM_QUERYENDSESSION:
        return TRUE;
    case WM_ENDSESSION:
        if (w)
            DestroyWindow(win);
        return 0;
    case WM_TIMER:
        if (w == RESTORE) {
            trayRefresh(win);
            return 0;
        }
        if (paused)
            return 0;
        if (w == BREAK_DUE && automatic)
            startBreak(win);
        if (w == SECOND)
            tickBreak(win);
        if (w == REMIND)
            showBlink(win);
        if (w == ANIMATE && animating) {
            ULONGLONG t = GetTickCount64() - started;
            if (t >= 1340) {
                KillTimer(win, ANIMATE);
                animating = 0;
                if (only)
                    ShowWindow(win, SW_HIDE);
                else
                    frame(win, 100);
            } else {
                int a = amount(t >= 590 ? t - 590 : t);
                if (a != last)
                    frame(win, a);
            }
        }
        return 0;
    case WM_DESTROY:
        Shell_NotifyIconW(NIM_DELETE, &tray);
        if (bmp) {
            SelectObject(mem, prev);
            DeleteObject(bmp);
        }
        if (mem)
            DeleteDC(mem);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(win, msg, w, l);
}
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE old, LPWSTR args, int show) {
    (void)old;
    (void)show;
    (void)args;
    BOOL testing = lstrcmpW(args, L"--test") == 0;
    HANDLE mutex = testing ? NULL : CreateMutexW(NULL, FALSE, L"Local\\GozKirp.Win32.128.1");
    if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND other = FindWindowW(cls, NULL);
        if (other)
            PostMessageW(other, WAKE, 0, 0);
        CloseHandle(mutex);
        return 0;
    }
    taskbar = RegisterWindowMessageW(L"TaskbarCreated");
    WNDCLASSW wc = {.hInstance = inst,
                    .lpfnWndProc = proc,
                    .lpszClassName = cls,
                    .hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)),
                    .hCursor = LoadCursorW(NULL, IDC_HAND)};
    if (!RegisterClassW(&wc))
        return 1;
    HWND win = CreateWindowExW(WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW |
                                   WS_EX_TOPMOST | WS_EX_LAYERED,
                               cls, L"Göz Kırp", WS_POPUP, 0, 0, 64, 64, NULL, NULL, inst, NULL);
    if (!win)
        return 2;
    mem = CreateCompatibleDC(NULL);
    if (!mem || !prepare(win))
        return 3;
    tray.cbSize = sizeof tray;
    tray.hWnd = win;
    tray.uID = 1;
    tray.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    tray.uCallbackMessage = TRAY;
    tray.hIcon = LoadImageW(inst, MAKEINTRESOURCEW(1), IMAGE_ICON, 64, 64, LR_SHARED);
    reset(win);
    schedule(win);
    if (testing) {
        DWORD flags = GetWindowLongW(win, GWL_EXSTYLE);
        if (!added || !IsWindowVisible(win) || !(flags & WS_EX_TOPMOST) ||
            !(flags & WS_EX_NOACTIVATE))
            return 4;
        if (amount(0) != 100 || amount(300) != 0 || amount(570) != 100)
            return 5;
        started -= 300;
        SendMessageW(win, WM_TIMER, ANIMATE, 0);
        if (last != 0)
            return 6;
        command(win, PAUSE);
        if (!paused || IsWindowVisible(win))
            return 7;
        command(win, PAUSE);
        if (paused || !IsWindowVisible(win))
            return 8;
        command(win, SPEED + 3);
        if (intervals[idx] != 30)
            return 9;
        RECT bounds;
        GetWindowRect(win, &bounds);
        if (abs(bounds.left + bounds.right - GetSystemMetrics(SM_CXSCREEN)) > 1 ||
            abs(bounds.top + bounds.bottom - GetSystemMetrics(SM_CYSCREEN)) > 1)
            return 22;
        if (!(flags & WS_EX_TRANSPARENT) || !only)
            return 23;
        POINT middle = {GetSystemMetrics(SM_CXSCREEN) / 2, GetSystemMetrics(SM_CYSCREEN) / 2};
        if (WindowFromPoint(middle) == win || GetForegroundWindow() == win)
            return 24;
        started -= 1500;
        SendMessageW(win, WM_TIMER, ANIMATE, 0);
        if (IsWindowVisible(win))
            return 10;
        SendMessageW(win, WM_TIMER, REMIND, 0);
        if (!IsWindowVisible(win))
            return 11;
        command(win, CENTER);
        GetWindowRect(win, &bounds);
        if (bounds.left <= middle.x || bounds.top <= middle.y)
            return 25;
        command(win, CENTER);
        command(win, PASS);
        if (GetWindowLongW(win, GWL_EXSTYLE) & WS_EX_TRANSPARENT)
            return 26;
        command(win, PASS);
        if (!(GetWindowLongW(win, GWL_EXSTYLE) & WS_EX_TRANSPARENT))
            return 12;
        if (remaining(0) != 20 || remaining(1000) != 19 || remaining(19999) != 1 ||
            remaining(20000) != 0)
            return 14;
        SendMessageW(win, WM_TIMER, BREAK_DUE, 0);
        if (!resting || !IsWindowVisible(win) || seconds != 20 || animating)
            return 15;
        if (!card(win, 14, TRUE))
            return 16;
        GetWindowRect(win, &bounds);
        POINT tip = {bounds.right - 40, bounds.bottom - 40};
        if (WindowFromPoint(tip) == win || GetForegroundWindow() == win)
            return 27;
        breakStart -= 20000;
        SendMessageW(win, WM_TIMER, SECOND, 0);
        if (resting || !animating)
            return 17;
        command(win, AUTO_BREAK);
        SendMessageW(win, WM_TIMER, BREAK_DUE, 0);
        if (resting || automatic)
            return 18;
        command(win, BREAK_NOW);
        if (!resting)
            return 19;
        command(win, PAUSE);
        if (resting || IsWindowVisible(win))
            return 20;
        command(win, PAUSE);
        command(win, AUTO_BREAK);
        if (!automatic || paused)
            return 21;
        command(win, EXITAPP);
        if (IsWindow(win))
            return 13;
    }
    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    if (mutex)
        CloseHandle(mutex);
    return 0;
}
#endif
