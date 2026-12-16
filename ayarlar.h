// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vanti-png
// Tray simgesi, kalici ayarlar (yampiri.ini) ve ayar penceresi.
// yampiri.c icinden dahil edilir.

// --------------------------------------------------------------- kayit

static const struct { const WCHAR *key; int *val; int max; } KEYS[] = {
    { L"karakter",    &skin,     3 },
    { L"boyut",       &size,     5 },
    { L"hiz",         &speed,    2 },
    { L"tirman",      &climb,    1 },
    { L"tamekrangiz", &hideFull, 1 },
    { L"dur",         &stay,     1 },
    { L"kirbacboy",   &whipLen,  2 },
    { L"kirbacses",   &whipSound, 1 },
};

static void iniPath(WCHAR *out) {
    DWORD n = GetModuleFileName(NULL, out, MAX_PATH);
    while (n && out[n - 1] != '\\') n--;
    out[n] = 0;
    lstrcat(out, L"yampiri.ini");
}

static void loadSettings(void) {
    WCHAR ini[MAX_PATH + 32], idle[MAX_PATH + 32];
    iniPath(ini);
    if (findStrip(NAMES[IDLE], idle)) skin = OWN_SKIN;      // ini yoksa hazir sprite secili gelsin
    for (int i = 0; i < ARRAYSIZE(KEYS); i++) {
        int v = GetPrivateProfileInt(L"pet", KEYS[i].key, *KEYS[i].val, ini);
        if (v >= 0 && v <= KEYS[i].max) *KEYS[i].val = v;
    }
    if (size != 2 && size != 5) size = 3;
}

static void saveSettings(void) {
    WCHAR ini[MAX_PATH + 32], num[16];
    iniPath(ini);
    for (int i = 0; i < ARRAYSIZE(KEYS); i++) {
        wsprintf(num, L"%d", *KEYS[i].val);
        WritePrivateProfileString(L"pet", KEYS[i].key, num, ini);
    }
}

// ---------------------------------------------------------------- tray

static const char FACE_YAMPIRI[] =
    "..ooo......ooo.."
    ".owwwo....owwwo."
    ".owowo....owowo."
    "..ooo......ooo.."
    "...t........t..."
    "...t........t..."
    "...oooooooooo..."
    "..olllllllltto.."
    ".olttttttttttto."
    "ottttttttttttddo"
    "otpttotttottptdo"
    "otttttooottttddo"
    ".odttttttttttdo."
    "..oooooooooooo.."
    "..d.d......d.d.."
    "..d.d......d.d..";

static const char FACE_FERRIS[] =
    "................"
    "ff.f........f.ff"
    "ffff..f..f..ffff"
    ".ff.ffffffff.ff."
    ".f.ffffffffff.f."
    ".ffffffffffffff."
    "ffffffffffffffff"
    "ffffkkffffkkffff"
    "ffffwkffffwkffff"
    "ffffkkffffkkffff"
    "fffffffkkfffffff"
    ".ffffffffffffff."
    ".ggffffffffffgg."
    "..gggggggggggg.."
    ".g.g.g....g.g.g."
    "g.g.g......g.g.g";

static const char FACE_CLAUDE[] =
    "................"
    "................"
    "................"
    "..cccccccccccc.."
    "..cccccccccccc.."
    "..cckcccccckcc.."
    "..cckcccccckcc.."
    "cccccccccccccccc"
    "cccccccccccccccc"
    "..cccccccccccc.."
    "..cccccccccccc.."
    "...c.c....c.c..."
    "...c.c....c.c..."
    "................"
    "................"
    "................";

static NOTIFYICONDATA nid;

static HICON faceIcon(int n) {
    const char *face = skin == FERRIS_SKIN ? FACE_FERRIS : skin == CLAUDE_SKIN ? FACE_CLAUDE : FACE_YAMPIRI;
    BITMAPINFO bi = { 0 };
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = n;
    bi.bmiHeader.biHeight = -n;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    UINT32 *p;
    ICONINFO ii = { TRUE };
    ii.hbmColor = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, (void **)&p, NULL, 0);
    ii.hbmMask = CreateBitmap(n, n, 1, 1, NULL);
    HICON icon = NULL;
    if (ii.hbmColor && ii.hbmMask) {
        for (int j = 0; j < n; j++) for (int i = 0; i < n; i++)
            p[j * n + i] = color(face[j * 16 / n * 16 + i * 16 / n]);
        icon = CreateIconIndirect(&ii);
    }
    DeleteObject(ii.hbmColor);
    DeleteObject(ii.hbmMask);
    return icon;
}

static void tray(DWORD action) {
    HICON old = nid.hIcon;
    nid.cbSize = sizeof nid;
    nid.hWnd = wnd;
    nid.uID = 1;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP;
    nid.uCallbackMessage = WM_TRAY;
    nid.hIcon = faceIcon(GetSystemMetricsForDpi(SM_CXSMICON, GetDpiForSystem()));
    lstrcpy(nid.szTip, skin == FERRIS_SKIN ? L"Ferris" : skin == CLAUDE_SKIN ? L"Claude Code" : L"Yampiri");
    Shell_NotifyIcon(action, &nid);
    if (action == NIM_ADD) { nid.uVersion = NOTIFYICON_VERSION_4; Shell_NotifyIcon(NIM_SETVERSION, &nid); }
    if (old) DestroyIcon(old);
}

// ------------------------------------------------------- ayar penceresi

enum {
    C_SKIN = 100, C_SIZE = 110, C_SPEED = 120,
    C_CLIMB = 130, C_FULL, C_STAY,
    C_FOLDER = 140, C_RELOAD
};

static const struct { short id, x, y, w, h; const WCHAR *text, *hint; } CTL[] = {
    { C_SKIN,      20,  42, 120, 126, L"Yampiri" },
    { C_SKIN + 1, 150,  42, 120, 126, L"Ferris (Rust)" },
    { C_SKIN + 3, 280,  42, 120, 126, L"Claude Code" },
    { C_SKIN + 2, 410,  42, 120, 126, L"Kendi resmim" },
    { C_SIZE,     290, 218,  80,  34, L"Küçük" },
    { C_SIZE + 1, 370, 218,  80,  34, L"Orta" },
    { C_SIZE + 2, 450, 218,  80,  34, L"Büyük" },
    { C_SPEED,    290, 262,  80,  34, L"Yavaş" },
    { C_SPEED + 1,370, 262,  80,  34, L"Normal" },
    { C_SPEED + 2,450, 262,  80,  34, L"Hızlı" },
    { C_CLIMB,     20, 312, 510,  48, L"Yazılara tırman", L"Satırların ve pencerelerin üstünde gezer" },
    { C_FULL,      20, 364, 510,  48, L"Tam ekranda gizlen", L"Oyun ve film sırasında kaybolur" },
    { C_STAY,      20, 416, 510,  48, L"Yerinde dur", L"Yürümez ve zıplamaz" },
    { C_FOLDER,    20, 480, 250,  36, L"Sprite klasörünü aç" },
    { C_RELOAD,   280, 480, 250,  36, L"Sprite'ları yenile" },
};
#define CLIENT_W 550
#define CLIENT_H 536

static const int SIZES[3] = { 2, 3, 5 };
static int sdpi = 96, hover;
static HFONT fBody, fBold, fSmall;
static struct { COLORREF bg, panel, hover, line, text, muted, accent, onAccent; } th;

#define S(v) MulDiv(v, sdpi, 96)
#define C(v) RGB((v) >> 16 & 255, (v) >> 8 & 255, (v) & 255)

static void pickTheme(HWND h) {
    DWORD light = 1, n = sizeof light;
    RegGetValue(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &light, &n);
    int rust = skin == FERRIS_SKIN, cl = skin == CLAUDE_SKIN;
    if (light) {
        th.bg = C(0xF3F7F6); th.panel = C(0xFFFFFF); th.hover = C(0xE4EEEC); th.line = C(0x6F8A8E);
        th.text = C(0x12303A); th.muted = C(0x4B666E);
        th.accent = rust ? C(0xB53A00) : cl ? C(0xA64D30) : C(0x14756C); th.onAccent = C(0xFFFFFF);
    } else {
        th.bg = C(0x10191E); th.panel = C(0x1A272E); th.hover = C(0x243740); th.line = C(0x5C7A84);
        th.text = C(0xE6F0EE); th.muted = C(0x9DB3B5);
        th.accent = rust ? C(0xFF7A3D) : cl ? C(0xD97757) : C(0x2BB5A8); th.onAccent = C(0x10191E);
    }
    HMODULE dwm = LoadLibraryEx(L"dwmapi.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (dwm) {
        HRESULT (WINAPI *set)(HWND, DWORD, const void *, DWORD);
        BOOL dark = !light;
        if ((*(FARPROC *)&set = GetProcAddress(dwm, "DwmSetWindowAttribute"))) set(h, 20, &dark, sizeof dark);
        FreeLibrary(dwm);
    }
}

static void fill(HDC dc, int l, int t, int w, int h, COLORREF c) {
    RECT r = { l, t, l + w, t + h };
    SetDCBrushColor(dc, c);
    FillRect(dc, &r, GetStockObject(DC_BRUSH));
}

// Koseleri piksel basamakli kutu
static void notch(HDC dc, int l, int t, int w, int h, int u, COLORREF c) {
    fill(dc, l + u, t, w - 2 * u, h, c);
    fill(dc, l, t + u, w, h - 2 * u, c);
}

static void frameBox(HDC dc, int l, int t, int w, int h, int thick, COLORREF line, COLORREF in) {
    int u = S(3);
    notch(dc, l, t, w, h, u, line);
    notch(dc, l + thick, t + thick, w - 2 * thick, h - 2 * thick, u, in);
}

static void label(HDC dc, int l, int t, int w, int h, const WCHAR *s, HFONT f, COLORREF c, UINT fmt) {
    RECT r = { l, t, l + w, t + h };
    SelectObject(dc, f);
    SetTextColor(dc, c);
    DrawText(dc, s, -1, &r, fmt | DT_NOPREFIX);
}

static void drawGrid(HDC dc, int which, int l, int t, int k) {
    int s = state, f = frame, d = dir, sk = skin, gx = gazeX, gy = gazeY, kx = clawX, ky = clawY;
    state = IDLE; frame = 0; dir = 1; skin = which; gazeX = gazeY = 0;
    compose();
    state = s; frame = f; dir = d; skin = sk; gazeX = gx; gazeY = gy; clawX = kx; clawY = ky;
    for (int j = 0; j < GH; j++) for (int i = 0; i < GW; i++) {
        UINT32 c = grid[j * GS + GM + i];
        if (c) fill(dc, l + i * k, t + j * k, k, k, C(c));
    }
}

static void drawOwn(HDC dc, int l, int t, int w, int h) {
    if (!haveOwn) {                                       // arti isareti
        int u = S(4), cx = l + w / 2, cy = t + h / 2;
        fill(dc, cx - u / 2, cy - 4 * u, u, 8 * u, th.muted);
        fill(dc, cx - 4 * u, cy - u / 2, 8 * u, u, th.muted);
        return;
    }
    BITMAPINFO bi = { 0 };
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = sprW;
    bi.bmiHeader.biHeight = -sprH;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    UINT32 *p;
    HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&p, NULL, 0);
    if (!b) return;
    for (int i = 0; i < sprW * sprH; i++) p[i] = strips[IDLE].px[i];
    int dw = w, dh = MulDiv(w, sprH, sprW);
    if (dh > h) { dh = h; dw = MulDiv(h, sprW, sprH); }
    HDC m = CreateCompatibleDC(dc);
    HBITMAP old = SelectObject(m, b);
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    GdiAlphaBlend(dc, l + (w - dw) / 2, t + h - dh, dw, dh, m, 0, 0, sprW, sprH, bf);
    SelectObject(m, old);
    DeleteDC(m);
    DeleteObject(b);
}

static int isOn(int id) {
    if (id >= C_SKIN && id < C_SKIN + 4)   return skin == id - C_SKIN;
    if (id >= C_SIZE && id < C_SIZE + 3)   return size == SIZES[id - C_SIZE];
    if (id >= C_SPEED && id < C_SPEED + 3) return speed == id - C_SPEED;
    return id == C_CLIMB ? climb : id == C_FULL ? hideFull : id == C_STAY ? stay : 0;
}

static void drawItem(const DRAWITEMSTRUCT *d) {
    int i = 0, id = d->CtlID, w = d->rcItem.right, h = d->rcItem.bottom;
    while (i < ARRAYSIZE(CTL) - 1 && CTL[i].id != id) i++;
    int on = isOn(id), hot = hover == id, down = (d->itemState & ODS_SELECTED) != 0;
    COLORREF face = hot || down ? th.hover : th.panel;

    HDC dc = CreateCompatibleDC(d->hDC);
    HBITMAP bmp = CreateCompatibleBitmap(d->hDC, w, h), oldBmp = SelectObject(dc, bmp);
    HGDIOBJ oldFont = SelectObject(dc, fBody);
    SetBkMode(dc, TRANSPARENT);
    fill(dc, 0, 0, w, h, th.bg);

    if (id < C_SIZE) {                                    // karakter karti
        frameBox(dc, 0, 0, w, h, on ? S(2) : S(1), on ? th.accent : th.line, face);
        if (id == C_SKIN + OWN_SKIN) drawOwn(dc, S(14), S(12), w - S(28), S(78));
        else drawGrid(dc, id - C_SKIN, (w - GW * S(3)) / 2, S(8), S(3));
        label(dc, 0, h - S(30), w, S(22), CTL[i].text, on ? fBold : fBody, th.text,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        if (on) {                                         // renge bagli kalmayan secim isareti
            static const signed char tick[5][2] = { {0,2}, {1,3}, {2,2}, {3,1}, {4,0} };
            for (int k = 0; k < 5; k++)
                fill(dc, w - S(20) + tick[k][0] * S(2), S(8) + tick[k][1] * S(2), S(2), S(4), th.accent);
        }
    } else if (id < C_CLIMB) {                            // secenek dugmesi
        frameBox(dc, 0, 0, w, h, S(1), on ? th.accent : th.line, on ? th.accent : face);
        label(dc, 0, 0, w, h, CTL[i].text, on ? fBold : fBody, on ? th.onAccent : th.text,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    } else if (id < C_FOLDER) {                           // ac/kapa satiri
        int sw = S(42), shh = S(22), sx = w - sw - S(12), sy = (h - shh) / 2, kn = shh - S(8);
        notch(dc, 0, 0, w, h, S(3), face);
        label(dc, S(12), S(5), sx - S(20), S(20), CTL[i].text, fBody, th.text, DT_SINGLELINE | DT_VCENTER);
        label(dc, S(12), S(25), sx - S(20), S(18), CTL[i].hint, fSmall, th.muted, DT_SINGLELINE | DT_VCENTER);
        frameBox(dc, sx, sy, sw, shh, S(1), on ? th.accent : th.line, on ? th.accent : face);
        fill(dc, on ? sx + sw - kn - S(4) : sx + S(4), sy + S(4), kn, kn, on ? th.onAccent : th.line);
    } else {
        frameBox(dc, 0, 0, w, h, S(1), th.line, face);
        label(dc, 0, 0, w, h, CTL[i].text, fBody, th.text, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    if ((d->itemState & ODS_FOCUS) && !(d->itemState & ODS_NOFOCUSRECT)) {
        int g = S(3), k = S(2);
        fill(dc, g, g, w - 2 * g, k, th.text);
        fill(dc, g, h - g - k, w - 2 * g, k, th.text);
        fill(dc, g, g, k, h - 2 * g, th.text);
        fill(dc, w - g - k, g, k, h - 2 * g, th.text);
    }

    BitBlt(d->hDC, 0, 0, w, h, dc, 0, 0, SRCCOPY);
    SelectObject(dc, oldFont);
    SelectObject(dc, oldBmp);
    DeleteObject(bmp);
    DeleteDC(dc);
}

static void paintSettings(HWND h) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    HGDIOBJ old = SelectObject(dc, fBody);
    SetBkMode(dc, TRANSPARENT);
    fill(dc, 0, 0, S(CLIENT_W), S(CLIENT_H), th.bg);
    label(dc, S(20), S(14), S(510), S(22), L"Karakter", fBold, th.text, DT_SINGLELINE | DT_VCENTER);
    label(dc, S(20), S(218), S(130), S(34), L"Boyut", fBold, th.text, DT_SINGLELINE | DT_VCENTER);
    label(dc, S(20), S(262), S(130), S(34), L"Hız", fBold, th.text, DT_SINGLELINE | DT_VCENTER);
    const WCHAR *hint =
        skin == FERRIS_SKIN ? L"Rust'ın maskotu. Çizeri Karen Rustad Tölva, CC0." :
        skin == CLAUDE_SKIN ? L"Claude Code'un maskotu. Anthropic'in karakteri." :
        skin != OWN_SKIN    ? L"Görev çubuğunun yerlisi." :
        haveOwn             ? L"sprites klasöründeki resimlerin kullanılıyor." :
                              L"sprites klasöründe idle.png yok. Ekleyip yenile.";
    label(dc, S(20), S(176), S(510), S(20), hint, fSmall, th.muted, DT_SINGLELINE | DT_VCENTER);
    SelectObject(dc, old);
    EndPaint(h, &ps);
}

static void freeFonts(void) {
    if (fBody) { DeleteObject(fBody); DeleteObject(fBold); DeleteObject(fSmall); }
    fBody = fBold = fSmall = NULL;
}

static HFONT font(int px, int weight) {
    return CreateFont(-S(px), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
}

static void layout(HWND h) {
    freeFonts();
    fBody = font(14, FW_NORMAL); fBold = font(14, FW_SEMIBOLD); fSmall = font(12, FW_NORMAL);
    for (int i = 0; i < ARRAYSIZE(CTL); i++)
        SetWindowPos(GetDlgItem(h, CTL[i].id), NULL, S(CTL[i].x), S(CTL[i].y), S(CTL[i].w), S(CTL[i].h),
                     SWP_NOZORDER | SWP_NOACTIVATE);
}

// Ekran okuyucu icin acik/secili durumu dugme adina yazar.
static void syncNames(HWND h) {
    WCHAR s[96];
    for (int i = 0; i < ARRAYSIZE(CTL); i++) {
        int id = CTL[i].id, on = isOn(id);
        lstrcpy(s, CTL[i].text);
        if (id < C_CLIMB) { if (on) lstrcat(s, L", seçili"); }
        else if (id < C_FOLDER) lstrcat(s, on ? L", açık" : L", kapalı");
        SetDlgItemText(h, id, s);
    }
}

static void redraw(HWND h) { RedrawWindow(h, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN); }

static void openFolder(void) {
    WCHAR path[MAX_PATH + 32];
    spriteDir(path);
    CreateDirectory(path, NULL);
    ShellExecute(NULL, L"open", path, NULL, NULL, SW_SHOWNORMAL);
}

static void command(HWND h, int id) {
    int look = 0;
    if (id >= C_SKIN && id < C_SKIN + 4)        { skin = id - C_SKIN; look = 1; }
    else if (id >= C_SIZE && id < C_SIZE + 3)   { size = SIZES[id - C_SIZE]; look = 1; }
    else if (id >= C_SPEED && id < C_SPEED + 3) speed = id - C_SPEED;
    else if (id == C_CLIMB)  { climb = !climb; if (!climb && perched) { vx = vy = 0; enter(FALL); } }
    else if (id == C_FULL)   { hideFull = !hideFull; lastFsCheck = GetTickCount() - 5000; checkFullscreen(); }
    else if (id == C_STAY)   { stay = !stay; if (stay && state == WALK) enter(IDLE); }
    else if (id == C_FOLDER) { openFolder(); return; }
    else if (id == C_RELOAD) look = 1;
    else return;

    saveSettings();
    if (look) {
        resize();
        if (state == FALL || state == DRAG) { if (jumpTicks) { vx = vy = 0; enter(FALL); } show(); }
        else enter(HAPPY);
        tray(NIM_MODIFY);
        pickTheme(h);
    }
    syncNames(h);
    redraw(h);
}

static void setHover(HWND h, int id) {
    if (id == hover) return;
    int old = hover;
    hover = id;
    if (old) InvalidateRect(GetDlgItem(h, old), NULL, FALSE);
    if (id) { InvalidateRect(GetDlgItem(h, id), NULL, FALSE); SetTimer(h, 1, 150, NULL); }
    else KillTimer(h, 1);
}

static LRESULT CALLBACK settingsProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT:      paintSettings(h); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_DRAWITEM:   drawItem((const DRAWITEMSTRUCT *)lp); return TRUE;
    case WM_COMMAND:
        if (LOWORD(wp) == IDCANCEL) DestroyWindow(h);
        else if (HIWORD(wp) == BN_CLICKED) command(h, LOWORD(wp));
        return 0;
    case WM_SETCURSOR:
        if ((HWND)wp == h) { setHover(h, 0); break; }
        setHover(h, GetDlgCtrlID((HWND)wp));
        SetCursor(LoadCursor(NULL, IDC_HAND));
        return TRUE;
    case WM_TIMER: {                                      // fare pencereden cikti mi
        POINT p;
        GetCursorPos(&p);
        HWND at = WindowFromPoint(p);
        if (at != h && !IsChild(h, at)) setHover(h, 0);
        return 0;
    }
    case WM_SETTINGCHANGE: pickTheme(h); redraw(h); break;
    case WM_DPICHANGED: {
        const RECT *r = (const RECT *)lp;
        sdpi = HIWORD(wp);
        SetWindowPos(h, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        layout(h);
        redraw(h);
        return 0;
    }
    case WM_DESTROY:
        settingsWnd = NULL;
        hover = 0;
        freeFonts();
        return 0;
    }
    return DefWindowProc(h, msg, wp, lp);
}

static void openSettings(void) {
    if (settingsWnd) {
        ShowWindow(settingsWnd, SW_RESTORE);
        SetForegroundWindow(settingsWnd);
        return;
    }
    static ATOM cls;
    if (!cls) {
        WNDCLASS wc = { 0 };
        wc.lpfnWndProc = settingsProc;
        wc.hInstance = GetModuleHandle(NULL);
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.lpszClassName = L"YampiriAyar";
        cls = RegisterClass(&wc);
    }
    POINT p;
    GetCursorPos(&p);
    MONITORINFO mi = { sizeof mi };
    GetMonitorInfo(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), &mi);
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    HWND h = CreateWindowEx(WS_EX_CONTROLPARENT, L"YampiriAyar", L"Yampiri ayarları", style,
                            mi.rcWork.left, mi.rcWork.top, 100, 100, NULL, NULL, GetModuleHandle(NULL), NULL);
    if (!h) return;
    settingsWnd = h;
    sdpi = GetDpiForWindow(h);
    for (int i = 0; i < ARRAYSIZE(CTL); i++) {
        int id = CTL[i].id, first = id % 10 == 0 || id >= C_CLIMB;
        CreateWindowEx(0, L"BUTTON", CTL[i].text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW |
                       (first ? WS_GROUP : 0), 0, 0, 0, 0, h, (HMENU)(INT_PTR)id, GetModuleHandle(NULL), NULL);
    }
    resize();                                             // kendi resminin onizlemesini de yukler
    show();
    pickTheme(h);
    layout(h);
    syncNames(h);

    RECT r = { 0, 0, S(CLIENT_W), S(CLIENT_H) };
    AdjustWindowRectExForDpi(&r, style, FALSE, WS_EX_CONTROLPARENT, sdpi);
    int w = r.right - r.left, hh = r.bottom - r.top;
    SetWindowPos(h, NULL, (mi.rcWork.left + mi.rcWork.right - w) / 2, (mi.rcWork.top + mi.rcWork.bottom - hh) / 2,
                 w, hh, SWP_NOZORDER | SWP_NOACTIVATE);
    SendMessage(h, WM_SETICON, ICON_SMALL, (LPARAM)nid.hIcon);
    ShowWindow(h, SW_SHOW);
    SetForegroundWindow(h);
    SetFocus(GetDlgItem(h, C_SKIN + skin));
}
