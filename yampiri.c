// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vanti-png
// Yampiri - masaustunde gezen piksel yengec.
// Saf Win32, CRT yok. Derlemek icin: build.bat
#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#define COBJMACROS
#include <shlobj.h>
#include <stdlib.h>

#define GW 32            // sprite genisligi (piksel sanati birimi)
#define GH 28            // sprite yuksekligi
#define GM 12            // izgaranin iki yanindaki pay, yalnizca laptopla calisirken gorunur
#define GS (GW + 2 * GM)
#define FX 16            // konum ve hiz 1/16 piksel tutulur

enum { IDLE, WALK, WAVE, SLEEP, HAPPY, DRAG, FALL, WORK, ANGRY, SCARED, FLEE, LASH };
enum { YAMPIRI_SKIN, FERRIS_SKIN, OWN_SKIN, CLAUDE_SKIN,             // sira ini'de kayitli, degistirme
       DUKE_SKIN, PHP_SKIN, GO_SKIN, TUX_SKIN, GIMP_SKIN, BSD_SKIN, GODOT_SKIN, PUFF_SKIN, SKIN_COUNT };
enum { M_SETTINGS = 1, M_WHIP, M_GIVE, M_SLEEP, M_HIDE, M_QUIT };
#define WM_TRAY         (WM_APP + 1)
#define WM_OPENSETTINGS (WM_APP + 2)

static HWND     wnd, settingsWnd;
static HDC      memdc;
static HBITMAP  dib, olddib;
static UINT32  *bits;
static UINT32   grid[GS * GH];

static int size = 3, scale, W, H, mx;   // mx: GM'nin ekran pikseli, pay yoksa 0
static int state, frame, ticksLeft, dir = 1, flip;
static int x, y, vx, vy;
static int skin, speed = 1, stay, hideFull = 1;
static int anger, mood;   // vurulunca ANGRY ya da FLEE; anger kalan tick, dususte korunur
enum { TUX_NONE, TUX_TYPING, TUX_DONE };
static int tuxCommand;    // kirbac Tux'a degdi: komut yaziliyor ya da yazildi
static int petWhip;       // kirbac petin elinde
static int clawX, clawY;  // kirbaci tutan kiskac, pencereye gore piksel
static int menuOpen, hidden, fullscreen, userHidden, pressed, gazeX, gazeY;
static POINT grab, pressPt, lastPt;
static DWORD lastMove, lastFsCheck;
static UINT32 seed;
static UINT32 lastKey = 0xFFFFFFFF;

#pragma function(memset)
void *memset(void *d, int c, size_t n) { __stosb((unsigned char *)d, (unsigned char)c, n); return d; }

#pragma function(memcpy)
void *memcpy(void *d, const void *s, size_t n) { __movsb((unsigned char *)d, (const unsigned char *)s, n); return d; }

static int rnd(int n) {
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return (int)(seed % (UINT32)n);
}

// ---------------------------------------------------------------- cizim

static UINT32 color(char c) {
    switch (c) {
    case 'M': return 0xFF9D9D34;  // M-O arasi buyuk harfler maskotlar.h'nin
    case 'Y': return 0xFFF2ED66;
    case 'P': return 0xFFFFCCB3;
    case 'U': return 0xFF99836E;
    case 'G': return 0xFF52DC80;
    case 'J': return 0xFF498DC4;
    case 'K': return 0xFF101323;
    case 'N': return 0xFF39415A;
    case 'I': return 0xFFD4DFEE;
    case 'R': return 0xFFD60C21;
    case 'A': return 0xFF99A8E1;
    case 'B': return 0xFF59679F;
    case 'O': return 0xFFFF990E;
    case 'o': return 0xFF12303A;  // kontur
    case 't': return 0xFF2BB5A8;  // kabuk
    case 'l': return 0xFF74E0CF;  // kabuk isigi
    case 'd': return 0xFF1B8484;  // kabuk golgesi, bacaklar
    case 'y': return 0xFFFFC94D;  // kiskac
    case 'h': return 0xFFFFE9A6;  // kiskac isigi
    case 'w': return 0xFFFFFFFF;
    case 'p': return 0xFFFF8FA8;  // yanak
    case 'r': return 0xFFFF4F6D;  // kalp
    case 'z': return 0xFFB9D8FF;
    case 'f': return 0xFFF74C00;  // Ferris
    case 'F': return 0xFFFF8A4C;
    case 'g': return 0xFFA52B00;
    case 'k': return 0xFF1A0E0A;
    case 'c': return 0xFFD97757;  // Claude Code
    case 'e': return 0xFFBC6A4C;  // yan yuzu
    case 's': return 0xFF8E8E8A;  // laptop
    }
    return 0;
}

static void px(int cx, int cy, char c) {
    if (flip) cx = GW - 1 - cx;
    if (cx >= -GM && cy >= 0 && cx < GW + GM && cy < GH) grid[cy * GS + GM + cx] = color(c);
}

static void claw(int cx, int cy) { clawX = (flip ? GW - 1 - cx : cx) * scale; clawY = cy * scale; }

static void box(int cx, int cy, int w, int h, char c) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) px(cx + i, cy + j, c);
}

static void art(int cx, int cy, int w, const char *s) {
    for (int i = 0; s[i]; i++) if (s[i] != '.') px(cx + i % w, cy + i / w, s[i]);
}

static const char BODY[] =
    "....oooooooo...."
    "..oollllllttoo.."
    ".olltttttttttto."
    "olttttttttttttto"
    "ottttttttttttddo"
    "otttttttttttdddo"
    ".odtttttttttddo."
    "..oooooooooooo..";

static const char CLAW_OPEN[] =
    ".oo..oo."
    "ohyooyyo"
    "ohyooyyo"
    "ohyyyyyo"
    "oyyyyyyo"
    ".oyyyyo."
    "..oooo..";

static const char CLAW_SHUT[] =
    "..oooo.."
    ".ohyoyo."
    "ohyyoyyo"
    "ohyyoyyo"
    "oyyyyyyo"
    ".oyyyyo."
    "..oooo..";

static const char CLAW_TINY[] =
    ".o.o."
    "ohoyo"
    "oyyyo"
    ".oyo."
    "..o..";

static const char HEART[] = ".r.r." "rrrrr" "rrrrr" ".rrr." "..r..";
static const char ZED[]   = "zzzz" "..z." ".z.." "zzzz";
static const char VEIN[]  = "r.r.." "..rrr" "rr..." "..r.r" ".r.r.";   // kizginlik isareti
static const char DROP[]  = ".z." "zwz" "zzz" ".z.";

static void eye(int cx, int cy, int mode) {   // mode 0 acik, 1 kapali, 2 mutlu
    box(cx + 1, cy + 5, 3, 3, 'o');
    box(cx + 2, cy + 5, 1, 4, 't');
    box(cx + 1, cy, 3, 5, 'o');
    box(cx, cy + 1, 5, 3, 'o');
    if (mode == 0) {
        box(cx + 1, cy + 1, 3, 3, 'w');
        int gx = flip ? -gazeX : gazeX;
        px(cx + 2 + gx, cy + 2, 'o');
        px(cx + 2 + gx, cy + 2 + (gazeY ? gazeY : 1), 'o');
    } else {
        box(cx + 1, cy + 1, 3, 3, 't');
        if (mode == 1) box(cx + 1, cy + 2, 3, 1, 'o');
        else { px(cx + 1, cy + 3, 'o'); px(cx + 2, cy + 2, 'o'); px(cx + 3, cy + 3, 'o'); }
    }
}

static void yampiri(void) {
    int f = frame, by = 15, air = state == DRAG || state == FALL, walk = state == WALK || state == ANGRY || state == FLEE;
    int fear = state == SCARED || state == FLEE;

    if (walk && (f & 1)) by--;
    if (state == HAPPY && (f & 1)) by -= 2;
    if (state == SLEEP) by = 19;

    if (state != SLEEP) {
        static const signed char legX[6] = { 9, 12, 14, 17, 19, 22 };
        for (int i = 0; i < 6; i++) {
            int out = i < 3 ? -1 : 1, up = 0;
            if (walk) up = ((i + f) & 1);
            if (air) up = ((i + f) & 1) * 2;
            box(legX[i], by + 7, 2, 4 - up + (15 - by > 0 && !air && walk ? 1 : 0), 'd');
            box(legX[i] + out, by + 10 - up, 2, 2, 'o');
        }
    }

    int lift = 0;
    if (state == WAVE) lift = 2 + (f & 1) * 2;
    if (state == HAPPY) lift = 4;
    if (air) lift = 3 + (f & 1);
    if (state == SLEEP) lift = -2;
    if (state == ANGRY) lift = 3 + (f & 1) * 2;
    if (fear) lift = -1;
    if (state == LASH) lift = f == 0 ? 6 : f == 1 ? -1 : 1;

    int open = !petWhip && (state == HAPPY || air || ((state == WAVE || state == ANGRY) && (f & 1)) || (state == IDLE && f % 8 < 2));
    int cy = by - 4 - lift;
    claw(28, cy + 3);
    box(22, by + 3, 4, 2, 'o');
    box(26, cy + 6, 3, by + 5 - (cy + 6), 'o');
    box(27, cy + 6, 1, by + 4 - (cy + 6), 'd');
    art(24, cy, 8, open ? CLAW_OPEN : CLAW_SHUT);

    cy = by - 1 - (state == WAVE ? 0 : lift);
    box(3, cy + 4, 2, by + 5 - (cy + 4), 'o');
    box(4, by + 4, 5, 1, 'o');
    art(1, cy, 5, CLAW_TINY);

    art(8, by, 16, BODY);

    int mode = state == SLEEP ? 1 : state == HAPPY ? 2 : (state == IDLE && f % 11 == 10) ? 1 : 0;
    int ey = state == SLEEP ? by - 4 : by - 6;
    eye(10, ey, mode);
    eye(17, ey, mode);
    if (state == ANGRY || state == LASH) for (int i = 0; i < 5; i++) {      // catik kaslar
        box(10 + i, ey - 1 + i / 2, 1, 2, 'o');
        box(21 - i, ey - 1 + i / 2, 1, 2, 'o');
    }

    char cheek = state == ANGRY ? 'r' : 'p';
    box(10, by + 4, 2, 1, cheek); box(20, by + 4, 2, 1, cheek);
    if (air) box(15, by + 4, 2, 2, 'o');
    else if (state == ANGRY) { px(14, by + 5, 'o'); box(15, by + 4, 2, 1, 'o'); px(17, by + 5, 'o'); }
    else if (fear) for (int i = 0; i < 6; i++) px(13 + i, by + 4 + (i & 1), 'o');
    else { px(14, by + 4, 'o'); px(15, by + 5, 'o'); px(16, by + 5, 'o'); px(17, by + 4, 'o'); }
}

// Ferris: Rust toplulugunun yengeci. Karen Rustad Tolva, CC0 (kamu mali).

static const char FERRIS[] =
    "......f..f..f..f......"
    "...f.ffffffffffff.f..."
    "...ffffffffffffffff..."
    ".f.ffffffffffffffff.f."
    ".ffffffffffffffffffff."
    "ffffffffffffffffffffff"
    ".ffffffffffffffffffff."
    "ffffffffffffffffffffff"
    ".ffffffffffffffffffff."
    "..gggffffffffffffggg.."
    "....gggggggggggggg....";

static const char PINCER_OPEN[] =
    ".ff..f"
    "fff.ff"
    "fff.ff"
    "ffffff"
    ".ffff."
    "..gg..";

static const char PINCER_SHUT[] =
    "..fff."
    "ffff.f"
    "fff.ff"
    "ffffff"
    ".ffff."
    "..gg..";

static void ferris(void) {
    int f = frame, by = 13, air = state == DRAG || state == FALL, walk = state == WALK || state == ANGRY || state == FLEE;
    if (walk && (f & 1)) by--;
    if (state == HAPPY && (f & 1)) by -= 2;
    if (state == SLEEP) by = 16;

    if (state != SLEEP) {
        static const signed char legX[6] = { 7, 10, 13, 17, 20, 23 };
        for (int i = 0; i < 6; i++) {
            int out = i < 3 ? -1 : 1, up = 0;
            if (walk) up = (i + f) & 1;
            if (air) up = ((i + f) & 1) * 2;
            box(legX[i], by + 10, 2, 3 - up, 'g');
            box(legX[i] + out, by + 12 - up, 2, 2, 'g');
        }
    }

    int open = state == HAPPY || air || ((state == WAVE || state == ANGRY) && (f & 1)) || (state == IDLE && f % 8 < 2);
    int fear = state == SCARED || state == FLEE;
    for (int side = 0; side < 2; side++) {
        int lift = 0;
        if (state == WAVE && side) lift = 2 + (f & 1) * 2;
        if (state == HAPPY) lift = 3;
        if (air) lift = 2 + ((f + side) & 1);
        if (state == SLEEP) lift = -4;
        if (state == ANGRY) lift = 1 + ((f + side) & 1) * 2;
        if (fear) lift = -2;
        if (state == LASH && side) lift = f == 0 ? 6 : f == 1 ? -2 : 0;
        int cy = by - 4 - lift;
        if (side) claw(3, cy + 3);
        box(2, cy + 5, 2, by + 8 - (cy + 5), 'g');
        box(2, by + 6, 4, 2, 'g');
        art(0, cy, 6, open && !(petWhip && side) ? PINCER_OPEN : PINCER_SHUT);
        flip ^= 1;
    }

    art(5, by, 22, FERRIS);
    box(10, by + 2, 5, 1, 'F');

    int shut = state == SLEEP || (state == IDLE && f % 11 == 10);
    for (int ex = 11; ex <= 18; ex += 7) {
        if (state == HAPPY) { px(ex, by + 6, 'k'); px(ex + 1, by + 5, 'k'); px(ex + 2, by + 6, 'k'); }
        else if (shut) box(ex, by + 6, 3, 1, 'k');
        else {
            box(ex, by + 4, 3, 4, 'k');
            box(ex + 1 + (flip ? -gazeX : gazeX), by + 4 + (gazeY < 0 ? 0 : 1), 1, 2, 'w');
        }
    }
    if (state == ANGRY || state == LASH) for (int i = 0; i < 4; i++) {
        box(10 + i, by + 2 + i / 2, 1, 2, 'k');
        box(21 - i, by + 2 + i / 2, 1, 2, 'k');
    }
    if (air) box(15, by + 7, 2, 2, 'k');
    else if (state == ANGRY) { px(14, by + 9, 'k'); box(15, by + 8, 2, 1, 'k'); px(17, by + 9, 'k'); }
    else if (fear) for (int i = 0; i < 4; i++) px(14 + i, by + 8 + (i & 1), 'k');
    else { px(14, by + 7, 'k'); box(15, by + 8, 2, 1, 'k'); px(17, by + 7, 'k'); }
}

// Claude Code'un maskotu, Anthropic'in karakteri. Terminaldeki logonun tam 2
// kati: her sey 2 piksellik bloklarla hizali, golge ve kontur yok.
enum { P_STOW, P_SPIN, P_HOLD, P_SWING, P_PLACE, P_LOOK, P_JUMP, P_TURN, P_LIFT, P_FOLD, P_HIDE,
       P_TYPE1, P_TYPE2, P_TYPE3 };
#define WORK_OUT 7       // kapanisin kare sayisi

// Laptopu cikar, kur, yaz, topla. Yazma kismi ticksLeft kadar uzar.
static int workPose(void) {
    static const char OPEN[] = { P_STOW, P_STOW, P_STOW, P_STOW, P_SPIN, P_HOLD, P_HOLD, P_HOLD,
                               P_SWING, P_PLACE, P_LOOK, P_LOOK, P_JUMP, P_TURN };
    static const char TYPE[] = { P_TYPE1, P_TYPE2, P_TYPE3, P_TYPE2, P_TYPE1, P_TYPE3, P_TYPE1, P_TYPE2, P_TYPE2, P_TYPE3 };
    static const char CLOSE[WORK_OUT] = { P_LIFT, P_LIFT, P_FOLD, P_FOLD, P_HIDE, P_HIDE, P_HIDE };
    if (frame < sizeof OPEN) return OPEN[frame];
    if (ticksLeft <= WORK_OUT) return CLOSE[WORK_OUT - max(ticksLeft, 1)];
    return TYPE[frame % sizeof TYPE];
}

static void laptop(int cx, int cy) {         // sol alt kosesi, kapagi yana acik
    box(cx, cy, 8, 2, 's');
    for (int i = 0; i < 4; i++) box(cx + 6 + i * 2, cy - 2 - i * 2, 3, 2, 's');
}

static void claudeSide(int p) {              // yana donmus, laptopun basinda
    int big = p == P_TURN || p == P_LIFT, by = big ? 8 : 10;
    static const signed char legX[4] = { 6, 10, 19, 23 };
    laptop(29, p == P_LIFT ? 21 : 25);
    for (int i = 0; i < 4; i++) {
        box(legX[i], 23, 2, 2, i ? 'c' : 'e');
        box(legX[i] - 1, 25, 2, 2, i ? 'c' : 'e');
    }
    box(4, by, 24, 23 - by, 'c');
    box(4, by, 6, 23 - by, 'e');
    box(14, by + 3, 2, big ? 5 : 4, 'k');
    box(26, by + 3, 2, big ? 5 : 4, 'k');
    switch (p) {
    case P_TURN: case P_LIFT:
        box(28, by + 2, 2, 13, 'c'); box(30, by + 4, 2, 10, 'c'); break;
    case P_TYPE1: box(28, by + 6, 4, 5, 'c'); break;
    case P_TYPE2: box(28, by + 5, 3, 4, 'c'); box(28, by + 11, 4, 4, 'e'); break;
    case P_TYPE3: box(28, by + 5, 4, 9, 'c'); break;
    }
}

static void claudeWork(void) {
    int p = workPose(), by = 7, armL = 8, armR = 8, eyes = 4;
    if (p == P_TURN || p == P_LIFT || p >= P_TYPE1) { claudeSide(p); return; }
    if (p == P_STOW || p == P_HIDE) { by = 9; armL = 3; armR = 10; eyes = 6; }
    if (p == P_JUMP) { by = 5; armL = armR = -3; eyes = 7; }
    if (p == P_SPIN) armR = 3;
    if (p == P_HOLD) armR = 0;
    if (p == P_PLACE) armR = 12;

    static const signed char legX[4] = { 6, 10, 20, 24 };
    for (int i = 0; i < 4; i++) box(legX[i], 23, 2, 4, 'c');
    box(4, by, 24, 23 - by, 'c');
    if (p == P_JUMP) {
        box(4, by, 2, 23 - by, 'e');
        box(7, by + armL, 4, 4, 'c');
        box(25, by + armR, 4, 5, 'c');
    } else {
        if (p != P_FOLD) box(0, by + armL, 4, 4, 'c');
        box(28, by + armR, p == P_STOW || p == P_HIDE ? 3 : 4, 4, 'c');
    }
    switch (p) {
    case P_SPIN:
        box(28, 4, 3, 2, 's'); box(30, 6, 4, 2, 's'); box(32, 8, 5, 3, 's'); break;
    case P_HOLD:
        box(28, 5, 10, 2, 's'); box(36, 0, 2, 6, 's'); break;
    case P_SWING: laptop(29, 17); break;
    case P_PLACE: case P_JUMP: laptop(29, 25); break;
    case P_LOOK:
        box(29, 25, 8, 2, 's'); box(36, 23, 4, 2, 's'); box(40, 21, 4, 2, 's'); break;
    case P_FOLD:                             // kapali laptopu arkasina goturuyor
        box(28, by + 6, 4, 2, 's'); box(30, by + 8, 6, 2, 's'); box(32, by + 10, 6, 2, 's');
        box(4, by, 2, 16, 'e'); box(2, by + 7, 5, 5, 'c'); break;
    }
    if (p == P_STOW) box(7, by + eyes + 2, 4, 2, 'k');    // goz kirpar
    else box(8, by + eyes, 2, 4, 'k');
    box(22, by + eyes, 2, 4, 'k');
}

static void claude(void) {
    if (state == WORK) { claudeWork(); return; }
    int f = frame, by = 7, tall = 16, leg = 4, air = state == DRAG || state == FALL, walk = state == WALK || state == ANGRY || state == FLEE;
    if (walk && (f & 1)) by--;
    if (state == HAPPY && (f & 1)) by -= 2;
    if (state == SLEEP) { by = 15; tall = 10; leg = 2; }

    static const signed char legX[4] = { 6, 10, 20, 24 };
    for (int i = 0; i < 4; i++) {
        int up = 0;
        if (walk) up = ((i + f) & 1) * 2 - (f & 1);   // basan bacak yerde kalir
        if (air) up = ((i + f) & 1) * 2;
        box(legX[i], by + tall, 2, leg - up, 'c');
    }

    box(4, by, 24, tall, 'c');
    for (int side = 0; side < 2; side++) {
        int lift = 0;
        if (state == IDLE && f % 8 < 2 && !petWhip) lift = 2;
        if (state == WALK) lift = ((f + side) & 1) * 2;
        if (state == WAVE && !side) lift = 2 + (f & 1) * 4;
        if (state == HAPPY) lift = 6;
        if (air) lift = 2 + ((f + side) & 1) * 4;
        if (state == SLEEP) lift = 2;
        if (state == ANGRY) lift = ((f + side) & 1) * 6;
        if (state == SCARED || state == FLEE) lift = -4;
        if (state == LASH && !side) lift = f == 0 ? 10 : f == 1 ? 0 : 2;
        if (!side) claw(30, by + 10 - lift);
        box(28, by + 8 - lift, 4, 4, 'c');
        flip ^= 1;
    }

    int shut = state == SLEEP || (state == IDLE && f % 11 == 10);
    int look = state == WALK ? 2 : (flip ? -gazeX : gazeX) * 2;
    for (int ex = 8; ex <= 22; ex += 14) {
        if (state == HAPPY) {
            box(ex, by + 4, 2, 2, 'k');
            box(ex - 2, by + 6, 2, 2, 'k');
            box(ex + 2, by + 6, 2, 2, 'k');
        }
        else if (state == ANGRY || state == LASH) {        // kas ice dogru iner, goz kisik
            int in = ex < 16 ? 2 : -2;
            box(ex - in, by + 2, 2, 2, 'k');
            box(ex, by + 4, 2, 4, 'k');
            box(ex + in, by + 6, 2, 2, 'k');
        }
        else if (shut) box(ex - 1, by + (state == SLEEP ? 4 : 6), 4, 2, 'k');
        else box(ex + look, by + 4 + gazeY * 2, 2, 4, 'k');
    }
}

#include "maskotlar.h"

static void compose(void) {
    flip = dir < 0;
    memset(grid, 0, sizeof grid);
    if (skin == FERRIS_SKIN) ferris();
    else if (skin == CLAUDE_SKIN) claude();
    else if (skin >= DUKE_SKIN) {
        mascot();
        if (state == WORK) activity();
        if (state == ANGRY || state == FLEE) reaction();
    } else yampiri();

    flip = 0;
    if (state == HAPPY) art(13, 1 - (frame & 1), 5, HEART);
    if (state == SLEEP) {
        int k = frame % 4;
        if (k > 0) art(dir > 0 ? 7 : 21, 12 - k * 2, 4, ZED);
        if (k > 2) art(dir > 0 ? 11 : 17, 1, 4, ZED);
    }
    if (state == ANGRY && frame % 6 < 4) art(dir > 0 ? 3 : 24, 0, 5, VEIN);
    if (state == SCARED || state == FLEE) art(dir > 0 ? 3 : 26, frame % 8 / 2, 3, DROP);
}

// ---------------------------------------------------------- ozel sprite
// sprites\idle.png varsa yengec yerine o kullanilir. Dosya adindaki sayi yan
// yana kare sayisidir: walk_4.png = 4 kare. Eksik durumlar idle'a duser.

typedef struct { int n; UINT32 *px; } Strip;
static Strip strips[FALL + 1];
static int custom, pad;      // pad: idle'in altindaki saydam satirlar
static int haveOwn, sprW, sprH;
static const WCHAR *const NAMES[] = { L"idle", L"walk", L"wave", L"sleep", L"happy", L"drag", L"fall" };

typedef struct { UINT32 ver; void *cb; BOOL noThread, noCodecs; } GpInput;
typedef struct { UINT w, h; INT stride, fmt; void *scan; UINT_PTR res; } GpData;
static int (WINAPI *gpStart)(ULONG_PTR *, const GpInput *, void *);
static void (WINAPI *gpStop)(ULONG_PTR);
static int (WINAPI *gpLoad)(const WCHAR *, void **);
static int (WINAPI *gpWidth)(void *, UINT *);
static int (WINAPI *gpHeight)(void *, UINT *);
static int (WINAPI *gpLock)(void *, const void *, UINT, INT, GpData *);
static int (WINAPI *gpUnlock)(void *, GpData *);
static int (WINAPI *gpFree)(void *);

static void spriteDir(WCHAR *out) {   // sonunda ters bolu olur
    DWORD n = GetModuleFileName(NULL, out, MAX_PATH);
    while (n && out[n - 1] != '\\') n--;
    out[n] = 0;
    lstrcat(out, L"sprites\\");
}

static int findStrip(const WCHAR *name, WCHAR *path) {   // kare sayisi, yoksa 0
    WCHAR pat[MAX_PATH + 32];
    WIN32_FIND_DATA fd;
    int len = lstrlen(name), n = 0;
    spriteDir(path);
    lstrcpy(pat, path); lstrcat(pat, name); lstrcat(pat, L"*.png");
    HANDLE f = FindFirstFile(pat, &fd);
    if (f == INVALID_HANDLE_VALUE) return 0;
    do {
        const WCHAR *p = fd.cFileName + len;
        if (*p == '.') n = 1;
        else if (*p == '_') for (p++; *p >= '0' && *p <= '9' && n < 1000; p++) n = n * 10 + *p - '0';
        if (*p != '.' || n < 1 || n > 64) n = 0;
    } while (!n && FindNextFile(f, &fd));
    FindClose(f);
    if (n && lstrlen(path) + lstrlen(fd.cFileName) < MAX_PATH + 32) lstrcat(path, fd.cFileName);
    return n;
}

// Bir kareyi W x H icine alttan hizali sigdirir. Kucultmede ortalama alinir,
// buyutmede pikseller keskin kalir.
static void fit(const GpData *d, int sx, int fw, UINT32 *out) {
    int fh = d->h, tw = MulDiv(H, fw, fh), th = H;
    if (tw > W) { tw = W; th = MulDiv(W, fh, fw); }
    if (tw < 1) tw = 1;
    if (th < 1) th = 1;
    int ox = (W - tw) / 2, oy = H - th;
    for (int j = 0; j < th; j++) {
        int y0 = (int)((INT64)j * fh / th), y1 = (int)((INT64)(j + 1) * fh / th);
        if (y1 <= y0) y1 = y0 + 1;
        for (int i = 0; i < tw; i++) {
            int x0 = (int)((INT64)i * fw / tw), x1 = (int)((INT64)(i + 1) * fw / tw);
            if (x1 <= x0) x1 = x0 + 1;
            UINT64 a = 0, r = 0, g = 0, b = 0;
            for (int v = y0; v < y1; v++) {
                const UINT32 *row = (const UINT32 *)((const BYTE *)d->scan + (INT_PTR)v * d->stride) + sx;
                for (int u = x0; u < x1; u++) {
                    UINT32 c = row[u];
                    a += c >> 24; r += c >> 16 & 255; g += c >> 8 & 255; b += c & 255;
                }
            }
            UINT64 k = (UINT64)(y1 - y0) * (x1 - x0);
            out[(oy + j) * W + ox + i] = (UINT32)(a / k) << 24 | (UINT32)(r / k) << 16 |
                                         (UINT32)(g / k) << 8 | (UINT32)(b / k);
        }
    }
}

static int loadStrip(int s) {
    WCHAR path[MAX_PATH + 32];
    int n = findStrip(NAMES[s], path), ok = 0;
    void *img = NULL;
    UINT iw = 0, ih = 0;
    GpData d = { 0 };
    if (!n || gpLoad(path, &img)) return 0;
    gpWidth(img, &iw); gpHeight(img, &ih);
    int fw = (int)iw / n, fh = (int)ih;
    if (fw > 0 && fh > 0 && iw <= 16384 && ih <= 8192 &&
        !gpLock(img, NULL, 1, 0xE200B, &d)) {            // salt okunur, 32bpp PARGB
        if (s == IDLE) {
            int k = (H + fh / 2) / fh;                   // piksel sanatinda tam kat
            if (k > 0) H = k * fh;
            W = MulDiv(H, fw, fh);
            if (W < 8) W = 8;
            if (W > 4 * H) W = 4 * H;
        }
        UINT32 *px = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (SIZE_T)W * H * 4 * n);
        if (px) {
            for (int i = 0; i < n; i++) fit(&d, i * fw, fw, px + (SIZE_T)W * H * i);
            strips[s].n = n; strips[s].px = px;
            ok = 1;
        }
        gpUnlock(img, &d);
    }
    gpFree(img);
    return ok;
}

static void measurePad(void) {
    SIZE_T row = 0, rows = (SIZE_T)H * strips[IDLE].n;
    pad = H;
    for (; row < rows; row++)
        for (int i = 0; i < W; i++)
            if (strips[IDLE].px[row * W + i] >> 24 > 16) {
                int below = H - 1 - (int)(row % H);
                if (below < pad) pad = below;
                break;
            }
    if (pad == H) pad = 0;
}

// GDI+ yalnizca PNG cozulurken bellekte durur.
static void readStrips(void) {
    for (int s = IDLE; s <= FALL; s++) {
        if (strips[s].px) HeapFree(GetProcessHeap(), 0, strips[s].px);
        strips[s].px = NULL; strips[s].n = 0;
    }
    custom = 0;
    pad = scale;             // yengecin en alt satiri bos
    WCHAR path[MAX_PATH + 32];
    if (!findStrip(NAMES[IDLE], path)) return;
    HMODULE m = LoadLibraryEx(L"gdiplus.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!m) return;
    GpInput in = { 1 };
    ULONG_PTR token;
    if ((*(FARPROC *)&gpStart  = GetProcAddress(m, "GdiplusStartup")) &&
        (*(FARPROC *)&gpStop   = GetProcAddress(m, "GdiplusShutdown")) &&
        (*(FARPROC *)&gpLoad   = GetProcAddress(m, "GdipCreateBitmapFromFile")) &&
        (*(FARPROC *)&gpWidth  = GetProcAddress(m, "GdipGetImageWidth")) &&
        (*(FARPROC *)&gpHeight = GetProcAddress(m, "GdipGetImageHeight")) &&
        (*(FARPROC *)&gpLock   = GetProcAddress(m, "GdipBitmapLockBits")) &&
        (*(FARPROC *)&gpUnlock = GetProcAddress(m, "GdipBitmapUnlockBits")) &&
        (*(FARPROC *)&gpFree   = GetProcAddress(m, "GdipDisposeImage")) &&
        !gpStart(&token, &in, NULL)) {
        custom = loadStrip(IDLE);
        if (custom) {
            for (int s = WALK; s <= FALL; s++) loadStrip(s);
            measurePad();
        }
        gpStop(token);
    }
    FreeLibrary(m);
}

static void loadSprites(void) {
    int w = W, h = H;
    if (skin != OWN_SKIN && !settingsWnd) return;
    readStrips();
    haveOwn = custom; sprW = W; sprH = H;
    if (skin != OWN_SKIN) { custom = 0; W = w; H = h; pad = scale; }
}

static const Strip *strip(void) {
    static const char LIKE[] = { IDLE, WALK, WAVE, SLEEP, HAPPY, DRAG, FALL, IDLE, WALK, IDLE, WALK, WAVE };
    int s = state == FALL && !strips[FALL].px ? DRAG : LIKE[state];
    return &strips[strips[s].px ? s : IDLE];
}

// Tek karelik resim de canli dursun diye yururken ve sevinirken ziplatilir.
static int hop(void) {
    if (!custom || strip()->n > 1 || !(frame & 1)) return 0;
    return state == WALK || state == ANGRY || state == FLEE ? scale : state == HAPPY ? 4 * scale : 0;
}

// Pencere yalnizca laptopla calisirken iki yana genisler; x ve W hep govdenindir.
static int side(void) { return state == WORK ? mx : 0; }

// Tedirginken titrer. Destek kontrolunden onceki karede yerinde durur.
static int shake(void) { return state == SCARED && !(frame & 1) ? (scale + 1) / 2 : 0; }

static void present(void) {
    if (custom) {
        const Strip *s = strip();
        clawX = dir > 0 ? W * 7 / 8 : W / 8; clawY = H / 2;
        const UINT32 *in = s->px + (SIZE_T)W * H * (frame % s->n);
        for (int j = 0; j < H; j++)
            for (int i = 0; i < W; i++)
                bits[j * W + i] = in[j * W + (dir < 0 ? W - 1 - i : i)];
    } else {
        compose();
        int from = mx - side(), to = mx + W + side();
        for (int j = 0; j < H; j++)
            for (int i = from; i < to; i++)
                bits[j * (W + 2 * mx) + i] = grid[(j / scale) * GS + (i + GM * scale - mx) / scale];
    }
    SIZE sz = { W + 2 * side(), H };
    POINT src = { mx - side(), 0 }, dst = { x / FX - side() + shake(), y / FX - hop() };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    UpdateLayeredWindow(wnd, NULL, &dst, &sz, memdc, &src, 0, &bf, ULW_ALPHA);
}

static void whipNudge(void);

// Goruntu ayniysa yalnizca pencere tasinir, yeniden cizilmez.
static void show(void) {
    UINT32 key = state | (state == WORK && skin == CLAUDE_SKIN ? workPose() : frame % (custom ? strip()->n : 88)) << 4 | (dir > 0) << 12;
    if (!custom) key |= (gazeX + 1) << 13 | (gazeY + 1) << 15;
    if (key != lastKey) { lastKey = key; present(); }
    else SetWindowPos(wnd, NULL, x / FX - side() + shake(), y / FX - hop(), 0, 0,
                      SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
    if (petWhip) whipNudge();
}

static void resize(void) {
    int s = MulDiv(size, GetDpiForWindow(wnd), 96);
    int footX = x + W * FX / 2, foot = y + (H - pad) * FX;
    scale = s < 1 ? 1 : s;
    W = GW * scale; H = GH * scale;
    custom = 0; pad = scale;
    loadSprites();
    x = footX - W * FX / 2; y = foot - (H - pad) * FX;
    mx = skin >= CLAUDE_SKIN ? GM * scale : 0;

    BITMAPINFO bi = { 0 };
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = W + 2 * mx;
    bi.bmiHeader.biHeight = -H;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    UINT32 *nb;
    HBITMAP n = CreateDIBSection(memdc, &bi, DIB_RGB_COLORS, (void **)&nb, NULL, 0);
    if (!n) ExitProcess(1);
    HBITMAP prev = SelectObject(memdc, n);
    if (dib) DeleteObject(dib); else olddib = prev;
    dib = n; bits = nb;
    lastKey = 0xFFFFFFFF;
}

#include "kirbac.h"

// ------------------------------------------------------------- davranis

static RECT workArea(void) {
    POINT c = { x / FX + W / 2, y / FX + H / 2 };
    MONITORINFO mi = { sizeof mi };
    GetMonitorInfo(MonitorFromPoint(c, MONITOR_DEFAULTTONEAREST), &mi);
    return mi.rcWork;
}

// Duruma gore uyanma araligi: hareket yoksa islemci neredeyse hic uyanmaz.
static void arm(void) {
    if (userHidden) { KillTimer(wnd, 1); return; }
    UINT ms = 400, slack = 100;
    switch (state) {
    case WALK:  ms = 70;   slack = 10;  break;
    case WAVE:  ms = 180;  slack = 30;  break;
    case HAPPY: ms = 140;  slack = 20;  break;
    case DRAG:  ms = 120;  slack = 20;  break;
    case FALL:  ms = 16;   slack = TIMERV_COALESCING_MIN; break;
    case SLEEP: ms = 1000; slack = 300; break;
    case WORK:  ms = 100;  slack = 20;  break;
    case FLEE:
    case ANGRY: ms = 16;   slack = TIMERV_COALESCING_MIN; break;
    case SCARED: ms = 90;  slack = 15;  break;
    case LASH:  ms = 33;   slack = 5;   break;
    }
    if (custom && strip()->n > 1 && (state == IDLE || state == SLEEP)) { ms /= 2; slack /= 2; }
    if (hidden) { ms = 3000; slack = 1000; }
    SetCoalescableTimer(wnd, 1, ms, NULL, slack);
}

// ------------------------------------------------------------ tirmanma
// Ekrandan kucuk bir parca okunup ustune basilacak yerler aranir: ustu bos
// yazi satirlari ve duz yatay kenarlar. Goruntu bellekten cikmaz.

enum { P_TEXT, P_EDGE };
enum { LAND_ANY, LAND_NEAR, LAND_FLOOR };   // duserken nereye konabilir
typedef struct { int y, kind, lum; } Plat;

static int climb = 1, landOn, sliding, perched, scanned, scanX, jumpTicks, jumpX, jumpY;
static Plat perch, below;

static int footY(void)   { return y / FX + H - pad; }
static int centerX(void) { return x / FX + W / 2; }
static int footW(void)   { return W / 2; }

static BYTE *cap;        // parlaklik, satir satir
static int capW, capH;

static int grabScreen(int cx, int top, int w, int h) {
    int ok = 0;
    capW = w; capH = h;
    cap = NULL;
    if (w < 8 || h < 1) return 0;
    BITMAPINFO bi = { 0 };
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    UINT32 *p;
    HDC scr = GetDC(NULL), dc = CreateCompatibleDC(scr);
    HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&p, NULL, 0);
    if (b) {
        HBITMAP old = SelectObject(dc, b);
        if (BitBlt(dc, 0, 0, w, h, scr, cx - w / 2, top, SRCCOPY) &&
            (cap = HeapAlloc(GetProcessHeap(), 0, (SIZE_T)w * h))) {
            GdiFlush();
            for (int i = 0; i < w * h; i++)
                cap[i] = (BYTE)(((p[i] >> 16 & 255) * 2 + (p[i] >> 8 & 255) * 5 + (p[i] & 255)) >> 3);
            whipMask(cap, cx - w / 2, top, w, h);
            ok = 1;
        }
        SelectObject(dc, old);
        DeleteObject(b);
    }
    DeleteDC(dc);
    ReleaseDC(NULL, scr);
    return ok;
}

static void dropScreen(void) { HeapFree(GetProcessHeap(), 0, cap); cap = NULL; }

static int ink(int r) {              // satirdaki keskin yatay gecis sayisi
    const BYTE *p = cap + r * capW;
    int n = 0;
    for (int i = 1; i < capW; i++) n += abs(p[i] - p[i - 1]) > 40;
    return n;
}

static int inkSum(int r, int rows) {
    int n = 0;
    for (; rows-- && r < capH; r++) n += ink(r);
    return n;
}

static int isEdge(int r) {           // satir boydan boya ustundekinden farkli mi
    const BYTE *p = cap + r * capW, *q = p - capW;
    int n = 0;
    for (int i = 0; i < capW; i++) n += abs(p[i] - q[i]) > 16;
    return n * 10 >= capW * 9;
}

// [top, bottom) araligindaki basilabilir yerleri yukaridan asagi bulur.
static int scan(int cx, int top, int bottom, Plat *out, int max) {
    int n = 0, quiet = 0, clear = 4;     // clear: kenar icin, tarama basi bos sayilir
    if (bottom - top < 2 || !grabScreen(cx, top, footW(), bottom - top)) return 0;
    for (int r = 1; r < capH && n < max; r++) {
        int k = ink(r) > 2, e = isEdge(r);
        if ((e && clear >= 4) || (quiet >= 4 && k && inkSum(r, 10) >= capW)) {
            out[n].y = top + r;
            out[n].kind = e ? P_EDGE : P_TEXT;
            out[n].lum = cap[r * capW + capW / 2];
            n++;
        }
        quiet = k || e ? 0 : quiet + 1;
        clear = k || e ? 0 : clear + 1;
    }
    dropScreen();
    return n;
}

// Bastigi sey hala orada mi? Kenarda, ayak hizasindaki satir ustundekiyle
// karsilastirilir. Petin kendi pikselleri sayilmaz.
static int supported(void) {
    int ok, n = 0, seen = 0, text = perch.kind == P_TEXT;
    int w = text ? footW() : footW() * 4 / 3;
    if (!grabScreen(centerX(), text ? perch.y : perch.y - 1, w, text ? 12 : 2)) return 1;
    if (text) ok = inkSum(0, 12) >= capW / 2;
    else {
        const UINT32 *own = bits + (H - pad - 1) * (W + 2 * mx) + mx + W / 2 - w / 2;
        for (int i = 0; i < w; i++)
            if (!(own[i] >> 24)) { seen++; n += abs(cap[w + i] - cap[i]) > 16; }
        ok = n * 10 >= seen * 4;
        if (seen < w / 6) {
            for (n = 0, seen = 0; seen < w; seen++) n += abs(cap[w + seen] - perch.lum) < 14;
            ok = n * 10 >= w * 6;
        }
    }
    dropScreen();
    return ok;
}

static void enter(int s);

// Yukarida ya da yanda uygun bir yer bulursa oraya zipler.
static int tryJump(RECT wa) {
    Plat p[32];
    int foot = footY(), top = foot - 4 * H;
    if (top < wa.top + H) top = wa.top + H;
    if (foot - H / 4 - top < 12) return 0;
    for (int t = 0; t < 3; t++) {
        int cx = centerX() + (rnd(2) ? 1 : -1) * (W + rnd(2 * W));
        if (cx < wa.left + W / 2 || cx > wa.right - W / 2) continue;
        int n = scan(cx, top, foot - H / 4, p, 32);
        if (!n) continue;
        Plat to = p[rnd(n)];
        int rise = (foot - to.y) * FX, need = rise + H * FX / 3, up = 1, down = 1;
        while (7 * up * (up - 1) < need) up++;
        while (7 * down * (down + 1) < 7 * up * (up - 1) - rise) down++;
        jumpX = (cx - W / 2) * FX;
        jumpY = (to.y - H + pad) * FX;
        dir = jumpX > x ? 1 : -1;
        enter(FALL);
        perch = to;
        jumpTicks = up + down;
        vy = -14 * up;
        vx = (jumpX - x) / jumpTicks;
        return 1;
    }
    return 0;
}

static void enter(int s) {
    if (skin != TUX_SKIN || (s != WORK && (s != FALL || tuxCommand == TUX_DONE)))
        tuxCommand = TUX_NONE;
    state = s; frame = 0; sliding = 0;
    if (s == DRAG || s == FALL) perched = scanned = jumpTicks = landOn = 0;
    else if (s != ANGRY && s != FLEE) anger = 0;
    switch (s) {
    case IDLE:  ticksLeft = petWhip ? 2 + rnd(6) : 6 + rnd(16); break;
    case WALK:  ticksLeft = 40 + rnd(120); if (rnd(2)) dir = -dir; break;
    case WAVE:  ticksLeft = 10; break;
    case HAPPY: ticksLeft = 12; break;
    case SLEEP: ticksLeft = 40 + rnd(80); break;
    case SCARED: ticksLeft = 16 + rnd(18); break;
    case WORK: {                                       // laptop ekranda kalacak yone acilir
        RECT wa = workArea();
        ticksLeft = tuxCommand ? 25 : skin == CLAUDE_SKIN ? 80 + rnd(60) : 42 + rnd(20);
        if (x / FX + W + mx > wa.right) dir = -1;
        else if (x / FX - mx < wa.left) dir = 1;
        break;
    }
    }
    gazeX = gazeY = 0;
    arm();
    show();
}

static void settle(void) { enter(tuxCommand == TUX_TYPING ? WORK : anger > 0 ? mood : IDLE); }   // yere ya da bir seyin ustune kondu

static int running(void) { return state == ANGRY || state == FLEE; }

static void scare(void) {
    if (skin == TUX_SKIN) {
        mood = ANGRY;
        anger = 150;
        if (state != DRAG && state != FALL) enter(ANGRY);
    } else if (state != DRAG && state != FALL && !running()) enter(SCARED);
}

// Bazen kizip sagi solu birbirine katar, bazen korkup kirbactan uzaga kacar.
// Tux kacmaz, terminal acip kirbaci kaldirir.
static void whipped(int fromX) {
    if (skin == TUX_SKIN) {
        if (tuxCommand == TUX_TYPING) return;
        tuxCommand = TUX_TYPING;
        if (state != FALL) enter(WORK);
        return;
    } else if (skin == GO_SKIN) mood = FLEE;
    else if (skin == BSD_SKIN || skin == PUFF_SKIN) mood = ANGRY;
    else mood = rnd(2) ? ANGRY : FLEE;
    anger = mood == ANGRY ? 250 : 130;                     // 16 ms'lik tick
    if (state == FALL) return;                             // konunca baslar
    dir = centerX() < fromX ? -1 : 1;
    enter(mood);
}

// Kirbac petteyken: erisebildigi bir yaziyi, yoksa bir kenari, o da yoksa havayi kirbaclar.
static void lash(void) {
    Plat p[32];
    RECT wa = workArea();
    int cx = x / FX + clawX, cy = y / FX + clawY, reach = whipReach(), found = 0;
    POINT to = { 0 };
    for (int t = 0; t < 4 && found < 2; t++) {
        int out = W + rnd(max(reach - W, 1)), tx = centerX() + (rnd(2) ? out : -out);
        if (tx < wa.left + W / 4 || tx > wa.right - W / 4) continue;
        int dx = abs(tx - cx), dy = dx < reach ? (int)root64((INT64)reach * reach - (INT64)dx * dx) : 0;
        int n = scan(tx, max(cy - dy, wa.top), min(cy + dy, wa.bottom), p, 32);
        for (int k = n ? rnd(n) : 0, i = 0; i < n; i++, k = (k + 1) % n) {
            int good = p[k].kind == P_TEXT ? 2 : 1;
            if (good > found) { found = good; to.x = tx; to.y = p[k].y + (good == 2 ? 6 : 0); }
        }
    }
    if (!found) {
        int out = W + rnd(max(reach * 7 / 10 - W, 1));
        to.x = cx + (rnd(2) ? out : -out);
        to.y = cy - rnd(reach * 7 / 10);
    }
    dir = to.x > centerX() ? 1 : -1;
    enter(LASH);
    whipAim(to);
}

static void next(void) {
    int r = rnd(100);
    if (state == LASH && petWhip && rnd(100) < 45) lash();  // arka arkaya
    else if (state != IDLE) enter(IDLE);
    else if (petWhip && rnd(100) < 60) lash();
    else if (whipOut() && !petWhip && rnd(100) < 35) scare();
    else if (skin >= CLAUDE_SKIN && !(skin == CLAUDE_SKIN ? petWhip : whipOut()) && rnd(100) < 20) enter(WORK);
    else if (r < 15) enter(WAVE);
    else if (r < 28 && !whipOut()) enter(SLEEP);          // kirbac ortadayken uyuyamaz
    else if (r < 45 && perched && !stay) {             // kendi istegiyle asagi atlar
        enter(FALL);
        landOn = LAND_FLOOR;
        vx = dir * 3 * FX; vy = -6 * FX;
    }
    else if (r < 62 && climb && !stay && tryJump(workArea())) return;
    else enter(stay ? IDLE : WALK);
}

static void look(void) {
    POINT p;
    if (!GetCursorPos(&p)) return;
    if (state == SCARED && whipOut()) { p.x = hand.x / WQ; p.y = hand.y / WQ; }
    int dx = p.x - (x / FX + W / 2), dy = p.y - (y / FX + H / 2);
    gazeX = dx > W ? 1 : dx < -W ? -1 : 0;
    gazeY = dy < -H ? -1 : 0;
}

static void refreshHidden(void) {
    int h = fullscreen || userHidden;
    if (h != hidden) {
        hidden = h;
        ShowWindow(wnd, hidden ? SW_HIDE : SW_SHOWNOACTIVATE);
        whipShow(!hidden);
    }
    arm();
}

// Tam ekran oyun, film ya da sunumda ortadan kaybolur.
static void checkFullscreen(void) {
    DWORD now = GetTickCount();
    if (now - lastFsCheck < 2500) return;
    lastFsCheck = now;
    QUERY_USER_NOTIFICATION_STATE q;
    int full = hideFull && SUCCEEDED(SHQueryUserNotificationState(&q)) &&
               (q == QUNS_BUSY || q == QUNS_RUNNING_D3D_FULL_SCREEN || q == QUNS_PRESENTATION_MODE);
    if (full == fullscreen) return;
    fullscreen = full;
    refreshHidden();
}

static void fall(RECT wa) {
    int left = wa.left * FX, right = (wa.right - W) * FX, floor = (wa.bottom - H + pad) * FX;
    static int n;
    if ((++n & 7) == 0) frame = (frame + 1) % 9240;

    if (jumpTicks) {
        vy += 14; x += vx; y += vy;
        if (--jumpTicks == 0) {
            x = jumpX; y = jumpY; vx = vy = 0;
            perched = 1;
            settle();
        } else show();
        return;
    }

    if (!sliding) {
        if (climb && landOn != LAND_FLOOR && vy >= 0 && (!scanned || abs(centerX() - scanX) > footW() / 2)) {
            scanned = 1; scanX = centerX();
            // Ustunde durunca tamamen ekranda kalacagi yerler: ekranin ust cizgisi sayilmaz.
            int from = max(footY(), wa.top + H), to = wa.bottom;
            if (landOn == LAND_NEAR) to = min(to, footY() + H * 3 / 2);
            if (!scan(scanX, from, to, &below, 1)) {
                below.y = 0x7FFFFFFF;
                if (landOn == LAND_NEAR) landOn = LAND_FLOOR;
            }
        }
        vy += 14;
        if (vy > 60 * FX) vy = 60 * FX;
        y += vy;
    }
    x += vx;
    if (x < left)  { x = left;  vx = -vx / 2; }
    if (x > right) { x = right; vx = -vx / 2; }

    if (sliding) {
        vx -= vx / 12;
        if (perched && (n & 1) && !supported()) perched = sliding = scanned = 0;   // kenardan ucar
        else if (abs(vx) < 2 * FX) { vx = 0; settle(); return; }
        show();
        return;
    }

    int land = climb && scanned && vy > 0 && below.y < wa.bottom && footY() >= below.y;
    if (land) y = (below.y - H + pad) * FX;
    else if (y >= floor) y = floor;
    else { show(); return; }

    if (vy > 14 * FX) { vy = -vy / 3; vx = vx * 2 / 3; scanned = 0; }
    else {
        vy = 0;
        sliding = 1;
        if (land) { perch = below; perched = 1; }
    }
    show();
}

static void tick(void) {
    if (menuOpen) return;
    if (hidden || (state != DRAG && state != FALL)) checkFullscreen();
    if (hidden) return;

    RECT wa = workArea();
    if (state == FALL) { fall(wa); return; }
    int beat = state != LASH && (!running() || anger % 3 == 0);           // kosu akici, bacaklar daha yavas
    if (beat) frame = (frame + 1) % 9240;   // 88'in ve yaygin kare sayilarinin kati
    if (state == DRAG) { show(); return; }

    int floor = (wa.bottom - H + pad) * FX;
    if (y >= floor) { y = floor; perched = 0; }
    else if (!perched || (beat && frame % (state == WALK ? 3 : state == WORK || running() || state == SCARED ? 4 : 1) == 0 && !supported())) {
        vx = vy = 0;
        enter(FALL);
        return;
    }

    if (state == WALK) {
        static const int STEP[3] = { FX / 2, FX, FX * 7 / 4 };
        x += dir * scale * (swimming() ? STEP[speed] * (frame % 8 < 4 ? 5 : 3) / 4 : STEP[speed]);
    }
    if (state == LASH) {                                   // pozu kirbacin savrulusu belirler
        if (!petWhip || whipPhase() > 2) { next(); return; }
        frame = whipPhase();
        ticksLeft = 2;
    }
    if (running()) {
        if (--anger <= 0) { enter(whipOut() && skin != TUX_SKIN ? SCARED : IDLE); return; }
        if (state == ANGRY && rnd(100) < 2) dir = -dir;
        if (!stay) x += dir * scale * 2 * FX;
        ticksLeft = 2;                                     // suresini anger belirler
    }
    if (state == FLEE && (x <= wa.left * FX || x >= (wa.right - W) * FX)) {   // koseye sikisti
        x = dir > 0 ? (wa.right - W) * FX : wa.left * FX;
        enter(SCARED);
        return;
    }
    if (state == WALK || state == ANGRY) {
        if (x <= wa.left * FX)         { x = wa.left * FX;         dir = 1; }
        if (x >= (wa.right - W) * FX)  { x = (wa.right - W) * FX;  dir = -1; }
    }
    if (state == IDLE || state == SCARED) look();
    if (state == WORK && tuxCommand) {
        if (frame == TUX_EXECUTE && tuxCommand == TUX_TYPING) {
            tuxCommand = TUX_DONE;
            whipAway();
        }
        if (ticksLeft == 1) {
            mood = ANGRY;
            anger = 90;
            enter(ANGRY);
            return;
        }
    }
    if (--ticksLeft <= 0) { next(); return; }
    show();
}

#include "ayarlar.h"

// ----------------------------------------------------------------- girdi

static void menu(void) {
    POINT p;
    GetCursorPos(&p);
    HMENU m = CreatePopupMenu();
    AppendMenu(m, 0, M_SETTINGS, L"Ayarlar...");
    AppendMenu(m, MF_SEPARATOR, 0, NULL);
    AppendMenu(m, hidden ? MF_GRAYED : 0, M_WHIP, whipOut() ? L"Kırbacı kaldır" : L"Kırbacı çıkar");
    AppendMenu(m, hidden ? MF_GRAYED : 0, M_GIVE, petWhip ? L"Kırbacı elinden al" : L"Kırbacı ona ver");
    AppendMenu(m, 0, M_SLEEP, state == SLEEP ? L"Uyandır" : L"Uyut");
    AppendMenu(m, 0, M_HIDE, userHidden ? L"Göster" : L"Gizle");
    AppendMenu(m, MF_SEPARATOR, 0, NULL);
    AppendMenu(m, 0, M_QUIT, L"Çıkış");
    SetMenuDefaultItem(m, M_SETTINGS, FALSE);

    menuOpen = 1;
    SetForegroundWindow(wnd);
    int c = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, p.x, p.y, 0, wnd, NULL);
    PostMessage(wnd, WM_NULL, 0, 0);
    menuOpen = 0;
    DestroyMenu(m);

    switch (c) {
    case M_SETTINGS: openSettings(); break;
    case M_WHIP:     if (whipOut()) whipAway(); else { whipTake(); scare(); } break;
    case M_GIVE:     if (petWhip) whipRob(); else { whipTake(); whipGive(); } break;
    case M_SLEEP:    enter(state == SLEEP ? IDLE : SLEEP); break;
    case M_HIDE:     userHidden = !userHidden; refreshHidden(); break;
    case M_QUIT:     DestroyWindow(wnd); break;
    }
}

static int clampv(int v) { int m = 40 * FX; return v > m ? m : v < -m ? -m : v; }

static void dragMove(void) {
    POINT p;
    GetCursorPos(&p);
    if (state != DRAG) {
        if (abs(p.x - pressPt.x) + abs(p.y - pressPt.y) < 5) return;
        enter(DRAG);
    }
    DWORD now = GetTickCount(), dt = now - lastMove;
    if (dt >= 10) {
        vx = clampv((p.x - lastPt.x) * 16 * FX / (int)dt);
        vy = clampv((p.y - lastPt.y) * 16 * FX / (int)dt);
        lastPt = p; lastMove = now;
    }
    x = (p.x - grab.x) * FX;
    y = (p.y - grab.y) * FX;
    show();
}

static void release(void) {
    if (!pressed) return;
    pressed = 0;
    ReleaseCapture();
    if (state != DRAG) { enter(HAPPY); return; }
    if (GetTickCount() - lastMove > 80) vx = vy = 0;   // birakmadan once durduysa firlatma
    enter(FALL);
    landOn = abs(vx) + abs(vy) > 3 * FX ? LAND_FLOOR : LAND_NEAR;
}

static LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    static UINT taskbarCreated;
    switch (msg) {
    case WM_CREATE:        taskbarCreated = RegisterWindowMessage(L"TaskbarCreated"); return 0;
    case WM_TIMER:         tick(); return 0;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_LBUTTONDOWN:
        GetCursorPos(&pressPt);
        lastPt = pressPt; lastMove = GetTickCount();
        grab.x = pressPt.x - x / FX; grab.y = pressPt.y - y / FX;
        vx = vy = 0; pressed = 1;
        SetCapture(h);
        return 0;
    case WM_MOUSEMOVE:      if (pressed) dragMove(); return 0;
    case WM_LBUTTONUP:
    case WM_CAPTURECHANGED: release(); return 0;
    case WM_RBUTTONUP:      if (!pressed) menu(); return 0;
    case WM_TRAY:
        if (LOWORD(lp) == NIN_SELECT || LOWORD(lp) == NIN_KEYSELECT) openSettings();
        else if (LOWORD(lp) == WM_CONTEXTMENU) menu();
        return 0;
    case WM_OPENSETTINGS:   openSettings(); return 0;
    case WM_DPICHANGED:     resize(); show(); return 0;
    case WM_DISPLAYCHANGE:  vx = vy = 0; if (!pressed) { enter(FALL); landOn = LAND_FLOOR; } return 0;
    case WM_DESTROY:        Shell_NotifyIcon(NIM_DELETE, &nid); PostQuitMessage(0); return 0;
    }
    if (msg == taskbarCreated && msg) tray(NIM_ADD);       // Explorer yeniden basladi
    return DefWindowProc(h, msg, wp, lp);
}

void start(void) {
    CreateMutex(NULL, FALSE, L"Local\\YampiriPet");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {          // zaten acik: ayarlari goster
        HWND other = FindWindow(L"YampiriPet", NULL);
        DWORD pid = 0;
        GetWindowThreadProcessId(other, &pid);
        AllowSetForegroundWindow(pid);
        if (other) PostMessage(other, WM_OPENSETTINGS, 0, 0);
        ExitProcess(0);
    }
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    LARGE_INTEGER q;
    QueryPerformanceCounter(&q);
    seed = q.LowPart | 1;
    loadSettings();

    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.hIcon = LoadIcon(wc.hInstance, MAKEINTRESOURCE(101));
    wc.hCursor = LoadCursor(NULL, IDC_HAND);
    wc.lpszClassName = L"YampiriPet";
    RegisterClass(&wc);
    wnd = CreateWindowEx(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                         wc.lpszClassName, L"Yampiri", WS_POPUP, 0, 0, 1, 1, NULL, NULL, wc.hInstance, NULL);
    if (!wnd) ExitProcess(1);

    memdc = CreateCompatibleDC(NULL);
    resize();
    RECT wa = workArea();
    x = (wa.left + rnd(wa.right - wa.left - W)) * FX;
    y = wa.top * FX;
    enter(FALL);
    landOn = LAND_FLOOR;
    ShowWindow(wnd, SW_SHOWNOACTIVATE);
    tray(NIM_ADD);

    MSG m;
    while (GetMessage(&m, NULL, 0, 0) > 0) {
        if (settingsWnd) {
            if (m.message == WM_KEYDOWN && m.wParam == VK_RETURN && IsChild(settingsWnd, m.hwnd)) {
                SendMessage(m.hwnd, BM_CLICK, 0, 0);
                continue;
            }
            if (IsDialogMessage(settingsWnd, &m)) continue;
        }
        DispatchMessage(&m);
    }
    ExitProcess(0);
}
