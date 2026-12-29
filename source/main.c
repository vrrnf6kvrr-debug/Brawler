// BRAWLER - GBA Kampfspiel. Grafiken liegen in art.h
#include <stdint.h>
#include "art.h"
typedef uint16_t u16; typedef uint32_t u32; typedef volatile uint16_t vu16; typedef volatile uint32_t vu32;
#ifdef HOST
extern uint8_t h_io[0x400], h_pal[0x400], h_vram[0x18000], h_oam[0x400];
#define IO h_io
#define PAL h_pal
#define VRAM h_vram
#define OAMM h_oam
#else
#define IO   ((uint8_t*)0x04000000)
#define PAL  ((uint8_t*)0x05000000)
#define VRAM ((uint8_t*)0x06000000)
#define OAMM ((uint8_t*)0x07000000)
#endif
#define REG(o) (*(vu16*)(IO+(o)))
enum { K_A=1,K_B=2,K_SEL=4,K_START=8,K_RIGHT=16,K_LEFT=32,K_UP=64,K_DOWN=128,K_R=256,K_L=512 };
#define FX(v) ((v)<<8)

// ---------- Kaempfer ----------
typedef struct { const char* name; int weight, run, jump, power, pspeed, ppose, shape; u16 pcol; } Fighter;
#define C(r,g,b) ((r)|((g)<<5)|((b)<<10))
static const Fighter F[NCHARS] = {
 //  Name    Gewicht Tempo Sprung Kraft% Schuss Pose Form Farbe
 {"DRAGO",   125, 330, 1100, 118, 700, 7, 0, C(31,14,2)},
 {"ZYRO",     80, 430, 1190,  92, 900, 9, 0, C(8,28,31)},
 {"KAI",     105, 380, 1130, 110, 800, 6, 1, C(31,27,8)},
 {"FENRIR",   92, 500, 1170,  98, 1000,6, 1, C(31,4,6)},
 {"VOLT",    110, 370, 1120, 100, 1150,6, 0, C(8,18,31)},
 {"MILO",     96, 420, 1160, 100, 900, 6, 1, C(24,28,31)},
};

// ---------- Angriffe ----------
typedef struct { int start, end, total, ox, oy, w, h, dmg, base, grow, dx, dy, pose; } Move;
enum { M_JAB, M_SIDE, M_UP, M_DOWN, M_NAIR, M_DAIR, M_UPB, M_SHOT, M_NONE };
static const Move MV[] = {
 // Start Ende Dauer  x    y   w   h  Schaden Basis Wachstum  Richtung(x,y)  Pose
 { 3, 7,16,  2,-28, 24,20,  4, 18, 50, 232,-108,  9},  // A
 {10,16,34,  4,-30, 30,24, 15, 36,100, 209,-147,  6},  // Seite+A
 { 6,13,28,-14,-54, 30,28, 11, 34, 98,  30,-254, 11},  // Oben+A
 { 5,10,24,-22,-12, 46,14,  9, 28, 75, 222,-128,  3},  // Unten+A
 { 4,18,26,-18,-34, 38,32, 10, 24, 90, 196,-165,  5},  // Luft A
 { 9,17,32,-12,-12, 26,24, 12, 24, 85,  40, 253,  7},  // Luft Unten+A (Spike)
 { 3,20,30,-14,-42, 30,42,  9, 45, 70,  90,-240, 11},  // Oben+B (Rettung)
 {12,13,32,   0,  0,  0, 0,  0,  0,  0,   0,   0,  6},  // B Schuss
};

typedef struct {
    int c, x, y, vx, vy, face, ground, jumps, move, mt, hitDone, stun, kmag, kdx, kdy, pct, stocks, score;
    int inv, shield, sh, dodge, roll, ledge, ledgeCd, upUsed, helpless, squat, dead, spawn, shotCd, grab, grabbed, lag, lastHit, cpu, anim, airdodged, fast;
    int shownFrame;
} Player;
typedef struct { int on, x, y, vx, t; } Shot;

static Player P[2]; static Shot S[2];
static int state, mode, level=1, cursor, sel[2]={0,1}, pick, timeLeft, sudden, hitstop, paused, winner, stateT;
static u32 rnd_s=12345;
static int rnd(int n){ rnd_s=rnd_s*1103515245u+12345u; return (int)((rnd_s>>16)%n); }
static int iabs(int v){ return v<0?-v:v; }
enum { ST_MENU, ST_SELECT, ST_FIGHT, ST_RESULT };

// ---------- Ton (Rauschkanal) ----------
static void sfx(int env,int freq){ REG(0x78)=env; REG(0x7C)=0x8000|freq; }

// ---------- Text auf BG0 ----------
static const char GL[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789%:-!<>.";
static const uint8_t FONT[][7]={
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},
{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
{24,25,2,4,8,19,3},{0,4,0,0,0,4,0},{0,0,0,31,0,0,0},{4,4,4,4,4,0,4},{2,4,8,16,8,4,2},{8,4,2,1,2,4,8},{0,0,0,0,0,0,4}};
#define NGL 43
#define TXTMAP ((vu16*)(VRAM+0xF000))
enum { WHITE=13, YELLOW=14, RED=15 };
static void makeFont(void){
    vu32* t=(vu32*)(VRAM+0xC000);
    for(int i=0;i<8;i++) t[i]=0;
    for(int g=0;g<NGL;g++){           // kleine Schrift: Kacheln 1..NGL
        for(int y=0;y<8;y++){ u32 v=0;
            for(int x=0;x<8;x++){
                int on = y<7 && x<5 && (FONT[g][y]>>(4-x))&1;
                int sh = y>0 && x>0 && x<6 && (FONT[g][y-1]>>(5-x))&1;
                v|=(u32)(on?1:sh?2:0)<<(4*x);
            }
            t[8*(1+g)+y]=v;
        }
    }
    for(int d=0;d<11;d++){            // grosse Ziffern + %
        int g=26+d;
        for(int q=0;q<4;q++) for(int y=0;y<8;y++){ u32 v=0;
            for(int x=0;x<8;x++){
                int px=x+(q&1)*8, py=y+(q>>1)*8, gx=px/2, gy=py/2;
                int on = gx<5 && gy<7 && (FONT[g][gy]>>(4-gx))&1;
                int sx=(px-1)/2, sy=(py-1)/2;
                int sh = px>0&&py>0&&sx<5&&sy<7&&(FONT[g][sy]>>(4-sx))&1;
                v|=(u32)(on?1:sh?2:0)<<(4*x);
            }
            t[8*(64+d*4+q)+y]=v;
        }
    }
}
static void cls(void){ for(int i=0;i<1024;i++) TXTMAP[i]=0; }
static void text(int tx,int ty,const char* s,int col){
    for(;*s;s++,tx++){ int tile=0; for(int i=0;i<NGL;i++) if(GL[i]==*s){tile=i+1;break;}
        if(tx>=0&&tx<30) TXTMAP[ty*32+tx]=tile|(col<<12); }
}
static void ctext(int ty,const char* s,int col){ int n=0; while(s[n])n++; text(15-n/2,ty,s,col); }
static void bigchar(int tx,int ty,int d,int col){
    for(int q=0;q<4;q++) TXTMAP[(ty+(q>>1))*32+tx+(q&1)]=(64+d*4+q)|(col<<12);
}

// ---------- Sprites ----------
typedef struct { u16 a0,a1,a2,pad; } Obj;
static Obj oam[128]; static int nobj;
static void obj(int x,int y,int size,int tile,int bank,int flip,int blend){
    int dim=8<<size;
    if(nobj>=128||x<=-dim||x>=240||y<=-dim||y>=160) return;
    oam[nobj].a0=(y&255)|(blend?0x400:0);
    oam[nobj].a1=(x&511)|(flip?0x1000:0)|(size<<14);
    oam[nobj].a2=tile|(bank<<12);
    nobj++;
}
static void flushOAM(void){
    for(int i=nobj;i<128;i++){ oam[i].a0=0x200; oam[i].a1=0; oam[i].a2=0; }
    vu16* d=(vu16*)OAMM; u16* s=(u16*)oam; for(int i=0;i<512;i++) d[i]=s[i];
    nobj=0;
}
static void loadFrame(int slot,int c,int pose){
    vu32* d=(vu32*)(VRAM+0x10000+slot*64*32);
    const unsigned int* s=&char_gfx[(c*NPOSES+pose)*512];
    for(int i=0;i<512;i++) d[i]=s[i];
}
static void loadPal(int bank,int c){ vu16* p=(vu16*)(PAL+0x200+bank*32); for(int i=0;i<16;i++) p[i]=char_pal[c*16+i]; }
static void shapeTile(int tile,int size,int shape){
    vu32* d=(vu32*)(VRAM+0x10000+tile*32); int tw=size/8;
    for(int ty=0;ty<tw;ty++) for(int tx=0;tx<tw;tx++) for(int y=0;y<8;y++){ u32 v=0;
        for(int x=0;x<8;x++){
            int px=(tx*8+x)*2-size+1, py=(ty*8+y)*2-size+1, r=px*px+py*py, R=size*size, col=0;
            if(shape==0){ if(r<R/4) col=1; else if(r<R*3/5) col=2; else if(r<R*9/10) col=3; }        // Kugel
            if(shape==1){ int qx=px+size*2/3; if(r<R && qx*qx+py*py>R) col=(r>R*2/3)?1:2; }         // Klinge
            if(shape==2){ if(r<R && r>R*3/4) col=2; else if(r<=R*3/4 && ((x+y)&1)) col=3; }         // Schild
            v|=(u32)col<<(4*x);
        }
        d[((ty*tw+tx)*8)+y]=v;
    }
}
static void shapePal(int bank,u16 c){
    vu16* p=(vu16*)(PAL+0x200+bank*32);
    int r=c&31,g=(c>>5)&31,b=c>>10;
    p[1]=C(31,31,31); p[2]=C((r+31)/2,(g+31)/2,(b+31)/2); p[3]=c;
}

// ---------- Kampf ----------
static void spawn(Player* p,int i){
    p->x=FX(i?150:90); p->y=FX(52); p->vx=p->vy=0; p->face=i?-1:1; p->ground=0; p->jumps=1; p->move=M_NONE; p->mt=0;
    p->stun=p->kmag=0; p->pct=sudden?300:0; p->inv=150; p->spawn=150; p->sh=100; p->shield=0; p->dodge=p->roll=0;
    p->ledge=0; p->helpless=0; p->upUsed=0; p->squat=0; p->dead=0; p->grab=p->grabbed=p->lag=0; p->lastHit=0; p->airdodged=0; p->fast=0;
}
static void startFight(void){
    for(int i=0;i<2;i++){ Player z={0}; P[i]=z; P[i].c=sel[i]; P[i].stocks=(sudden||mode==1)?1:3; P[i].cpu=i; P[i].shownFrame=-1; spawn(&P[i],i); S[i].on=0; loadPal(i,sel[i]); shapePal(8+i,F[sel[i]].pcol); shapeTile(128+i*4,16,F[sel[i]].shape); }
    shapeTile(136,32,2); shapeTile(152,8,0); shapeTile(153,8,0);
    shapePal(10,C(8,24,31)); shapePal(11,C(31,28,4));
    timeLeft=sudden?0:120*60; hitstop=0; paused=0; state=ST_FIGHT; stateT=0; cls();
}

static void launch(Player* v,Player* a,int dmg,int base,int grow,int dx,int dy){
    v->pct+=dmg; if(v->pct>999) v->pct=999;
    int t=v->pct*10+v->pct*dmg*5;
    int kb=((t*280/(F[v->c].weight+100))/100+18)*grow/100+base;
    v->kmag=kb*9; v->kdx=dx; v->kdy=dy; v->stun=kb*2/5+4; v->vx=v->vy=0;
    if(dy<0){ v->ground=0; v->y-=FX(1); } else if(v->ground){ v->kdy=-dy; v->ground=0; v->y-=FX(1); }
    v->move=M_NONE; v->shield=0; v->ledge=0; v->squat=0; v->spawn=0; v->helpless=0; v->upUsed=0; v->grab=v->grabbed=0; v->dodge=v->roll=0; v->fast=0; v->jumps=1;
    v->lastHit=1; (void)a;
    hitstop=dmg/3+2; sfx(dmg>9?0xF300:0xA100, dmg>9?0x63:0x42);
}
// Treffer mit Richtung 'dir'
static void hit(Player* v,Player* a,int dir,int dmg,int base,int grow,int dx,int dy){
    if(v->dead||v->inv>0) return;
    if(v->shield){ v->sh-=dmg*2; v->vx=dir*FX(2); v->lag=8; sfx(0x8100,0x21);
        if(v->sh<=0){ v->sh=40; v->shield=0; v->lag=150; sfx(0xF700,0x71); } return; }
    launch(v,a,dmg,base,grow,dx*dir,dy);
}

static void startMove(Player* p,int m){
    p->move=m; p->mt=0; p->hitDone=0; p->shield=0;
    if(m==M_UPB){ p->vy=-1500; p->vx=p->face*200; p->ground=0; p->upUsed=1; p->y-=FX(1); sfx(0x9200,0x34); }
    else if(p->ground) p->vx=0;
}

static void ko(Player* p,Player* o){
    p->dead=70; sfx(0xF700,0x55);
    if(mode==0||sudden) p->stocks--;
    else { p->score--; if(p->lastHit) o->score++; }
}

static void update(int i,int held,int down){
    Player *p=&P[i], *o=&P[i^1]; const Fighter* f=&F[p->c];
    p->anim++;
    if(p->dead){ if(--p->dead==0 && p->stocks>0) spawn(p,i); return; }
    if(p->inv) p->inv--;
    if(p->ledgeCd) p->ledgeCd--;
    if(p->shotCd) p->shotCd--;
    if(!p->shield && p->sh<100 && !(p->anim&3)) p->sh++;
    if(p->spawn){ p->spawn--; if(!(held&(K_LEFT|K_RIGHT|K_A|K_B|K_UP|K_DOWN)) && p->spawn) return; p->spawn=0; p->inv=60; }
    if(p->grabbed){ p->grabbed--; return; }
    int dir=(held&K_RIGHT)?1:(held&K_LEFT)?-1:0;

    if(p->grab){                                   // haelt den Gegner fest
        p->grab--;
        o->x=p->x+p->face*FX(16); o->y=p->y; o->grabbed=2;
        int t=0;
        if(down&K_UP) t=1; else if(down&K_DOWN) t=2; else if(down&(K_LEFT|K_RIGHT)) t=3; else if((down&K_A)||!p->grab) t=4;
        if(t){ int d=p->face; if(t==3) d=(down&K_RIGHT)?1:-1;
            p->grab=0; o->grabbed=0; o->inv=0;
            if(t==1) launch(o,p,8,60,70,0,-256);
            else if(t==2) launch(o,p,6,50,45,120*d,-226);
            else launch(o,p,9,55,65,d*222,-128);
            p->lag=16; }
        return;
    }
    if(p->ledge){                                  // haengt an der Kante
        p->ledge++;
        int in=p->face>0?K_RIGHT:K_LEFT;
        if(p->ledge>8 && (down&(K_UP|K_A|in))){ p->ledge=0; p->y=FX(PLAT_Y); p->x=FX(p->face>0?PLAT_L+10:PLAT_R-10); p->ground=1; p->inv=24; p->lag=10; }
        else if((p->ledge>8 && (down&K_DOWN)) || p->ledge>150){ p->ledge=0; p->ledgeCd=40; p->jumps=1; }
        return;
    }

    int busy=0;
    if(p->stun){ p->stun--; busy=1; if(p->ground) p->vx=p->vx*7/8; else p->vx+=dir*6; }
    else if(p->lag){ p->lag--; busy=1; p->vx=p->vx*7/8; }
    else if(p->dodge){ p->dodge--; busy=1; p->vx=p->vx*7/8; }
    else if(p->roll){ p->roll--; busy=1; p->vx=p->roll>4?p->face*-600:0; }
    else if(p->move!=M_NONE){
        const Move* m=&MV[p->move]; p->mt++; busy=1;
        if(p->move==M_SHOT && p->mt==m->start){ Shot* s=&S[i]; s->on=1; s->t=55; s->vx=p->face*f->pspeed; s->x=p->x+p->face*FX(12); s->y=p->y-FX(20); p->shotCd=50; sfx(0x7100,0x23); }
        if(p->move!=M_SHOT && !p->hitDone && p->mt>=m->start && p->mt<=m->end){
            int px=p->x>>8, py=p->y>>8;
            int hx=p->face>0?px+m->ox:px-m->ox-m->w, hy=py+m->oy;
            int ox=o->x>>8, oy=o->y>>8;
            if(!o->dead && !o->inv && hx<ox+8 && hx+m->w>ox-8 && hy<oy && hy+m->h>oy-30){
                int d=p->face; if(p->move==M_NAIR||p->move==M_DOWN||p->move==M_UPB) d=ox>=px?1:-1;
                hit(o,p,d,m->dmg*f->power/100,m->base,m->grow,m->dx,m->dy); p->hitDone=1;
            }
        }
        if(!p->ground) p->vx+=dir*(p->move==M_UPB?24:14); else p->vx=p->vx*3/4;
        if(p->mt>=m->total){ if(p->move==M_UPB && !p->ground) p->helpless=1; p->move=M_NONE; }
    }

    if(!busy && p->helpless){ p->vx+=dir*24; }
    else if(!busy && p->ground){
        p->shield=0;
        if(p->squat){                              // Absprung (kurz warten fuer Oben+A / Oben+B)
            p->squat--;
            if(down&K_A){ p->squat=0; startMove(p,M_UP); }
            else if(down&K_B){ p->squat=0; startMove(p,M_UPB); }
            else if(!p->squat){ p->vy=-f->jump; p->ground=0; p->y-=FX(1); p->vx=dir*f->run; }
        }
        else if(down&K_L || ((held&K_R)&&(down&K_A))){
            int dx=(o->x-p->x)>>8;
            if(!o->dead && !o->inv && o->ground && dx*p->face>-4 && iabs(dx)<26){ p->grab=40; o->move=M_NONE; o->shield=0; o->stun=0; o->kmag=0; o->vx=0; o->grabbed=2; p->vx=0; }
            else p->lag=18;
        }
        else if(held&K_R){
            p->vx=0; p->shield=1; if(!(p->anim&1)) p->sh--;
            if(p->sh<=0){ p->sh=40; p->shield=0; p->lag=150; }
            else if(down&(K_LEFT|K_RIGHT)){ p->shield=0; p->face=(down&K_RIGHT)?-1:1; p->roll=22; p->inv=16; }
            else if(down&K_DOWN){ p->shield=0; p->dodge=22; p->inv=16; }
        }
        else if(down&K_UP){ if(dir) p->face=dir; p->squat=4; p->vx=0; }
        else if(down&K_A){ if(dir){ p->face=dir; startMove(p,M_SIDE);} else startMove(p,(held&K_DOWN)?M_DOWN:M_JAB); }
        else if(down&K_B){ if(dir) p->face=dir; if(held&K_UP) startMove(p,M_UPB); else if(!p->shotCd&&!S[i].on) startMove(p,M_SHOT); }
        else if(held&K_DOWN){ p->vx=0; }
        else { if(dir){ p->face=dir; p->vx=dir*f->run; } else p->vx=0; }
    }
    else if(!busy){                                // in der Luft
        p->vx+=dir*36; if(p->vx>f->run) p->vx-=40; if(p->vx<-f->run) p->vx+=40; if(!dir) p->vx=p->vx*15/16;
        if(dir) p->face=dir;
        if(down&K_A) startMove(p,(held&K_DOWN)?M_DAIR:(held&K_UP)?M_UP:M_NAIR);
        else if(down&K_B){ if((held&K_UP) && !p->upUsed) startMove(p,M_UPB); else if(!(held&K_UP)&&!p->shotCd&&!S[i].on) startMove(p,M_SHOT); }
        else if((down&K_UP) && p->jumps){ p->jumps--; p->vy=-f->jump; p->fast=0; sfx(0x5100,0x14); }
        else if((down&K_R) && !p->airdodged){ p->airdodged=1; p->dodge=20; p->inv=18; p->vx=dir*FX(3); p->vy=(held&K_UP)?-FX(3):(held&K_DOWN)?FX(3):0; }
        else if((down&K_DOWN) && p->vy>-100) p->fast=1;
    }

    // Physik
    if(!p->ground){ p->vy+=56; int max=p->fast?1000:640; if(p->fast&&p->vy>0) p->vy=1000; if(p->vy>max) p->vy=max; }
    int kx=0,ky=0;
    if(p->kmag>0){ kx=(p->kdx*p->kmag)>>8; ky=(p->kdy*p->kmag)>>8; p->kmag-=31; if(p->stun && p->vy>0) p->vy=p->vy*7/8; }
    int oldy=p->y;
    p->x+=p->vx+kx; p->y+=p->vy+ky;
    int x=p->x>>8;
    if(p->ground){
        if(x<PLAT_L-2||x>PLAT_R+2){ p->ground=0; p->jumps=1; p->squat=0; p->shield=0; }
        else { p->y=FX(PLAT_Y); p->vy=0; }
    } else if(oldy<=FX(PLAT_Y) && p->y>=FX(PLAT_Y) && x>=PLAT_L-2 && x<=PLAT_R+2){
        p->y=FX(PLAT_Y); p->ground=1; p->vy=0; p->jumps=1; p->upUsed=0; p->helpless=0; p->airdodged=0; p->fast=0;
        if(p->move>=M_NAIR && p->move<=M_UPB){ p->move=M_NONE; p->lag=8; }
        if(p->stun>20 && p->kmag>FX(2)){ p->ground=0; p->vy=-FX(3); p->y-=FX(1); p->kmag/=2; }  // Abprallen
        else p->kmag=0;
    } else if(p->y>FX(PLAT_Y+3) && x>PLAT_L-6 && x<PLAT_R+6){         // Buehne ist von unten fest
        if(x<PLAT_L+14 && p->y<FX(PLAT_Y+50)) p->x=FX(PLAT_L-6);
        else if(x>PLAT_R-14 && p->y<FX(PLAT_Y+50)) p->x=FX(PLAT_R+6);
        else if(p->y<FX(PLAT_Y+58)){ p->y=FX(PLAT_Y+58); if(p->vy<0) p->vy=0; p->kdy=iabs(p->kdy); }
    }
    // Kante greifen
    if(!p->ground && !p->stun && !p->ledgeCd && p->vy>0 && p->y>FX(PLAT_Y+2) && p->y<FX(PLAT_Y+40) && !(held&K_DOWN)){
        x=p->x>>8; int side=0;
        if(x>PLAT_L-16 && x<PLAT_L) side=1; else if(x>PLAT_R && x<PLAT_R+16) side=-1;
        if(side && !(o->ledge && o->face==side)){ p->ledge=1; p->face=side; p->x=FX(side>0?PLAT_L-5:PLAT_R+5); p->y=FX(PLAT_Y+22);
            p->vx=p->vy=p->kmag=0; p->move=M_NONE; p->helpless=0; p->upUsed=0; p->airdodged=0; p->inv=30; }
    }
    x=p->x>>8; int y=p->y>>8;
    if(x<-34||x>274||y>204||(y<-30&&p->stun)||y<-70) ko(p,o);
}

static void updateShots(void){
    for(int i=0;i<2;i++){ Shot* s=&S[i]; if(!s->on) continue;
        s->x+=s->vx; if(--s->t<=0){ s->on=0; continue; }
        Player *v=&P[i^1]; int dx=(s->x-v->x)>>8, dy=(v->y-s->y)>>8;
        if(!v->dead && !v->inv && iabs(dx)<13 && dy>-6 && dy<34){
            hit(v,&P[i],s->vx>0?1:-1,7*F[P[i].c].power/100,24,55,232,-108); s->on=0; }
    }
}

// ---------- Computergegner ----------
static void cpu(int* held,int* down){
    Player *p=&P[1], *o=&P[0]; static int h=0, think=0, prevH=0;
    int x=p->x>>8, y=p->y>>8, dx=(o->x>>8)-x, dy=(o->y>>8)-y, d=0;
    int react=level==0?26:level==1?13:6;
    *held=0; *down=0;
    if(p->dead) return;
    if(p->spawn){ if(p->spawn<100) *held=K_LEFT; return; }
    if(p->ledge){ if(p->ledge>20+rnd(20)) *down=K_UP; return; }
    if(p->grab){ if(p->grab<30) *down=dx>0?K_RIGHT:K_LEFT; return; }
    if(!p->ground && (x<PLAT_L+2||x>PLAT_R-2)){       // zurueck zur Buehne
        *held=x<120?K_RIGHT:K_LEFT;
        if(p->vy>0 && y>PLAT_Y-8 && !p->stun){
            if(p->jumps) *down=K_UP;
            else if(!p->upUsed && y>PLAT_Y+6 && (level>0||rnd(8)==0)){ *held|=K_UP; *down=K_B; }
        }
        return;
    }
    if(--think<=0){
        think=react+rnd(react); h=0;
        int ad=iabs(dx);
        if(o->dead){ h=x<120?K_RIGHT:K_LEFT; if(iabs(x-120)<15) h=0; }
        else if(ad<30 && iabs(dy)<34){
            int r=rnd(100);
            h=dx>0?K_RIGHT:K_LEFT; if((dx>0)==(p->face>0)) h=0;
            if(level==0 && r<45){}
            else if(r<30) d=K_A;
            else if(r<50){ h=dx>0?K_RIGHT:K_LEFT; d=K_A; }
            else if(r<60){ h=K_DOWN; d=K_A; }
            else if(r<68) d=K_L;
            else if(r<80 && level>0) h=K_R;
            else if(dy<-16) d=K_UP;
            else d=K_A;
        } else {
            h=dx>0?K_RIGHT:K_LEFT;
            if(ad>70 && iabs(dy)<20 && rnd(100)<20+level*10) d=K_B;
            else if(dy<-26 && ad<60) d=K_UP;
        }
    }
    if(p->ground && ((x<PLAT_L+8&&(h&K_LEFT))||(x>PLAT_R-8&&(h&K_RIGHT)))) h&=~(K_LEFT|K_RIGHT);
    *held=h; *down=d|(h&~prevH&(K_A|K_B)); prevH=h;
}

// ---------- Zeichnen ----------
static int poseOf(Player* p){
    if(p->stun||p->grabbed) return 10;
    if(p->lag>60) return 3;
    if(p->ledge) return 4;
    if(p->roll) return 5;
    if(p->dodge||p->shield||p->grab) return 8;
    if(p->move==M_SHOT) return F[p->c].ppose;
    if(p->move!=M_NONE) return (p->mt<MV[p->move].start/2)?0:MV[p->move].pose;
    if(p->squat||p->lag) return 3;
    if(!p->ground) return 4;
    if(iabs(p->vx)>60) return ((p->anim/7)&1)?1:2;
    return 0;
}
static void drawFight(void){
    for(int i=0;i<2;i++){ Player* p=&P[i]; if(p->dead) continue;
        int f=p->c*NPOSES+poseOf(p); if(f!=p->shownFrame){ loadFrame(i,p->c,poseOf(p)); p->shownFrame=f; } }
    for(int i=0;i<2;i++){ Shot* s=&S[i]; if(s->on) obj((s->x>>8)-8,(s->y>>8)-8,1,128+i*4,8+i,s->vx<0,0); }
    for(int i=0;i<2;i++){ Player* p=&P[i]; if(p->dead) continue;
        int x=p->x>>8,y=p->y>>8;
        if(p->shield) obj(x-16,y-32,2,136,10,0,1);
        int blink=p->inv && (p->anim&4) && !p->roll;
        if(!blink) obj(x-32,y-60,3,i*64,i,p->face<0,0);
        if(p->spawn) for(int k=-2;k<2;k++) obj(x+k*8,y-1,0,152,11,0,0);
        // Markierung: ueber dem Spieler bzw. am Rand, wenn er draussen ist
        if(x<0||x>239||y<8||y>166){ int cx=x<8?8:x>232?232:x, cy=y<24?24:y>150?150:y-20;
            TXTMAP[(cy/8)*32+cx/8]=(i?1+2:1+15)|((i?RED:YELLOW)<<12); }
    }
}
static void number(int tx,int ty,int v,int col){
    int d[3],n=0; do{ d[n++]=v%10; v/=10; }while(v&&n<3);
    while(n){ bigchar(tx,ty,d[--n],col); tx+=2; }
    bigchar(tx,ty,10,col);
}
static void small(int tx,int ty,int v,int col){
    char b[5]; int k=0; if(v<0){ b[k++]='-'; v=-v; } if(v>9) b[k++]='0'+v/10%10; b[k++]='0'+v%10; b[k]=0; text(tx,ty,b,col);
}
static void hud(void){
    cls();
    for(int i=0;i<2;i++){ Player* p=&P[i]; int tx=i?20:2;
        int col=p->pct<50?WHITE:p->pct<100?YELLOW:RED;
        number(tx,17,p->pct,col);
        text(tx,15,F[p->c].name,i?RED:YELLOW);
        text(tx,16,i?"CPU":"P1",WHITE);
        if(mode==0||sudden){ for(int k=0;k<p->stocks;k++) text(tx+4+k,16,"!",YELLOW); }
        else { text(tx+4,16,"<>",WHITE); small(tx+6,16,p->score,p->score<0?RED:YELLOW); }
    }
    if(mode==1 && !sudden){ int s=(timeLeft+59)/60; char b[5]={'0'+s/60,':','0'+(s%60)/10,'0'+s%10,0}; ctext(0,b,s<=10?RED:WHITE); }
    if(sudden && stateT<120) ctext(5,"SUDDEN DEATH!",RED);
    else if(!sudden && stateT<60) ctext(5,"LOS!",YELLOW);
}

static const char* MODEN[2]={"3 LEBEN","2 MINUTEN"};
static const char* STUFEN[3]={"LEICHT","MITTEL","SCHWER"};
static void showMenu(void){
    cls(); REG(0x00)=0x1000|0x40|0x100;
    ctext(2,"B R A W L E R",YELLOW);
    text(4,7,cursor==0?">":" ",RED); text(6,7,"MODUS:",WHITE); text(13,7,MODEN[mode],YELLOW);
    text(4,9,cursor==1?">":" ",RED); text(6,9,"CPU:",WHITE); text(13,9,STUFEN[level],YELLOW);
    text(4,11,cursor==2?">":" ",RED); text(6,11,"KAMPF STARTEN",WHITE);
    ctext(16,"LINKS-RECHTS ZUM AENDERN",WHITE);
}
static void showSelect(void){
    cls(); REG(0x00)=0x1000|0x40|0x100;
    ctext(0,pick?"WAEHLE DEN GEGNER":"WAEHLE DEINEN KAEMPFER",YELLOW);
    for(int i=0;i<NCHARS;i++){ int tx=(i%3)*10+2, ty=9+(i/3)*9; text(tx,ty,F[i].name,sel[pick]==i?RED:WHITE);
        if(sel[pick]==i) text(tx-1,ty,">",RED); }
}
static void enterSelect(void){
    state=ST_SELECT; pick=0;
    for(int i=0;i<NCHARS;i++){ loadFrame(i,i,0); loadPal(i+2,i); }
    showSelect();
}

static void frame(int held,int down){
    stateT++;
    if(state==ST_MENU){
        if(down&K_UP){ cursor=(cursor+2)%3; showMenu(); }
        if(down&K_DOWN){ cursor=(cursor+1)%3; showMenu(); }
        if(down&(K_LEFT|K_RIGHT|K_A)){
            int s=(down&K_LEFT)?-1:1;
            if(cursor==0) mode^=1; else if(cursor==1) level=(level+s+3)%3;
            if(cursor<2) showMenu(); else if(down&K_A){ enterSelect(); return; }
        }
        if(down&K_START){ enterSelect(); return; }
    } else if(state==ST_SELECT){
        int s=sel[pick];
        if(down&K_LEFT) s=(s+5)%6; if(down&K_RIGHT) s=(s+1)%6; if(down&(K_UP|K_DOWN)) s=(s+3)%6;
        if(s!=sel[pick]){ sel[pick]=s; for(int i=0;i<NCHARS;i++) loadFrame(i,i,i==s?11:0); showSelect(); }
        if(down&K_B){ if(pick){ pick=0; showSelect(); } else { state=ST_MENU; showMenu(); return; } }
        if(down&(K_A|K_START)){
            if(!pick){ pick=1; sel[1]=rnd(6); for(int i=0;i<NCHARS;i++) loadFrame(i,i,i==sel[1]?11:0); showSelect(); }
            else { sudden=0; REG(0x00)=0x1000|0x40|0x100|0x200; startFight(); return; }
        }
        for(int i=0;i<NCHARS;i++) obj((i%3)*80+8,10+(i/3)*72,3,i*64,i+2,0,0);
    } else if(state==ST_FIGHT){
        if(down&K_START) paused^=1;
        if(paused){
            if(down&K_SEL){ state=ST_MENU; showMenu(); return; }
            ctext(8,"PAUSE",YELLOW); ctext(10,"SELECT: MENUE",WHITE);
            drawFight(); return;
        }
        if(hitstop) hitstop--;
        else {
            int ch,cd; cpu(&ch,&cd);
            update(0,held,down); update(1,ch,cd); updateShots();
            if(mode==1 && !sudden && timeLeft>0) timeLeft--;
        }
        hud(); drawFight();
        int end=0;
        if(mode==0||sudden){ for(int i=0;i<2;i++) if(P[i].stocks<=0){ winner=i^1; end=1; } }
        else if(timeLeft<=0){
            if(P[0].score==P[1].score){ sudden=1; startFight(); return; }
            winner=P[1].score>P[0].score; end=1;
        }
        if(end){
            state=ST_RESULT; stateT=0; cls(); nobj=0; REG(0x00)=0x1000|0x40|0x100|0x200;
            loadFrame(0,P[winner].c,11); loadPal(0,P[winner].c);
        }
    } else {
        obj(88,36,3,0,0,0,0);
        ctext(2,winner?"CPU GEWINNT!":"DU GEWINNST!",winner?RED:YELLOW);
        ctext(4,F[P[winner].c].name,WHITE);
        if(stateT>60){ ctext(16,"A DRUECKEN",WHITE); if(down&(K_A|K_START)){ state=ST_MENU; showMenu(); } }
    }
}

static void init(void){
    REG(0x00)=0x80;
    vu16* bp=(vu16*)PAL; for(int i=0;i<201;i++) bp[i]=stage_pal[i];
    bp[0]=C(2,2,7);
    static const u16 tc[3]={C(31,31,31),C(31,27,4),C(31,8,6)};
    for(int i=0;i<3;i++){ bp[(13+i)*16+1]=tc[i]; bp[(13+i)*16+2]=C(1,1,3); }
    vu32* d=(vu32*)VRAM; const u32* s=(const u32*)stage_tiles; for(int i=0;i<600*16;i++) d[i]=s[i];
    vu16* map=(vu16*)(VRAM+0xE800); for(int y=0;y<32;y++) for(int x=0;x<32;x++) map[y*32+x]=(x<30&&y<20)?y*30+x:0;
    makeFont();
    REG(0x08)=(3<<2)|(30<<8)|0;             // BG0 Text
    REG(0x0A)=0x80|(29<<8)|2;               // BG1 Buehne (256 Farben)
    REG(0x50)=0x2200; REG(0x52)=0x0A09;     // durchsichtiger Schild
    REG(0x84)=0x80; REG(0x80)=0x8877; REG(0x82)=2;
    state=ST_MENU; showMenu(); flushOAM();
}

#ifndef HOST
int main(void){
    init();
    int prev=0;
    while(1){
        while(REG(0x06)>=160); while(REG(0x06)<160);
        flushOAM();
        int held=~REG(0x130)&0x3FF, down=held&~prev; prev=held;
        rnd_s+=held;
        frame(held,down);
    }
}
#endif
