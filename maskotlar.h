// SPDX-License-Identifier: GPL-3.0-or-later
// Diger topluluklarin maskotlari. Atiflar README'de; GPL yalnizca bu kodu kapsar.

// Yaricaplari dahil piksel elips.
static void oval(int cx, int cy, int a, int b, char c) {
    for (int j = -b; j <= b; j++)
        for (int i = -a; i <= a; i++)
            if (i*i*b*b + j*j*a*a <= a*a*b*b + a*b)
                px(cx+i, cy+j, c);
}

static void bead(int cx, int cy, int a, int b, char c) {
    oval(cx, cy, a, b, 'K');
    oval(cx, cy, a-1, b-1, c);
}

static void mascotEye(int cx, int cy, int big) {
    if (state == SLEEP || (state == IDLE && frame % 11 == 9)) {
        box(cx-2, cy, 5, 1, 'K');
        return;
    }
    bead(cx, cy, big ? 4 : 2, 3, 'w');
    int u = cx + (big && cx < 15 ? 1 : 0) + (big ? (flip ? -gazeX : gazeX) : 0);
    box(u-1, cy-1+gazeY, 2, 3, 'K');
    px(u, cy-1+gazeY, 'w');
}

static void duke(int t, int step) {
    for (int j = 0; j < 23; j++) {
        int a = j < 9 ? 1+j/2 : 5+(j-9)/4;
        int mid = 15+(j<8 ? (8-j)/3 : 0);
        for (int i = -a; i <= a; i++) {
            int d = i < 0 ? -i : i;
            int end = 18 + d*2/3 + (i<0 ? step : -step);
            if (j <= end)
                px(mid+i, t+j, d==a || j<=8-i/3 || j==end ? 'K' : i<2-a ? 'I' : 'w');
        }
    }
    bead(18, t+9, 4, 4, 'R');
    oval(19, t+8, 2, 2, 'r');
    box(19, t+7, 2, 1, 'w');
}

static void elephant(int t, int step, int lift) {
    int b = t+12;
    art(0,b-4,6,"KK...." "KAKKKK" ".KK..K");
    bead(13,b,10,7,'B');
    oval(13,b-2,8,4,'A');
    for (int i=0; i<2; i++) {
        int u=5+i*12, v=b+6+(i ? step : -step);
        box(u,b+3,6,v-b+2,'K');
        box(u+1,b+3,4,v-b+1,'B');
        box(u+2,v+2,3,2,'A');
        px(u+3,v+3,'B');
    }
    bead(22,b-3,6,6,'A');
    bead(18,b-4,3,5,'B');
    oval(19,b-5,2,3,'A');
    // PHP yazisi iki yone bakarken de okunsun.
    int mirror = flip;
    flip = 0;
    art(mirror ? 15 : 6,b-3,11,"ww..w.w.ww." "w.w.w.w.w.w" "ww..www.ww." "w...w.w.w.." "w...w.w.w..");
    flip = mirror;
    int tip = b+7-lift;
    box(24,b-2,5,tip-b+4,'K');
    box(25,b-3,3,tip-b+4,'A');
    bead(28,tip,3,2,'A');
    px(30,tip,'B');
    claw(30,tip);
    mascotEye(23,b-4,0);
    art(22,b,3,"www" ".ww" "..w");
}

static void newMascot(int t, int step, int lift);

static void mascot(void) {
    int beat = frame & 1, walk = state==WALK || state==FLEE || state==ANGRY;
    int air = state==DRAG || state==FALL;
    int step = walk ? (beat ? 1 : -1) : 0;
    int t = state==SLEEP ? 4-beat : state==HAPPY ? 4-3*beat :
            air ? 1+beat : walk ? 3 : 4-(frame%8<2);
    int lift = state==WAVE ? 6+beat*4 : state==LASH ? (frame ? 1 : 9) :
               state==FALL ? 10 : state==DRAG ? 5 : state==HAPPY ? 7 : step;
    if (state==WORK) {
        lift = 3 + frame%4;
        if (skin==PHP_SKIN) lift=10;
    }
    if (skin==TUX_SKIN && state==WORK && tuxCommand) {
        t = 3 + beat;
        lift = beat ? 1 : 7;
    }
    if (skin>=GIMP_SKIN) { newMascot(t,step,lift); return; }
    if (skin==PHP_SKIN) { elephant(t,step,lift); return; }

    int go = skin==GO_SKIN, tux = skin==TUX_SKIN;
    for (int s=-1; s<=1; s+=2) {
        int rise = s>0 ? lift : state==WAVE || state==LASH ? 0 : lift-2*step;
        int u=15+s*12, v=t+15-rise;
        for (int j=0; j<=6; j++)
            oval(15+s*(6+j), t+12+(3-rise)*j/6, tux ? 2 : 1, 2, 'K');
        bead(u,v,2,2, tux ? 'N' : 'w');
        if (s>0) claw(u,v);
    }
    if (skin==DUKE_SKIN) { duke(t,step); return; }
    if (go) {
        for (int s=-1;s<=1;s+=2) {
            bead(15+s*8,t+3,3,3,'w');
            oval(15+s*8,t+3,1,1,'K');
        }
        bead(15,t+11,10,11,'I');
        oval(16,t+10,8,9,'w');
        mascotEye(12,t+6,1);
        mascotEye(20,t+6,1);
        box(14,t+11,5,4,'K');
        box(15,t+11,1,3,'w'); box(17,t+11,1,3,'w');
        oval(16,t+10,2,1,'K');
    } else {
        oval(15,t+13,9,9,'K');
        oval(15,t+6,6,7,'K');
        oval(13,t+2,2,1,'N');
        oval(15,t+14,7,7,'I');
        oval(16,t+13,6,6,'w');
        mascotEye(13,t+5,0); mascotEye(18,t+5,0);
        bead(16,t+8,4,2,'O');
        box(14,t+7,5,1,'y');
    }
    for (int s=-1;s<=1;s+=2) {
        int u=15+s*(tux ? 7 : 6), v=t+20+s*step;
        bead(u,v,tux ? 5 : 3,2,tux ? 'O' : 'w');
        if (tux) box(u-3,v-1,6,1,'y');
    }
}

// Puffy hep yuzer; bir kulac sekiz kare.
static int swimming(void) { return skin == PUFF_SKIN; }

static void newMascot(int t, int step, int lift) {
    static const int wave[] = {0,1,2,3,3,2,1,0};
    int f = frame & 7, swim = swimming(), bob = wave[f];
    int red = skin == BSD_SKIN, dog = skin == GIMP_SKIN;
    int mad = state == ANGRY, fear = state == FLEE;
    if (swim) {
        t = 4-bob;
        for (int i=0;i<3;i++) {
            int u=2+i*3, v=22-((frame+4*i)%12);
            art(u-1,v,3,".z." "zwz" ".z.");
        }
    }
    if (skin == PUFF_SKIN) {
        int puff = mad || fear || (state==WORK && f<5);
        int a=9+puff*2, b=7+puff*3, v=t+11;
        for (int j=0;j<7;j++) box(1+j,v-4+j/2+bob-1,1,9-j,'M');
        for (int j=-1;j<=1;j+=2) {
            for (int i=-6;i<=6;i+=3)
                for(int k=0;k<3;k++) box(16+i-k+2,v+j*(b-i*i/16+k),3-k,1,'M');
        }
        bead(17,v,a,b,'M');
        oval(18,v-1,a-2,b-2,'Y');
        oval(19,v+3,5,2,'h');
        for(int i=0;i<4;i++) px(11+i*2,v-3+i%2,'M');
        bead(12,v+1+bob/2,3,2,'y');
        mascotEye(21,v-3,0);
        bead(17+a,v+1,2,2,'y');
        px(18+a,v+1,'K');
        claw(18+a,v+1);
        if(state==WAVE || state==LASH) oval(11,v+2-lift/2,2,2,'O');
        return;
    }
    char base=red?'R':dog?'U':'J';
    for(int s=-1;s<=1;s+=2) {
        int u=15+s*5,v=t+20+s*step;
        box(u-2,t+15,5,6,'K');
        bead(u,v,4,2,red?'G':base);
        if(red) box(u-3,v+1,7,1,'w');
    }
    if(red) {
        for(int i=0;i<11;i++) box(2+i,t+15+i/3,1,2,'R');
        art(0,t+11,5,"..R.." ".RRR." "RRRRR" "..R..");
    }
    bead(15,t+14,6,5,base);
    for(int s=-1;s<=1;s+=2) {
        int rise=s>0?lift:swim?bob:step;
        int v=t+16-rise;
        for(int j=0;j<9;j++) oval(19+(s<0?-8:0)+s*j,t+14+(2-rise)*j/8,1,1,base);
        bead(15+s*12,v,2,2,base);
        if(s>0) claw(27,v);
    }
    if(red || dog) {
        for(int s=-1;s<=1;s+=2)
            for(int j=0;j<7;j++) {
                int u=15+s*(10-j/3);
                box(u-j/2,t+j,1+j,1,red?'R':base);
            }
        bead(15,t+8,11,7,base);
        if(dog) {
            oval(23,t+11,6,3,'U');
            bead(28,t+9,3,3,'K'); px(29,t+8,'w');
        }
        mascotEye(dog?14:11,t+7,0); mascotEye(dog?20:19,t+7,0);
        art(14,t+11,5,"K...K" ".KKK.");
        if(dog && !petWhip) {
            for(int j=0;j<9;j++) box(19+j,t+12+j/2,2,2,'O');
            bead(28,t+17,2,2,'K'); px(29,t+18,'P');
        }
    } else {
        for(int i=0;i<4;i++) box(5+i*6,t+(i==0||i==3?2:0),4,6,'J');
        box(4,t+5,23,10,'K'); box(5,t+5,21,9,'J');
        oval(15,t+13,10,5,'J');
        mascotEye(10,t+8,0); mascotEye(20,t+8,0);
        box(15,t+8,1,3,'w');
        art(5,t+12,21,"wwww....wwwww....wwww" "...w....w...w....w..." "...wwwwww...wwwwww...");
    }
    if(mad) for(int i=0;i<4;i++) {
        px(9+i,t+4+i/2,'K'); px(21-i,t+4+i/2,'K');
    }
}

// Kirbac Tux'a degince terminal acar, komutu yazip kirbaci kaldirir.
// Komut, Tux sola baksa da ekranda soldan saga yazilir.
enum { TUX_EXECUTE = 16 };
static void tuxTerminal(void) {
    static const char glyphs[][16] = {
        "GG.G.GG..G..G..", "G.GGGGG.GG.GG.G", "...............",
        "G.GG.GG.GGGGG.G", "G..G..GGGG.GG.G", ".G....GG..G.GGG", "GG.G.GGG.G..G.."
    };
    int beat = frame & 1, mirror = flip;
    for (int i=0;i<5;i++) {
        box(9+i,5+beat+i/2,1,2,'R');
        box(21-i,5+beat+i/2,1,2,'R');
    }
    art(2,beat,5,VEIN);
    if (beat) art(23,7,5,"...ww" ".ww.." "w....");
    flip = 0;
    int top = frame < 3 ? 22-frame*4 : 14;
    box(0,top,32,27-top,'N');
    box(1,top+1,30,25-top,'K');
    if (frame >= 3) {
        int count = min(7, (frame-2)*2/3);
        art(1,17,2,"G..G.G.GG.");
        for(int i=0;i<count;i++) art(4+4*i,17,3,glyphs[i]);
        if (frame < TUX_EXECUTE) box(min(29,4+4*count),22,2,1,'w');
        else art(13,22,5,"....G" "...G." "G.G.." ".G...");
    }
    flip = mirror;
}

// WORK'teki ugras; baktigi yandaki GM payina tasar.
static void activity(void) {
    int f=frame%12, b=f<6?f:11-f;
    int u=34, v=16;
    if (skin == TUX_SKIN && tuxCommand) { tuxTerminal(); return; }
    if(frame<3 || ticksLeft<3) return;
    switch(skin) {
    case DUKE_SKIN: // tuten kahve
        bead(39,18,3,3,'w'); box(28,14,11,9,'K'); box(29,15,9,7,'w');
        box(29,15,9,2,'U'); box(26,23,15,1,'J');
        for(int i=0;i<8;i++) box(32+((i+f)/2%2),5+i,2,1,'z');
        break;
    case PHP_SKIN: // fiskiye
        for(int i=0;i<14;i++) box(27+i,7+(i-6)*(i-6)/5,2,2,(i+f)%3?'J':'z');
        oval(38,23,5,1,'z'); oval(40,17+f%5,1,1,'J'); break;
    case GO_SKIN: // topraktan havuc
        oval(34,24,8,2,'U');
        for(int i=0;i<9;i++) box(31+i/3,13+i-b,7-2*(i/3),1,'O');
        art(31,9-b,7,"G..G..G" ".G.G.G." "..GGG.." "...G...");
        break;
    case TUX_SKIN: // terminal
        box(25,7,18,15,'N'); box(26,8,16,12,'K');
        art(27,10,3,"G.." ".G." "..G" ".G." "G..");
        box(31,13,f%7,1,'G'); if(f<7) box(32+f,14,2,1,'w');
        box(32,22,4,2,'N'); box(28,24,12,1,'K'); break;
    case GIMP_SKIN: // tuval
        box(26,5,16,17,'U'); box(27,6,14,15,'w');
        for(int i=0;i<=f;i++) box(28+i,9+(i%5),2,5,i<4?'r':i<8?'y':'J');
        for(int i=0;i<8;i++) box(22+i+f,18-i,2,2,'O');
        break;
    case BSD_SKIN: // uc top
        for(int i=0;i<3;i++) {
            int h=(f+i*4)%12;
            bead(28+i*6,19-h*(11-h)/3,2,2,'O'); px(28+i*6,19-h*(11-h)/3,'y');
        }
        break;
    case GODOT_SKIN: // platformda seken top
        box(25,21,18,3,'N'); box(26,20,16,2,'G');
        bead(u,v-b*2,3,3,'r'); px(u+1,v-b*2-1,'w'); break;
    case PUFF_SKIN: // kabarciklar
        for(int i=0;i<3;i++) art(30+i*5,18-(f+i*4)%12,3,".z." "z.z" ".z.");
        break;
    }
}

static void reaction(void) {
    int f=frame%6;
    switch(skin) {
    case DUKE_SKIN:
        for(int i=0;i<3;i++) oval(6+i*9,6-(f+i*2)%5,1,1,'R');
        break;
    case PHP_SKIN:
        for(int i=0;i<4;i++) oval(28-i*2,12-(f+i)%6,1,1,'J');
        break;
    case GO_SKIN:
        box(9,7,6,2,'K'); box(17,7,6,2,'K');
        if(f<3) box(14,15,5,5,'w');
        break;
    case TUX_SKIN:
        for(int i=0;i<5;i++) {
            box(10+i,4+i/2,1,2,'R'); box(21-i,4+i/2,1,2,'R');
        }
        if(f<3) art(22,6,5,"..ww." ".ww.." "ww...");
        break;
    case GIMP_SKIN:
        for(int i=0;i<5;i++) oval(3+i*6,3+(f+i)%4,1,1,"JyGrO"[i]);
        break;
    case BSD_SKIN:
        for(int i=0;i<6;i++) box(8+i*3,3-(i+f)%3,2,4,'O');
        break;
    case GODOT_SKIN:
        for(int i=0;i<2;i++) art(8+i*10,9,5,"R...R" ".R.R." "..R.." ".R.R." "R...R");
        break;
    case PUFF_SKIN: // kizinca newMascot'ta sisiyor
        break;
    }
}
