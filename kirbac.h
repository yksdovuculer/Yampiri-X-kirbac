// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 MacDuff55 (Kirbac, https://github.com/MacDuff55/kirbac)
// Copyright (C) 2026 Vanti-png (C uyarlamasi ve pete baglanmasi)
// Kirbac: halat fizigi, saklama algilama, cizim ve girdi. Rust'taki kayan
// noktali asli burada tamsayi. yampiri.c icinden dahil edilir.

#define WN     34            // halattaki parca sayisi
#define WQ     4096          // konumlar 1/4096 piksel
#define WONE   16384         // birim vektorun boyu
#define WHZ    180           // saniyedeki fizik adimi
#define WSTILL 279           // el bu kadar adim durunca halat donar
#define WARC   30496         // dinlenme egrisinin boyu, 1/100 piksel
#define WHIT_SPEED 450       // pete bu hizdan (piksel/sn) yavas degen parca vurmus sayilmaz

typedef struct { int x, y; } Vec;
typedef struct { HWND win; HDC dc; HBITMAP bmp, old; UINT32 *buf; int w, h, l, t, cw, ch; } Surf;

static const short REST[WN + 1][2] = {       // durus egrisi, 1/100 piksel
    {0,0}, {114,-888}, {-14,-1772}, {-451,-2547}, {-1166,-3079}, {-2031,-3297}, {-2915,-3186},
    {-3686,-2740}, {-4185,-2005}, {-4266,-1127}, {-4070,-252}, {-3821,610}, {-3545,1463},
    {-3251,2311}, {-2943,3153}, {-2622,3991}, {-2290,4824}, {-1947,5652}, {-1593,6477},
    {-1229,7297}, {-855,8112}, {-470,8922}, {-73,9726}, {337,10524}, {760,11314}, {1199,12097},
    {1655,12869}, {2130,13630}, {2629,14375}, {3156,15101}, {3718,15800}, {4325,16460},
    {4994,17056}, {5746,17542}, {6600,17800} };
static const int LENS[3] = { 72, 100, 129 };

static int  whipLen = 1, whipSound = 1;      // ini'de kayitli
static Surf rope, grip;                      // halat tiklamayi altina gecirir, sap gecirmez
static Vec  wp[WN + 1], wo[WN + 1], hand, hdir, handOff;
static int  wdpi = 96, spin, still, hitCool, whipDrag, whipFollow;
static UINT whipMs;
static RECT warea, target;                   // target: petin kutusu, WQ biriminde
static LONGLONG whipPrev, whipRem;

// Petin savurusu: once geriye kaldirir, sonra ucu hedefe ceker. Sureler fizik adimi.
#define L_BACK 44
#define L_HIT  110
#define L_END  170
static Vec aim, pullTo, lead;                // lead: petin elindeyken sapin bakacagi yon
static int swingT, landed, pull, spark;

static struct {
    Vec tip, rel, filt, heading;
    int cool, bend, peak, active, age, run, turn, fast, window, peakHand;
} snap;

static void whipped(int fromX);
static void scare(void);
static void enter(int s);
static void saveSettings(void);

static int whipOut(void) { return grip.win != NULL; }

// ---------------------------------------------------------------- fizik

static int U(int v) { return (int)((INT64)v * wdpi * WQ / 9600); }     // 1/100 piksel -> WQ, dpi'ye gore

static UINT32 root64(UINT64 n) {
    unsigned long b;
    if (!_BitScanReverse64(&b, n)) return 0;
    UINT64 r = 1ull << (b / 2 + 1);
    for (;;) {
        UINT64 q = (r + n / r) >> 1;
        if (q >= r) return (UINT32)r;
        r = q;
    }
}

static int vlen(Vec a) { return (int)root64((INT64)a.x * a.x + (INT64)a.y * a.y); }
static Vec sub(Vec a, Vec b) { Vec r = { a.x - b.x, a.y - b.y }; return r; }

static Vec withLen(Vec a, INT64 to) {
    int l = vlen(a);
    Vec r = { 0, 0 };
    if (l) { r.x = (int)(a.x * to / l); r.y = (int)(a.y * to / l); }
    return r;
}

static int wclamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static Vec inArea(Vec p, int m) {
    Vec r = { wclamp(p.x, warea.left * WQ + m, warea.right * WQ - m),
              wclamp(p.y, warea.top * WQ + m, warea.bottom * WQ - m) };
    return r;
}

static Vec whipRoot(void) {
    int r = U(1600);
    Vec v = { hand.x + (int)((INT64)hdir.x * r / WONE), hand.y + (int)((INT64)hdir.y * r / WONE) };
    return v;
}

static Vec rate(Vec d) {                     // bir adimdaki yol -> piksel/sn, dpi'den bagimsiz
    Vec r = { (int)((INT64)d.x * WHZ * 96 / (WQ * wdpi)), (int)((INT64)d.y * WHZ * 96 / (WQ * wdpi)) };
    return r;
}

static int bend(Vec a, Vec b) {              // iki yonun kosinusu, 4096 = ayni yon
    a = withLen(a, 4096); b = withLen(b, 4096);
    return (int)(((INT64)a.x * b.x + (INT64)a.y * b.y) / 4096);
}

static void whipFreeze(void) {
    memcpy(wo, wp, sizeof wo);
    memset(&snap, 0, sizeof snap);
    spin = 0;
}

static void whipHome(void) {
    POINT p;
    MONITORINFO mi = { sizeof mi };
    GetCursorPos(&p);
    GetMonitorInfo(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), &mi);
    warea = mi.rcWork;
    hand.x = (warea.left + warea.right) / 2 * WQ;
    hand.y = (warea.top + (warea.bottom - warea.top) * 2 / 5) * WQ;
    hdir.x = 7393; hdir.y = -14621;          // (0.45, -0.89) yonu
    Vec r = whipRoot();
    for (int j = 0; j <= WN; j++) {
        Vec q = { r.x + U(REST[j][0] * LENS[whipLen] / 100), r.y + U(REST[j][1] * LENS[whipLen] / 100) };
        wp[j] = inArea(q, U(400));
    }
    still = WSTILL;
    whipFreeze();
}

static void whipAdjust(int dpi, int len, RECT area, Vec to) {
    Vec before = whipRoot();
    int num = dpi * LENS[len], den = wdpi * LENS[whipLen];
    wdpi = dpi; whipLen = len; warea = area; hand = to;
    Vec r = whipRoot();
    for (int j = 0; j <= WN; j++) {
        Vec d = sub(wp[j], before), q = { r.x + (int)((INT64)d.x * num / den), r.y + (int)((INT64)d.y * num / den) };
        wp[j] = inArea(q, U(300));
    }
    still = WSTILL;
    whipFreeze();
}

// Elin savurusunu izler; sesin ne zaman cikacagina ucun hareketi karar verir.
static void swing(Vec d) {
    snap.window--; snap.turn--;
    if (snap.cool > 18) {
        snap.peakHand = snap.run = snap.fast = snap.turn = snap.filt.x = snap.filt.y = 0;
        return;
    }
    Vec v = rate(d);
    snap.filt.x += (v.x - snap.filt.x) * 62 / 256;
    snap.filt.y += (v.y - snap.filt.y) * 62 / 256;
    int s = vlen(snap.filt);
    if (s > 430) {
        if (bend(snap.heading, snap.filt) < 1065) {        // yon degisti
            if (snap.run > 38 * WHZ) snap.turn = 29;
            snap.run = 0;
            snap.heading = snap.filt;
        }
        snap.run += s;
        if (snap.run > 26 * WHZ && snap.turn > 0) { snap.window = 44; snap.turn = 0; }
        snap.peakHand = max(snap.peakHand, s);
        if (s > 1500) snap.fast++;
    }
    if (snap.peakHand > 1680 && s < snap.peakHand * 63 / 100 && snap.fast >= 4 && snap.run > 67 * WHZ) {
        snap.window = 40;
        snap.peakHand = snap.fast = 0;
    }
    if (s < 160) snap.peakHand = snap.fast = 0;
    if (s < 15) snap.run = snap.heading.x = snap.heading.y = 0;
}

static int cracked(void) {
    Vec tip = rate(sub(wp[WN], wo[WN])), rel = sub(tip, rate(sub(wp[WN - 7], wo[WN - 7])));
    int curve = bend(sub(wp[WN - 5], wp[WN - 11]), sub(wp[WN], wp[WN - 5]));
    snap.tip.x += (tip.x - snap.tip.x) * 145 / 256; snap.tip.y += (tip.y - snap.tip.y) * 145 / 256;
    snap.rel.x += (rel.x - snap.rel.x) * 145 / 256; snap.rel.y += (rel.y - snap.rel.y) * 145 / 256;
    snap.cool--; snap.age++; snap.bend--;
    if (curve < 3359) snap.bend = 14;
    int s = vlen(snap.tip), v = vlen(snap.rel);
    if (v < 505 || s < 450) snap.peak = snap.active = 0;
    else { snap.active++; snap.peak = max(snap.peak, v); }
    int unfold = snap.bend > 0 && curve > 3277 && s > 780 && snap.peak > 890;
    int taut = curve > 3604 && s > 1950 && snap.peak > 810;
    if (snap.window <= 0 || snap.cool > 0 || snap.age <= 13 || snap.active < 2 ||
        !(unfold || taut) || v >= snap.peak * 96 / 100) return 0;
    snap.peak = snap.active = snap.window = snap.bend = 0;
    snap.cool = 38;
    return 1;
}

// Halatin uc ucte ikisinden hizli bir parca petin ustunden gecti mi?
static int struck(void) {
    if (--hitCool > 0) return 0;
    INT64 least = U(WHIT_SPEED * 100 / WHZ);
    for (int j = WN / 3; j <= WN; j++) {
        if (wp[j].x < target.left || wp[j].x > target.right || wp[j].y < target.top || wp[j].y > target.bottom) continue;
        Vec d = sub(wp[j], wo[j]);
        if ((INT64)d.x * d.x + (INT64)d.y * d.y < least * least) continue;
        hitCool = WHZ * 2 / 5;
        snap.cool = 38;
        return 1;
    }
    return 0;
}

enum { W_CRACK = 1, W_HIT = 2 };

static int whipStep(Vec to) {
    Vec dx = sub(to, hand), zero = { 0, 0 };
    int s = vlen(rate(dx));
    hand = to;
    if (s > 3) still = 0; else still++;
    if (still >= WSTILL) { whipFreeze(); return 0; }

    // Sap, hareket yonune yayli bir gecikmeyle doner.
    int da = 0;
    if (s > 110 || petWhip) {
        Vec t = withLen(petWhip ? lead : dx, WONE);
        int cross = (int)(((INT64)hdir.x * t.y - (INT64)hdir.y * t.x) / WONE);
        da = cross;
        if ((INT64)hdir.x * t.x + (INT64)hdir.y * t.y < 0) da = (cross < 0 ? -2 : 2) * WONE - cross;
    }
    spin += (da * 545 - 35 * spin) / WHZ;
    Vec turned = { hdir.x - (int)((INT64)hdir.y * spin / (WHZ * WONE)),
                   hdir.y + (int)((INT64)hdir.x * spin / (WHZ * WONE)) };
    hdir = withLen(turned, WONE);

    int fade = wclamp((still * 10 - 396) * 4096 / 1710, 0, 4096), q = 4096 - fade;
    int slow = 11674 + (int)((INT64)13 * fade * fade / 4096) + min(still * 546, 14746);   // saniyede, 4096 = 1
    int keep = 65536 - slow * 16 / WHZ, unit = U(WARC * LENS[whipLen] / 100) / WN;
    int most = U(425000 / WHZ), g = (int)((INT64)wdpi * q * q >> 24);
    Vec r = whipRoot();
    wp[0] = r;
    for (int j = 1; j <= WN; j++) {
        Vec v = { (int)((INT64)(wp[j].x - wo[j].x) * keep / 65536), (int)((INT64)(wp[j].y - wo[j].y) * keep / 65536) };
        if (vlen(v) > most) v = withLen(v, most);
        wo[j] = wp[j];
        wp[j].x += v.x; wp[j].y += v.y + g;
        if (j <= 3) {                                      // sapa yakin parcalar sert
            int k = 9 * (4 - j);
            wp[j].x += (int)((r.x + (INT64)hdir.x * unit * j / WONE - wp[j].x) * k / 100);
            wp[j].y += (int)((r.y + (INT64)hdir.y * unit * j / WONE - wp[j].y) * k / 100);
        }
    }

    if (pull) for (int j = WN - 5; j <= WN; j++) {         // ucu hedefe ceker
        int k = pull * (j - WN + 6);
        wp[j].x += (int)((INT64)(pullTo.x - wp[j].x) * k / 600);
        wp[j].y += (int)((INT64)(pullTo.y - wp[j].y) * k / 600);
    }

    // Hareket sonerken keskin bukumleri komsu parcalara yayar.
    int relax = (int)((INT64)wclamp((still - 18) * 4096 / 45, 0, 4096) * q / 4096);
    if (relax) for (int j = 2; j < WN; j++) {
        Vec span = sub(wp[j + 1], wp[j - 1]);
        int gap = (int)((INT64)unit * 1975 / 1000) - vlen(span);
        if (gap <= 0) continue;
        span = withLen(span, (INT64)gap * 13 * relax / (1000 * 4096));
        wp[j - 1] = sub(wp[j - 1], span);
        wp[j + 1].x += span.x; wp[j + 1].y += span.y;
    }

    // Parca boyunu korur. Kok almadan: u/|d| yerine 2u2/(d2+u2), d u'ya yakinken ayni.
    INT64 u2 = (INT64)unit * unit;
    for (int it = 0; it < 14; it++) for (int a = 1; a <= WN; a++) {
        int j = it & 1 ? WN + 1 - a : a;
        Vec d = sub(wp[j], wp[j - 1]);
        INT64 d2 = (INT64)d.x * d.x + (INT64)d.y * d.y;
        int f = (int)((d2 - u2) * 16384 / (d2 + u2));
        Vec c = { (int)((INT64)d.x * f / 16384), (int)((INT64)d.y * f / 16384) };
        if (j > 1) {
            c.x /= 2; c.y /= 2;
            wp[j - 1].x += c.x; wp[j - 1].y += c.y;
        }
        wp[j] = sub(wp[j], c);
    }
    int longest = (int)((INT64)unit * 109 / 100), edge = U(300);
    for (int j = 1; j <= WN; j++) {
        Vec d = sub(wp[j], wp[j - 1]);
        if (vlen(d) > longest) {
            d = withLen(d, longest);
            wp[j] = sub(wp[j - 1], sub(zero, d));
        }
        wp[j] = inArea(wp[j], edge);
    }

    swing(dx);
    int ev = cracked() ? W_CRACK : 0;
    if (petWhip) {                                         // pette yalnizca hedefe degince saklar
        ev = 0;
        if (pull && swingT >= L_BACK && vlen(sub(wp[WN], aim)) < U(1600)) {
            landed = 1; pull = 0; spark = 32;
            ev = W_CRACK;
        }
    }
    else if (struck()) ev |= W_HIT;
    return ev;
}

static int whipMove(Vec to, int n) {         // n adimda oraya goturur
    Vec a = hand, b = inArea(to, U(2200));
    int ev = 0;
    for (int j = 1; j <= n; j++) {
        Vec p = { a.x + (int)((INT64)(b.x - a.x) * j / n), a.y + (int)((INT64)(b.y - a.y) * j / n) };
        ev |= whipStep(p);
    }
    return ev;
}

// ---------------------------------------------------------------- cizim

static int surfOpen(Surf *s, int l, int t, int r, int b) {   // WQ biriminde kapsanacak alan
    s->l = l >> 12; s->t = t >> 12;
    s->cw = (r >> 12) + 1 - s->l; s->ch = (b >> 12) + 1 - s->t;
    if (s->cw > s->w || s->ch > s->h) {
        BITMAPINFO bi = { 0 };
        int w = max(s->w, (s->cw + 31) & ~31), h = max(s->h, (s->ch + 31) & ~31);
        bi.bmiHeader.biSize = sizeof bi.bmiHeader;
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -h;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        UINT32 *p;
        HBITMAP n = CreateDIBSection(s->dc, &bi, DIB_RGB_COLORS, (void **)&p, NULL, 0);
        if (!n) return 0;
        HBITMAP prev = SelectObject(s->dc, n);
        if (s->bmp) DeleteObject(s->bmp); else s->old = prev;
        s->bmp = n; s->buf = p; s->w = w; s->h = h;
    }
    for (int j = 0; j < s->ch; j++) memset(s->buf + (SIZE_T)j * s->w, 0, (SIZE_T)s->cw * 4);
    return 1;
}

// Ici siyah, kenari beyaz, kenar yumusatmali kapsul. Burada birim 1/256 piksel.
static void capsule(Surf *s, Vec a, Vec b, int r, int line) {
    int ax = a.x / 16 - s->l * 256, ay = a.y / 16 - s->t * 256;
    int dx = b.x / 16 - s->l * 256 - ax, dy = b.y / 16 - s->t * 256 - ay;
    r /= 16; line /= 16;
    INT64 len2 = (INT64)dx * dx + (INT64)dy * dy;
    int len = (int)root64(len2), pad = r + 256;
    int x1 = max((ax + min(dx, 0) - pad) >> 8, 0), x2 = min(((ax + max(dx, 0) + pad) >> 8) + 1, s->cw);
    int y1 = max((ay + min(dy, 0) - pad) >> 8, 0), y2 = min(((ay + max(dy, 0) + pad) >> 8) + 1, s->ch);
    for (int j = y1; j < y2; j++) for (int i = x1; i < x2; i++) {
        INT64 px = i * 256 + 128 - ax, py = j * 256 + 128 - ay, dot = px * dx + py * dy;
        int d;
        if (len && dot > 0 && dot < len2) {
            INT64 c = px * dy - py * dx;
            if (c < 0) c = -c;
            if (c >= (INT64)(r + 128) * len) continue;     // disarida, bolmeye gerek yok
            d = (int)c / len;
        } else {
            if (dot > 0) { px -= dx; py -= dy; }
            px = px * px + py * py;
            if (px >= (INT64)(r + 128) * (r + 128)) continue;
            d = (int)root64(px);
        }
        int cover = r + 128 - d;                           // hep artida
        UINT32 alpha = min(cover, 256) * 255 / 256;
        UINT32 shade = (65536 - wclamp(cover - line, 0, 256) * 241) * alpha / 65536;
        UINT32 *dst = s->buf + (SIZE_T)j * s->w + i, was = *dst;
        if (was >> 24 < alpha || (alpha == 255 && was >> 24 == 255 && shade < (was & 255)))
            *dst = alpha << 24 | shade * 0x010101;
    }
}

static void surfShow(Surf *s) {
    POINT at = { s->l, s->t }, src = { 0, 0 };
    SIZE sz = { s->cw, s->ch };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    UpdateLayeredWindow(s->win, NULL, &at, &sz, s->dc, &src, 0, &bf, ULW_ALPHA);
}

static void whipDraw(void) {
    Vec a = wp[0], b = a, last = a;
    int pad = U(500), line = U(133);
    for (int j = 1; j <= WN; j++) {
        a.x = min(a.x, wp[j].x); a.y = min(a.y, wp[j].y);
        b.x = max(b.x, wp[j].x); b.y = max(b.y, wp[j].y);
    }
    if (spark > 0) {
        int m = U(1800);
        a.x = min(a.x, aim.x - m); a.y = min(a.y, aim.y - m);
        b.x = max(b.x, aim.x + m); b.y = max(b.y, aim.y + m);
    }
    if (surfOpen(&rope, a.x - pad, a.y - pad, b.x + pad, b.y + pad)) {
        for (int j = 1; j <= WN; j++) {
            Vec c = wp[j], end = c;
            if (j < WN) { end.x = c.x + (wp[j + 1].x - c.x) / 2; end.y = c.y + (wp[j + 1].y - c.y) / 2; }
            Vec mid = { c.x + (last.x - c.x) / 4 + (end.x - c.x) / 4, c.y + (last.y - c.y) / 4 + (end.y - c.y) / 4 };
            int r = U(315 - 44 * j / WN);
            capsule(&rope, last, mid, r, line);
            capsule(&rope, mid, end, r, line);
            last = end;
        }
        if (spark > 0) for (int i = 0; i < 8; i++) {       // carpma isareti
            static const signed char RAY[8][2] = { {10,0}, {7,7}, {0,10}, {-7,7}, {-10,0}, {-7,-7}, {0,-10}, {7,-7} };
            int in = U(70 + (32 - spark) * 2), out = U(i & 1 ? 130 : 175);
            Vec p = { aim.x + RAY[i][0] * in, aim.y + RAY[i][1] * in }, q = { aim.x + RAY[i][0] * out, aim.y + RAY[i][1] * out };
            capsule(&rope, p, q, U(190), U(90));
        }
        surfShow(&rope);
    }

    pad = U(2500);
    if (!surfOpen(&grip, hand.x - pad, hand.y - pad, hand.x + pad, hand.y + pad)) return;
    Vec top = whipRoot(), end = { 2 * hand.x - top.x, 2 * hand.y - top.y };
    capsule(&grip, end, top, U(515), U(150));
    INT64 reach = U(2200) / 16;
    for (int j = 0; j < grip.ch; j++) for (int i = 0; i < grip.cw; i++) {   // gorunmez tutma payi
        INT64 px = (grip.l + i) * 256 + 128 - hand.x / 16, py = (grip.t + j) * 256 + 128 - hand.y / 16;
        UINT32 *dst = grip.buf + (SIZE_T)j * grip.w + i;
        if (!*dst && px * px + py * py < reach * reach) *dst = 0x01000000;
    }
    surfShow(&grip);
}

// Ekran okunurken kirbacin kendi pikselleri yazi sanilmasin: yanindaki parlaklikla orter.
static void whipMask(BYTE *lum, int left, int top, int w, int h) {
    const Surf *all[2] = { &rope, &grip };
    for (int k = 0; k < 2; k++) {
        const Surf *s = all[k];
        if (!s->buf) continue;
        for (int j = max(top, s->t); j < min(top + h, s->t + s->ch); j++) {
            BYTE *row = lum + (SIZE_T)(j - top) * w;
            const UINT32 *over = s->buf + (SIZE_T)(j - s->t) * s->w;
            int fill = -1;
            for (int pass = 0; pass < 2; pass++) for (int n = 0; n < w; n++) {   // soldan saga, sonra bastakiler
                int i = pass ? w - 1 - n : n, c = left + i - s->l;
                if (c < 0 || c >= s->cw || over[c] >> 24 < 2) fill = row[i];
                else if (fill >= 0) row[i] = (BYTE)fill;
            }
        }
    }
}

// ---------------------------------------------------------------- pencere

// winmm ilk saklamada yuklenir. Ses kendi is parcaciginda caldigi icin geri birakilmaz.
static void whipCrack(void) {
    static BOOL (WINAPI *play)(LPCWSTR, HMODULE, DWORD);
    if (!whipSound) return;
    if (!play) {
        HMODULE m = LoadLibraryEx(L"winmm.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!m || !(*(FARPROC *)&play = GetProcAddress(m, "PlaySoundW"))) return;
    }
    play(MAKEINTRESOURCE(1), GetModuleHandle(NULL), 0x40004 | 1 | 2);   // RESOURCE, ASYNC, NODEFAULT
}

static void whipPace(UINT ms) {
    if (ms == whipMs) return;
    whipMs = ms;
    if (ms) SetTimer(grip.win, 1, ms, NULL); else KillTimer(grip.win, 1);
}

static void whipWake(void) {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    whipPrev = t.QuadPart; whipRem = 0;
    whipPace(10);
}

static void whipStop(void) {
    whipFollow = 0;
    if (whipDrag) { whipDrag = 0; ReleaseCapture(); }
    whipWake();
}

static Vec petHand(void) {
    Vec v = { (x / FX + clawX) * WQ, (y / FX + clawY) * WQ };
    return inArea(v, U(2200));
}

static void whipNudge(void) {                // pet kipirdadiysa duran halati uyandirir
    Vec v = petHand();
    if (!whipMs && !hidden && (v.x != hand.x || v.y != hand.y)) whipWake();
}

static int whipReach(void) { return U(WARC * LENS[whipLen] / 100) / WQ * 8 / 10; }
static int whipPhase(void) { return swingT < L_BACK ? 0 : swingT < L_HIT ? 1 : swingT < L_END ? 2 : 3; }

static void whipAim(POINT p) {
    Vec v = { p.x * WQ, p.y * WQ };
    aim = inArea(v, U(400));
    swingT = landed = 0;
    whipWake();
}

static void whipGive(void) {
    if (!whipOut()) return;
    whipStop();
    tuxCommand = TUX_NONE;
    petWhip = 1;
    lastKey = 0xFFFFFFFF;
    if (state != DRAG && state != FALL) enter(HAPPY);
}

static void whipRob(void) {                  // petin elinden alinir
    petWhip = pull = spark = 0;
    lastKey = 0xFFFFFFFF;
    whipWake();
    scare();
}

// Petin elindeyken bu karede elin gidecegi yer.
static Vec petSwing(int n) {
    Vec to = petHand(), d = sub(to, hand);
    pull = 0;
    lead.x = dir * 45; lead.y = -89;
    if (state == LASH) {
        int far_ = whipReach() * WQ;
        swingT += n;
        if (swingT < L_BACK) {
            pull = 5;
            pullTo.x = to.x - dir * (far_ * 6 / 10); pullTo.y = to.y - far_ * 7 / 10;
        } else if (!landed && swingT < L_HIT) { pull = 9; pullTo = aim; }
        if (pull) lead = sub(pullTo, hand);
    }
    if (abs(d.x) + abs(d.y) > 4 * WQ) { to.x = hand.x + d.x / 2; to.y = hand.y + d.y / 2; }   // kiskac ziplar, el suzulur
    return to;
}

static void whipTick(void) {
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t);
    QueryPerformanceFrequency(&f);
    LONGLONG due = (t.QuadPart - whipPrev) * WHZ + whipRem;
    int n = (int)min(due / f.QuadPart, 10);
    if (n < 1) return;
    whipPrev = t.QuadPart; whipRem = due % f.QuadPart;

    Vec to = hand;
    int active = whipDrag || whipFollow;
    if (spark > 0) spark -= n;
    if (active || petWhip) {
        POINT p = { x / FX + W / 2, y / FX + H / 2 };
        MONITORINFO mi = { sizeof mi };
        if (!petWhip) GetCursorPos(&p);
        GetMonitorInfo(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), &mi);
        int moved = !EqualRect(&mi.rcWork, &warea);
        warea = mi.rcWork;
        if (petWhip) to = petHand();
        else { to.x = p.x * WQ + handOff.x; to.y = p.y * WQ + handOff.y; }
        if (moved || (petWhip && vlen(sub(to, hand)) > 3 * W * WQ)) {
            whipAdjust(wdpi, whipLen, warea, inArea(to, U(2200)));
            whipDraw();
            return;
        }
        to = petWhip ? petSwing(n) : inArea(to, U(2200));
    }
    int busy = petWhip && state == LASH;
    if (to.x == hand.x && to.y == hand.y && still >= WSTILL && !busy) {
        whipPace(active ? 60 : 0);                         // duran halat islemci yemez
        return;
    }
    whipPace(petWhip && !busy ? 33 : 10);
    if (busy) still = 0;

    target.left = x / FX * WQ;    target.right = target.left + W * WQ;
    target.top = y / FX * WQ;     target.bottom = target.top + H * WQ;
    if (hidden || state == DRAG) SetRectEmpty(&target);
    int ev = whipMove(to, n);
    if (ev) whipCrack();
    whipDraw();
    if (ev & W_HIT) whipped(hand.x / WQ);
}

static void whipShow(int on) {               // pet gizlenince kirbac da gizlenir
    if (!whipOut()) return;
    whipStop();
    if (!on) whipPace(0);
    ShowWindow(rope.win, on ? SW_SHOWNOACTIVATE : SW_HIDE);
    ShowWindow(grip.win, on ? SW_SHOWNOACTIVATE : SW_HIDE);
}

static void surfFree(Surf *s) {
    HWND w = s->win;
    SelectObject(s->dc, s->old);
    DeleteObject(s->bmp);
    DeleteDC(s->dc);
    memset(s, 0, sizeof *s);
    DestroyWindow(w);
}

static void whipAway(void) {
    if (tuxCommand == TUX_TYPING) tuxCommand = TUX_NONE;
    if (!whipOut()) return;
    petWhip = pull = spark = 0;
    lastKey = 0xFFFFFFFF;
    whipStop();
    whipPace(0);
    surfFree(&rope);
    surfFree(&grip);
}

enum { K_FOLLOW = 1, K_SOUND, K_LEN, K_HOME = K_LEN + 3, K_GIVE, K_AWAY };

static void whipMenu(void) {
    static const WCHAR *const NAME[3] = { L"Çok kısa", L"Kısa", L"Orta" };
    int was = whipFollow;
    POINT p;
    whipStop();
    GetCursorPos(&p);
    HMENU m = CreatePopupMenu();
    AppendMenu(m, 0, K_GIVE, petWhip ? L"Elinden al" : L"Pete ver");
    AppendMenu(m, petWhip ? MF_GRAYED : was ? MF_CHECKED : 0, K_FOLLOW, L"İmleci takip et");
    AppendMenu(m, whipSound ? MF_CHECKED : 0, K_SOUND, L"Şaklama sesi");
    AppendMenu(m, MF_SEPARATOR, 0, NULL);
    for (int i = 0; i < 3; i++) AppendMenu(m, whipLen == i ? MF_CHECKED : 0, K_LEN + i, NAME[i]);
    AppendMenu(m, MF_SEPARATOR, 0, NULL);
    AppendMenu(m, petWhip ? MF_GRAYED : 0, K_HOME, L"Ortala");
    AppendMenu(m, 0, K_AWAY, L"Kırbacı kaldır");
    SetForegroundWindow(grip.win);
    int c = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, grip.win, NULL);
    DestroyMenu(m);
    if (!whipOut() || hidden) return;
    PostMessage(grip.win, WM_NULL, 0, 0);

    whipFollow = c == K_FOLLOW ? !was : was;
    if (c == K_FOLLOW) handOff.x = handOff.y = 0;
    else if (c == K_SOUND) { whipSound = !whipSound; saveSettings(); }
    else if (c >= K_LEN && c < K_LEN + 3) { whipAdjust(wdpi, c - K_LEN, warea, hand); whipDraw(); saveSettings(); }
    else if (c == K_HOME) { whipFollow = 0; whipHome(); whipDraw(); }
    else if (c == K_GIVE) { if (petWhip) whipRob(); else whipGive(); return; }
    else if (c == K_AWAY) { whipAway(); return; }
    whipWake();
}

static LRESULT CALLBACK whipProc(HWND h, UINT msg, WPARAM wp_, LPARAM lp) {
    if (h == grip.win) switch (msg) {
    case WM_TIMER: whipTick(); return 0;
    case WM_LBUTTONDOWN: {
        if (whipFollow) { whipStop(); return 0; }
        POINT p;
        GetCursorPos(&p);
        handOff.x = hand.x - p.x * WQ; handOff.y = hand.y - p.y * WQ;
        if (petWhip) whipRob();
        whipDrag = 1;
        SetCapture(h);
        whipWake();
        return 0;
    }
    case WM_MOUSEMOVE:      if (whipDrag || whipFollow) whipTick(); return 0;
    case WM_LBUTTONUP:
        if (whipDrag) {
            whipTick(); whipStop();
            POINT p = { hand.x / WQ, hand.y / WQ };
            RECT r = { x / FX, y / FX, x / FX + W, y / FX + H };
            if (still > WHZ / 8 && PtInRect(&r, p)) whipGive();   // petin ustunde durup birakildi
        }
        return 0;
    case WM_CAPTURECHANGED: if (whipDrag) { whipDrag = 0; whipWake(); } return 0;
    case WM_RBUTTONUP:      if (!whipDrag) whipMenu(); return 0;
    case WM_DISPLAYCHANGE:  whipStop(); whipHome(); whipDraw(); return 0;
    case WM_DPICHANGED:     whipAdjust(HIWORD(wp_), whipLen, warea, hand); whipDraw(); return 0;
    }
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_CLOSE) { whipAway(); return 0; }
    return DefWindowProc(h, msg, wp_, lp);
}

static HWND whipWindow(DWORD extra) {
    return CreateWindowEx(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | extra,
                          L"YampiriKirbac", L"Kırbaç", WS_POPUP, 0, 0, 1, 1, NULL, NULL, GetModuleHandle(NULL), NULL);
}

static void whipTake(void) {
    static ATOM cls;
    if (whipOut()) return;
    if (!cls) {
        WNDCLASS wc = { 0 };
        wc.lpfnWndProc = whipProc;
        wc.hInstance = GetModuleHandle(NULL);
        wc.hCursor = LoadCursor(NULL, IDC_HAND);
        wc.lpszClassName = L"YampiriKirbac";
        cls = RegisterClass(&wc);
    }
    rope.win = whipWindow(WS_EX_TRANSPARENT);
    grip.win = whipWindow(0);
    rope.dc = CreateCompatibleDC(NULL);
    grip.dc = CreateCompatibleDC(NULL);
    if (!rope.win || !grip.win) { surfFree(&rope); surfFree(&grip); return; }
    hitCool = 0;
    whipHome();
    whipDraw();
    ShowWindow(rope.win, SW_SHOWNOACTIVATE);
    ShowWindow(grip.win, SW_SHOWNOACTIVATE);
    wdpi = GetDpiForWindow(grip.win);                      // yerine konduktan sonra belli olur
    whipHome();
    whipDraw();
}
