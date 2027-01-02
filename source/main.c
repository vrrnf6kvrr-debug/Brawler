// BRAWLER - GBA Kampfspiel. Grafiken liegen in art.h
#include <stdint.h>
#include "art.h"
#define SAMPLE_RATE 13379
#ifdef HOST
static const signed char music_data[16];
#else
extern const signed char music_data[];
__asm__(".section .rodata\n.balign 4\n.global music_data\nmusic_data:\n.incbin \"../source/music.bin\"\n.previous\n");
#endif
static int stg;
#define NFRAMES (NCHARS*12+12)
#define CHAR_BYTES (NCHARS*640+2*NFRAMES*4096+NCHARS*2*(640+16384))
#define UI_BYTES 358016
static const int SND_OFF[8]={0,1338752,2677504,4016256,5355008,6693760,8032512,9371264};
static const int SND_LEN[8]={1337728,1337728,1337728,1337728,1337728,1337728,1337728,1337728};
static int snd; static uint8_t troph[6]; static int newTroph;
static int col[2];
#ifdef HOST
static uint8_t char_data[CHAR_BYTES+UI_BYTES];
#else
extern const uint8_t char_data[];
__asm__(".section .rodata\n.balign 4\n.global char_data\nchar_data:\n.incbin \"../source/chars.bin\"\n.previous\n");
#endif
static int bigger=1;                       // FIGUREN: GROSS
#define SZ(v) (bigger?(v)*13/10:(v))
#define MFULL 200
#ifdef HOST
static uint8_t boss_data[288+108*8192];
#else
extern const uint8_t boss_data[];
__asm__(".section .rodata\n.balign 4\n.global boss_data\nboss_data:\n.incbin \"../source/boss.bin\"\n.previous\n");
#endif
#define PLAT_Y (STAGE[stg].p[0].y)
#define PLAT_L (STAGE[stg].p[0].l)
#define PLAT_R (STAGE[stg].p[0].r)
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
typedef struct { const char* name; int weight, run, jump, power, pspeed, ppose, shape; u16 pcol;
    int range, airj, dash, cool, hh; const char *plus, *minus; int st[4]; } Fighter;
#define C(r,g,b) ((r)|((g)<<5)|((b)<<10))
#ifdef HOST
#define BAL
#else
#define BAL const
#endif
static BAL Fighter F[NCHARS] = {
 // Name  Gewicht Tempo Sprung Kraft Schuss Pose Form Farbe  Reichw Luftspr Sprint Pause Groesse  Staerke / Schwaeche
 {"DRAGO",84,375,1118,103,700,7,0,C(31,14,2),113,1,170,55,34,"LANGE REICHWEITE","LANGSAM",{27,29,20,24}},
 {"ZYRO",103,415,1153,104,950,9,0,C(8,28,31),97,2,200,32,31,"HOHE SPR]NGE","KURZE REICHWEITE",{28,18,25,29}},
 {"KAI",145,391,1125,89,800,6,1,C(31,27,8),122,1,190,50,32,"LANGE REICHWEITE","SCHWACHE SCHL[GE",{17,36,22,25}},
 {"FENRIR",79,463,1139,106,1000,6,1,C(31,4,6),90,1,220,50,32,"SEHR SCHNELL","KURZE REICHWEITE",{29,13,31,27}},
 {"VOLT",104,407,1132,103,1150,6,0,C(8,18,31),104,1,180,30,32,"STARKER ANGRIFF","KURZE REICHWEITE",{27,23,24,26}},
 {"MILO",112,415,1146,97,900,6,1,C(24,28,31),106,1,200,45,30,"HOHE SPR]NGE","SCHWACHE SCHL[GE",{23,24,25,28}},
 {"KORU",88,383,1111,101,650,6,0,C(31,10,6),114,1,170,65,36,"LANGE REICHWEITE","LANGSAM",{26,30,21,23}},
 {"VYRA",110,399,1090,101,850,7,0,C(26,6,28),115,3,180,50,36,"LANGE REICHWEITE","SCHWACHE SPR]NGE",{26,31,23,20}},
 {"ERPEL",74,415,1139,103,1100,6,1,C(14,24,8),101,2,190,36,30,"STARKER ANGRIFF","KURZE REICHWEITE",{27,21,25,27}},
 {"STELLA",112,391,1139,96,950,6,0,C(31,20,26),113,2,180,34,31,"LANGE REICHWEITE","SCHWACHE SCHL[GE",{22,29,22,27}},
 {"KIKO",94,423,1153,108,850,7,0,C(31,28,8),92,1,210,46,31,"STARKER ANGRIFF","KURZE REICHWEITE",{31,14,26,29}},
 {"TAKO",141,399,1118,87,900,6,0,C(8,28,26),124,1,190,55,31,"LANGE REICHWEITE","SCHWACHE SCHL[GE",{16,37,23,24}},
 {"ARLEQ",112,407,1153,93,1200,6,1,C(20,28,31),110,2,200,30,33,"HOHE SPR]NGE","SCHWACHE SCHL[GE",{20,27,24,29}},
 {"MAGMOR",120,375,1083,104,600,7,0,C(31,14,0),118,1,160,75,36,"LANGE REICHWEITE","SCHWACHE SPR]NGE",{28,33,20,19}},
 {"VIPER",104,447,1167,99,1050,6,0,C(6,31,20),94,2,210,40,31,"HOHE SPR]NGE","KURZE REICHWEITE",{24,16,29,31}},
 {"HORNIX",76,431,1132,103,950,7,0,C(6,26,31),100,3,210,44,32,"STARKER ANGRIFF","KURZE REICHWEITE",{27,20,27,26}},
 {"TOKO",169,375,1097,94,750,7,1,C(14,28,10),125,1,170,55,32,"LANGE REICHWEITE","LANGSAM",{21,38,20,21}},
 {"SIMA",78,447,1160,106,800,6,1,C(24,30,31),89,2,220,50,29,"HOHE SPR]NGE","KURZE REICHWEITE",{29,12,29,30}},
 {"BRUNO",80,423,1132,107,850,6,0,C(31,26,8),97,1,190,60,30,"STARKER ANGRIFF","KURZE REICHWEITE",{30,18,26,26}},
 {"LUNA",137,407,1153,97,900,7,0,C(12,31,12),106,2,190,28,28,"HOHE SPR]NGE","SCHWACHE SCHL[GE",{23,24,24,29}},
 {"NOCTUA",76,423,1132,101,1100,6,1,C(31,24,4),103,2,200,42,32,"STARKER ANGRIFF","KURZE REICHWEITE",{26,22,26,26}},
 {"RUNAR",80,391,1111,100,800,6,1,C(16,30,31),114,1,180,55,30,"LANGE REICHWEITE","LANGSAM",{25,30,22,23}},
 {"FINN",140,399,1132,94,900,7,0,C(31,24,6),114,1,200,44,32,"LANGE REICHWEITE","SCHWACHE SCHL[GE",{21,30,23,26}},
 {"BLITZ",67,455,1153,103,1100,7,0,C(10,26,31),92,2,220,34,29,"SEHR SCHNELL","KURZE REICHWEITE",{27,14,30,29}},
 {"BLUBB",71,391,1111,118,750,6,0,C(8,31,26),96,3,180,50,26,"STARKER ANGRIFF","KURZE REICHWEITE",{38,17,22,23}},
 {"PIXO",106,399,1125,101,1250,6,0,C(8,30,31),108,2,180,32,32,"STARKER ANGRIFF","LANGSAM",{26,26,23,25}},
 {"TURBO",77,471,1104,103,650,6,0,C(31,16,0),99,1,210,70,33,"SEHR SCHNELL","KURZE REICHWEITE",{27,19,32,22}},
 {"KAGE",109,455,1160,99,1150,6,1,C(31,6,8),94,2,220,32,32,"SEHR SCHNELL","KURZE REICHWEITE",{24,16,30,30}},
 {"BRUMM",114,399,1111,100,800,6,0,C(8,16,31),113,2,180,50,35,"LANGE REICHWEITE","LANGSAM",{25,29,23,23}},
 {"CELIA",112,391,1125,96,1000,6,0,C(31,28,10),115,2,190,36,32,"LANGE REICHWEITE","SCHWACHE SCHL[GE",{22,31,22,25}},
 {"SAPHIR",92,375,1090,103,650,6,0,C(6,22,31),118,1,170,70,36,"LANGE REICHWEITE","LANGSAM",{27,33,20,20}},
 {"ULFRIK",156,447,1132,94,700,7,1,C(24,24,26),106,1,210,55,35,"SEHR SCHNELL","SCHWACHE SCHL[GE",{21,24,29,26}},
 {"ANUBIS",104,415,1132,103,900,7,1,C(31,24,6),118,1,195,40,33,"LANGE REICHWEITE","LANGSAM",{24,33,21,22}},
 {"RONIN",98,439,1125,107,950,7,1,C(8,28,28),112,1,200,44,33,"STARKER ANGRIFF","SCHWACHE SPR]NGE",{30,29,24,17}},
 {"HOPPER",100,431,1167,104,800,7,0,C(31,8,6),100,2,200,50,32,"HOHE SPR]NGE","KURZE REICHWEITE",{23,18,27,32}},
};
#define NBASE 6
static int airJumps(int c){ return F[c].airj; }

// ---------- Angriffe ----------
typedef struct { int start, end, total, ox, oy, w, h, dmg, base, grow, dx, dy, pose; } Move;
enum { M_JAB, M_SIDE, M_UP, M_DOWN, M_NAIR, M_DAIR, M_UPB, M_SHOT, M_DASH, M_BURST, M_NONE };
static const Move MV[] = {
 // Start Ende Dauer  x    y   w   h  Schaden Basis Wachstum  Richtung(x,y)  Pose
 { 3, 7,16,  2,-28, 24,20,  4, 18, 50, 232,-108,  9},  // A
 {10,16,34,  4,-30, 30,24, 14, 36,100, 209,-147,  6},  // Seite+A (aufladbar)
 { 6,13,28,-14,-54, 30,28, 12, 34, 98,  30,-254, 11},  // Oben+A  (aufladbar)
 { 5,10,26,-22,-13, 46,14, 11, 30, 85, 222,-128,  3},  // Unten+A (aufladbar)
 { 4,18,26,-18,-35, 38,32, 10, 24, 90, 196,-165,  5},  // Luft A
 { 9,17,32,-12,-13, 26,24, 12, 24, 85,  40, 253,  7},  // Luft Unten+A
 { 3,20,30,-14,-42, 30,42,  9, 45, 70,  90,-240, 11},  // Oben+B
 {12,13,32,   0,  0,  0, 0,  0,  0,  0,   0,   0,  6},  // B (aufladbar)
 { 9,22,34, -5,-29, 28,26, 10, 34, 78, 222,-128,  2},  // Seite+B (aufladbar)
 {10,16,36,-26,-42, 52,46, 11, 32, 82, 160,-200,  7},  // Unten+B (aufladbar)
};
#define MAX_CHARGE 60

typedef struct {
    int c, x, y, vx, vy, face, ground, jumps, move, mt, hitDone, stun, kmag, kdx, kdy, pct, stocks, score;
    int inv, shield, sh, dodge, roll, ledge, ledgeCd, upUsed, helpless, squat, dead, spawn, shotCd, grab, grabbed, lag, lastHit, cpu, anim, airdodged, fast;
    int meter, flash, duck, landT, tapDir, tapT, dash, shownFrame, plat, dropT, downT, chg, charge, stored, btn, hold, airSide, palState;
} Player;
typedef struct { int on, x, y, vx, t, power; } Shot;

#define NBOSS 9
static const char* BNAME[NBOSS]={"GOLDKOENIG","AMETHOR","GRAUFAUST","PILZBART","GRIMBOR","WAMPUS","GLUTRAX","MORTIS","TAURON"};
static Player P[2]; static Shot S[2];
typedef struct { int x,y,vx,vy,life,bank; } Part;
static Part pt[20]; static int ptn;
typedef struct { int type,t,x,y,vx,hit,who; } Fin;
static Fin fin[2];
typedef struct { int x,y,on; } Met;
static Met met[2][6]; static int banner, bannerC;
typedef struct { int on,id,x,y,hp,max,face,state,t,atk,flash,rage,hurt,frame,dead; int wx[2],won[2]; } Boss;
static Boss B; enum { BS_WALK, BS_TELL, BS_ACT, BS_REST };
static int camx, camy, shake, sparkX, sparkY, sparkT;
static int state, mode, level=1, cursor, sel[2]={0,1}, pick, timeLeft, sudden, hitstop, paused, winner, stateT;
static u32 rnd_s=12345;
static int rnd(int n){ rnd_s=rnd_s*1103515245u+12345u; return (int)((rnd_s>>16)%n); }
static int iabs(int v){ return v<0?-v:v; }
enum { ST_MENU, ST_SELECT, ST_FIGHT, ST_RESULT, ST_STAGE, ST_CHALLENGER, ST_UNLOCK, ST_VS, ST_ADVEND, ST_GALLERY };
static int trainFin=1, gameMode, adv, advStep, bossId, nextStg, fightMode, dummy;
static int unlocked, wins, challenge, challenger, stagePick, keepLevel, keepSel;
#ifdef HOST
static uint8_t h_sram[32];
#define SRAM h_sram
#else
#define SRAM ((volatile uint8_t*)0x0E000000)
__attribute__((used,aligned(4))) static const char saveTag[]="SRAM_V113";   // damit Emulatoren speichern
#endif
static void save(void){ SRAM[0]='B'; SRAM[1]='2'; SRAM[2]=unlocked; SRAM[3]=wins; SRAM[4]=unlocked^wins^0x5A; }
static void saveTroph(void){ uint8_t c=0xA5; for(int i=0;i<6;i++){ SRAM[8+i]=troph[i]; c^=troph[i]; } SRAM[14]=c; }
static void loadTroph(void){ uint8_t c=0xA5; for(int i=0;i<6;i++){ troph[i]=SRAM[8+i]; c^=troph[i]; } if(c!=SRAM[14]) for(int i=0;i<6;i++) troph[i]=0; }
static void giveTrophy(int i){ if(!((troph[i>>3]>>(i&7))&1)){ troph[i>>3]|=1<<(i&7); newTroph++; } }
static void loadSave(void){ loadTroph(); unlocked=wins=0; if(SRAM[0]=='B' && (SRAM[1]=='2'||SRAM[1]=='R') && (SRAM[2]^SRAM[3]^0x5A)==SRAM[4]){
    unlocked=SRAM[2]; wins=SRAM[3]; if(SRAM[1]=='R') unlocked=(unlocked&1)+((unlocked>>1)&1); } }    // alter Spielstand
static int cheat, selPresses;
static int isOpen(int c){ return c<NCHARS && (cheat || c<NBASE+unlocked); }
static int nextLocked(void){ return NBASE+unlocked<NCHARS?NBASE+unlocked:-1; }
static int randomOpen(void){ int c; do c=rnd(NCHARS); while(!isOpen(c)); return c; }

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
    for(int d=0;d<12;d++){            // grosse Ziffern, % und ?
        int g=d<11?26+d:-1;
        static const uint8_t Q[7]={14,17,1,2,4,0,4}; const uint8_t* G=g<0?Q:FONT[g];
        for(int q=0;q<4;q++) for(int y=0;y<8;y++){ u32 v=0;
            for(int x=0;x<8;x++){
                int px=x+(q&1)*8, py=y+(q>>1)*8, gx=px/2, gy=py/2;
                int on = gx<5 && gy<7 && (G[gy]>>(4-gx))&1;
                int sx=(px-1)/2, sy=(py-1)/2;
                int sh = px>0&&py>0&&sx<5&&sy<7&&(G[sy]>>(4-sx))&1;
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
static void wideObj(int x,int y,int tile,int bank){    // 64x32
    if(nobj>=128) return;
    oam[nobj].a0=(y&255)|0x4000; oam[nobj].a1=(x&511)|(3<<14); oam[nobj].a2=tile|(bank<<12); nobj++;
}
static void flushOAM(void){
    for(int i=nobj;i<128;i++){ oam[i].a0=0x200; oam[i].a1=0; oam[i].a2=0; }
    vu16* d=(vu16*)OAMM; u16* s=(u16*)oam; for(int i=0;i<512;i++) d[i]=s[i];
    nobj=0;
}
// 256-Farben-Figuren: Platz 0 = Kacheln 0.., Farben 128..191; Platz 1 = Kacheln 896.., Farben 192..255
static void copyOffset(vu32* d,const u32* s,int words,u32 off){
    for(int i=0;i<words;i++){ u32 w=s[i]; d[i]=w+(((w+0x3F3F3F3Fu)>>6)&0x01010101u)*off; }
}
static void loadFrame(int slot,int c,int pose){
    int f=pose<NPOSES?c*NPOSES+pose:NCHARS*NPOSES+pose-NPOSES;
    const u32* s=(const u32*)(char_data+NCHARS*640+(bigger*NFRAMES+f)*4096);
    copyOffset((vu32*)(VRAM+0x10000+(slot?896:0)*32),s,1024,128+slot*64);
}
static const u16* charPal(int c,int slot){ return (const u16*)(char_data+c*640+col[slot]*128); }
static void putPal(int slot,const u16* p){ vu16* d=(vu16*)(PAL+0x200)+128+slot*64; for(int i=0;i<64;i++) d[i]=p[i]; }
static void loadPal(int slot,int c){ putPal(slot,charPal(c,slot)); }
static void charObj(int x,int y,int slot,int flip){
    int n=nobj; obj(x,y,3,slot?896:0,0,flip,0); if(nobj>n) oam[n].a0|=0x2000;
}
// Grosse Portraets (128x128) fuer VS- und Siegerbildschirme
static void loadPortrait(int half,int c,int win,int black,int color){
    const uint8_t* s=char_data+NCHARS*640+2*NFRAMES*4096+(c*2+win)*(640+16384);
    if(black){ vu16* d=(vu16*)(PAL+0x200)+128+half*64; for(int i=0;i<64;i++) d[i]=0; } else putPal(half,(const u16*)(s+color*128));
    copyOffset((vu32*)(VRAM+0x10000+half*512*32),(const u32*)(s+640),4096,128+half*64);
}
static void portrait(int x,int y,int half,int flip){
    for(int q=0;q<4;q++){ int col=q&1,row=q>>1; int n=nobj; obj(x+(flip?1-col:col)*64,y+row*64,3,half*512+q*128,0,flip,0); if(nobj>n) oam[n].a0|=0x2000; }
}
static void shapeTile(int tile,int size,int shape){
    vu32* d=(vu32*)(VRAM+0x10000+tile*32); int tw=size/8;
    for(int ty=0;ty<tw;ty++) for(int tx=0;tx<tw;tx++) for(int y=0;y<8;y++){ u32 v=0;
        for(int x=0;x<8;x++){
            int px=(tx*8+x)*2-size+1, py=(ty*8+y)*2-size+1, r=px*px+py*py, R=size*size, col=0;
            if(shape==0){ if(r<R/4) col=1; else if(r<R*3/5) col=2; else if(r<R*9/10) col=3; }        // Kugel
            if(shape==1){ int qx=px+size*2/3; if(r<R && qx*qx+py*py>R) col=(r>R*2/3)?1:2; }         // Klinge
            if(shape==2){ R=R*9/16; if(r<R && r>R*3/4) col=2; else if(r<=R*3/4 && ((x+y)&1)) col=3; }         // Schild
            v|=(u32)col<<(4*x);
        }
        d[((ty*tw+tx)*8)+y]=v;
    }
}
static void palColor(int bank,int i,u16 c){ ((vu16*)(PAL+0x200))[bank*16+i]=c; }
static void shapePal(int bank,u16 c){
    vu16* p=(vu16*)(PAL+0x200+bank*32);
    int r=c&31,g=(c>>5)&31,b=c>>10;
    p[1]=C(31,31,31); p[2]=C((r+31)/2,(g+31)/2,(b+31)/2); p[3]=c;
}

// ---------- Kampf ----------
static void spawn(Player* p,int i){
    p->x=FX(i?242:142); p->y=FX(PLAT_Y-76); p->plat=0; p->chg=p->charge=p->stored=0; p->dropT=p->airSide=0; p->vx=p->vy=0; p->face=i?-1:1; p->ground=0; p->jumps=airJumps(p->c); p->move=M_NONE; p->mt=0;
    p->stun=p->kmag=0; p->pct=sudden?300:0; p->inv=150; p->spawn=150; p->sh=100; p->shield=0; p->dodge=p->roll=0;
    p->ledge=0; p->helpless=0; p->upUsed=0; p->squat=0; p->dead=0; p->grab=p->grabbed=p->lag=0; p->lastHit=0; p->airdodged=0; p->fast=0;
}
// ---------- Musik (Direct Sound A, Timer 0 + DMA 1) ----------
static int musicOn, musicPos; static u16 musicLast;
#ifdef HOST
static void dmaStart(int pos){ (void)pos; }
#else
static void dmaStart(int pos){ REG(0xC6)=0; *(vu32*)(IO+0xBC)=(u32)(music_data+SND_OFF[snd]+pos); *(vu32*)(IO+0xC0)=(u32)(IO+0xA0); REG(0xC6)=0xB640; }
#endif
static void musicStop(void){ REG(0xC6)=0; REG(0x102)=0; REG(0x106)=0; musicOn=0; }
static void musicStart(void){
    if(musicOn) return;
    REG(0x82)=0x0B06;
    REG(0x104)=0; REG(0x106)=0x84;           // Timer 1 zaehlt die gespielten Samples
    dmaStart(musicPos); musicLast=0;
    REG(0x100)=65536-16777216/SAMPLE_RATE; REG(0x102)=0x80; musicOn=1;
}
static void musicTick(void){
    if(!musicOn) return;
    u16 now=REG(0x104); musicPos+=(u16)(now-musicLast); musicLast=now;
    if(musicPos>=SND_LEN[snd]-448){ musicPos=0; dmaStart(0); }
}

static void loadStage(void){
    REG(0x00)=0x80;
    vu16* bp=(vu16*)PAL; for(int i=1;i<191;i++) bp[i]=stage_pal[stg][i];
    for(int i=0;i<11;i++) bp[193+i]=sky_col[stg][i];
    bp[0]=sky_col[stg][0]; bp[204]=C(31,31,31);
    vu32* d=(vu32*)VRAM; const u32* s=(const u32*)stage_tiles[stg]; for(int i=0;i<STAGE[stg].ntiles*16;i++) d[i]=s[i];
    vu16* map=(vu16*)(VRAM+0xE000); for(int y=0;y<32;y++) for(int x=0;x<64;x++) map[(x>>5)*1024+y*32+(x&31)]=stage_map[stg][y*64+x];
}
static void camTarget(int* tx,int* ty){
    int x=0,y=0,n=0;
    for(int i=0;i<2;i++) if(!P[i].dead){ int px=P[i].x>>8, py=P[i].y>>8; x+=px<0?0:px>384?384:px; y+=py<0?0:py>240?240:py; n++; }
    if(B.on){ x+=B.x>>8; y+=(B.y>>8)-24; n++; }
    if(n){ x/=n; y/=n; } else { x=192; y=PLAT_Y; }
    *tx=x-120; *ty=y-96;
    if(*tx<0)*tx=0; if(*tx>144)*tx=144; if(*ty<0)*ty=0; if(*ty>96)*ty=96;
}
static void scroll(void){
    int sx=camx, sy=camy;
    if(shake){ shake--; sx+=(shake&2)?2:-2; sy+=(shake&1)?1:-1; }
    REG(0x14)=sx&511; REG(0x16)=sy&255; REG(0x18)=(camx/4)&255; REG(0x1A)=(camy/4)&255;
}
static void barTiles(void);
static void startFight(void){
    loadStage();
    for(int i=0;i<2;i++){ Player z={0}; P[i]=z; P[i].c=sel[i]; P[i].stocks=(sudden||mode==1)?1:3; P[i].cpu=i; P[i].shownFrame=-1; spawn(&P[i],i); S[i].on=0; loadPal(i,sel[i]); shapePal(2+i,F[sel[i]].pcol);
        shapeTile(128+i*4,16,F[sel[i]].shape); shapeTile(212+i*16,32,F[sel[i]].shape); }
    shapeTile(144,64,2); shapeTile(208,8,0); shapeTile(244,32,0);
    shapePal(4,C(8,24,31)); shapePal(5,C(31,28,4));
    fin[0].type=fin[1].type=-1; for(int i=0;i<12;i++) met[i/6][i%6].on=0; banner=0; B.on=0; ptn=0; for(int i=0;i<20;i++) pt[i].life=0;
    barTiles(); shapePal(6,C(20,18,14)); shapeTile(212,32,F[sel[0]].shape);
    timeLeft=sudden?0:120*60; hitstop=0; paused=0; shake=0; sparkT=0; state=ST_FIGHT; stateT=0; cls();
    camTarget(&camx,&camy); scroll();
    REG(0x00)=0x1000|0x40|0x100|0x200|0x400;
    musicStart();
}

static void emit(int x,int y,int n,int speed,int bank);
static void thud(int sweep,int freq);
static int onBoss(int x,int y,int w,int h);
static void hurtBoss(int dmg,int by);
static void startFinale(int i);
static void barTiles(void);
static void launch(Player* v,Player* a,int dmg,int base,int grow,int dx,int dy){
    v->pct+=dmg; if(v->pct>999) v->pct=999;
    int t=v->pct*10+v->pct*dmg*5;
    int kb=((t*280/(F[v->c].weight+100))/100+18)*grow/100+base;
    v->kmag=kb*10; v->kdx=dx; v->kdy=dy; v->stun=kb*2/5+4; v->vx=v->vy=0;
    if(dy<0){ v->ground=0; v->y-=FX(1); } else if(v->ground){ v->kdy=-dy; v->ground=0; v->y-=FX(1); }
    v->move=M_NONE; v->shield=0; v->ledge=0; v->squat=0; v->spawn=0; v->helpless=0; v->upUsed=0; v->grab=v->grabbed=0; v->dodge=v->roll=0; v->fast=0; v->jumps=airJumps(v->c);
    v->lastHit=1; v->chg=v->charge=v->stored=0; v->flash=5;
    v->meter+=dmg/2; if(v->meter>MFULL) v->meter=MFULL; if(fin[a-P].type<0) a->meter+=dmg; if(a->meter>MFULL) a->meter=MFULL;
    emit(v->x>>8,(v->y>>8)-18,dmg>9?10:5,dmg>9?700:450,5); if(kb>110) thud(0x001D,0x380);
    sparkX=v->x>>8; sparkY=(v->y>>8)-18; sparkT=8; if(kb>110) shake=12;
    hitstop=dmg/2+3; if(dmg>6) shake=6+dmg/2; sfx(dmg>9?0xF300:0xA100, dmg>9?0x63:0x42);
}
// Treffer mit Richtung 'dir'
static void hit(Player* v,Player* a,int dir,int dmg,int base,int grow,int dx,int dy){
    if(v->dead||v->inv>0) return;
    if(v->shield){ v->sh-=dmg*2; v->vx=dir*FX(2); v->lag=8; sfx(0x8100,0x21);
        if(v->sh<=0){ v->sh=40; v->shield=0; v->lag=150; sfx(0xF700,0x71); } return; }
    launch(v,a,dmg,base,grow,dx*dir,dy);
}

static void startMove(Player* p,int m,int held){
    p->move=m; p->mt=0; p->hitDone=0; p->shield=0; p->chg=0; p->charge=0;
    if(m==M_SIDE||m==M_UP&&p->ground||m==M_DOWN||m==M_SHOT||m==M_DASH||m==M_BURST){
        p->btn=(m==M_SHOT||m==M_DASH||m==M_BURST)?K_B:K_A;
        p->chg=(held&p->btn)!=0;
        if(m==M_SHOT){ p->charge=p->stored; p->stored=0; }
    }
    if(m==M_UPB){ p->vy=-1600; p->vx=p->face*220; p->ground=0; p->upUsed=1; p->y-=FX(1); sfx(0x9200,0x34); }
    else if(p->ground) p->vx=0;
    else if(m==M_DASH){ p->vy=0; p->airSide=1; }
}
// B-Taste: welche Spezialattacke?
static void special(Player* p,int i,int held,int dir){
    if(dir) p->face=dir;
    if(held&K_UP){ if(p->ground||!p->upUsed) startMove(p,M_UPB,held); }
    else if(held&K_DOWN) startMove(p,M_BURST,held);
    else if(dir){ if(p->ground||!p->airSide) startMove(p,M_DASH,held); }
    else if(!p->shotCd&&!S[i].on) startMove(p,M_SHOT,held);
}

static void ko(Player* p,Player* o){
    p->dead=70; sfx(0xF700,0x55); thud(0x001F,0x400); shake=30;
    { int x=p->x>>8, y=p->y>>8; x=x<camx+8?camx+8:x>camx+232?camx+232:x; y=y<camy+8?camy+8:y>camy+150?camy+150:y; emit(x,y,20,1000,5); }
    if(fightMode==0||sudden) p->stocks--;
    else { p->score--; if(p->lastHit) o->score++; }
}

static void update(int i,int held,int down){
    Player *p=&P[i], *o=&P[i^1]; const Fighter* f=&F[p->c];
    p->anim++;
    if(p->dead){ if(--p->dead==0 && p->stocks>0) spawn(p,i); return; }
    if(p->inv) p->inv--;
    if(p->ledgeCd) p->ledgeCd--;
    if(p->shotCd) p->shotCd--;
    if(p->dropT) p->dropT--;
    if(p->dash) p->dash--;
    if(p->tapT) p->tapT--;
    if(down&(K_LEFT|K_RIGHT)){ int d=(down&K_RIGHT)?1:-1; if(p->tapT && p->tapDir==d && !p->dash){ p->dash=20; sfx(0x6100,0x24); emit((p->x>>8)-d*10,(p->y>>8)-2,4,200,6); } p->tapDir=d; p->tapT=14; }
    if(!p->shield && p->sh<100 && !(p->anim&3)) p->sh++;
    if(p->spawn){ p->spawn--; if(!(held&(K_LEFT|K_RIGHT|K_A|K_B|K_UP|K_DOWN)) && p->spawn) return; p->spawn=0; p->inv=60; }
    if(p->grabbed){ p->grabbed--; return; }
    int dir=(held&K_RIGHT)?1:(held&K_LEFT)?-1:0;
    p->duck=p->ground && (held&K_DOWN) && !p->stun;
    if(fin[i].type==1) return;
    if((held&K_DOWN) && (down&K_B) && p->meter>=MFULL && !p->stun && !p->grabbed && fin[i].type<0){ startFinale(i); return; }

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
        if(p->ledge>8 && (down&(K_UP|K_A|in))){ p->ledge=0; p->y=FX(PLAT_Y); p->x=FX(p->face>0?PLAT_L+10:PLAT_R-10); p->ground=1; p->plat=0; p->inv=24; p->lag=10; }
        else if((p->ledge>8 && (down&K_DOWN)) || p->ledge>150){ p->ledge=0; p->ledgeCd=40; p->jumps=airJumps(p->c); }
        return;
    }

    int busy=0;
    if(p->stun){ p->stun--; busy=1; if(p->ground) p->vx=p->vx*7/8; else p->vx+=dir*6; }
    else if(p->lag){ p->lag--; busy=1; p->vx=p->vx*7/8; }
    else if(p->dodge){ p->dodge--; busy=1; p->vx=p->vx*7/8; }
    else if(p->roll){ p->roll--; busy=1; p->vx=p->roll>4?p->face*-600:0; }
    else if(p->move!=M_NONE && p->chg){          // Aufladen: Taste gedrueckt halten
        busy=1; p->hold++;
        if(p->charge<MAX_CHARGE){ p->charge++; if(p->charge==MAX_CHARGE) sfx(0x8200,0x11); }
        if(p->ground) p->vx=p->vx*3/4;
        if(p->move==M_SHOT && (down&K_R)){ p->stored=p->charge; p->chg=0; p->move=M_NONE; p->lag=4; }
        else if(!(held&p->btn) || p->hold>150){ p->chg=0; p->hold=0; }
    }
    else if(p->move!=M_NONE){
        const Move* m=&MV[p->move]; p->mt++; busy=1; p->hold=0;
        if(p->move==M_SHOT && p->mt==m->start){ Shot* s=&S[i]; s->on=1; s->t=60; s->power=p->charge; s->vx=p->face*(f->pspeed+p->charge*6); s->x=p->x+p->face*FX(SZ(14)); s->y=p->y-FX(SZ(18)); p->shotCd=f->cool; p->charge=0; sfx(0x7100,0x23); }
        if(p->move!=M_SHOT && !p->hitDone && p->mt>=m->start && p->mt<=m->end){
            int px=p->x>>8, py=p->y>>8;
            int w=SZ(m->w*f->range/100), ox2=SZ(m->ox*f->range/100), mh=SZ(m->h);
            int hx=p->face>0?px+ox2:px-ox2-w, hy=py+SZ(m->oy);
            int ox=o->x>>8, oy=o->y>>8;
            if(!o->dead && !o->inv && hx<ox+SZ(9) && hx+w>ox-SZ(9) && hy<oy && hy+mh>oy-SZ(F[o->c].hh)){
                int d=p->face; if(p->move==M_NAIR||p->move==M_DOWN||p->move==M_UPB||p->move==M_BURST) d=ox>=px?1:-1;
                hit(o,p,d,m->dmg*f->power/100*(100+p->charge)/100,m->base*(100+p->charge/2)/100,m->grow,m->dx,m->dy); p->hitDone=1;
            }
            if(i==0 && onBoss(hx,hy,w,mh)){ hurtBoss(m->dmg*f->power/100*(100+p->charge)/100,0); p->hitDone=1; }
        }
        if(p->move==M_DASH && p->mt>=m->start && p->mt<=m->end){ p->vx=p->face*(850+p->charge*8); if(!p->ground) p->vy=-56; }
        else if(!p->ground) p->vx+=dir*(p->move==M_UPB?24:14); else p->vx=p->vx*3/4;
        if(p->mt>=m->total){ if(p->move==M_UPB && !p->ground) p->helpless=1; p->move=M_NONE; }
    }

    if(!busy && p->helpless){ p->vx+=dir*24; }
    else if(!busy && p->ground){
        p->shield=0;
        if(p->squat){                              // Absprung (kurz warten fuer Oben+A / Oben+B)
            p->squat--;
            if(down&K_A){ p->squat=0; startMove(p,M_UP,held); }
            else if(down&K_B){ p->squat=0; startMove(p,M_UPB,held); }
            else if(!p->squat){ p->vy=-f->jump*108/100; p->ground=0; p->y-=FX(1); p->vx=dir*f->run; }
        }
        else if(down&K_L || ((held&K_R)&&(down&K_A))){
            int dx=(o->x-p->x)>>8;
            if(!o->dead && !o->inv && o->ground && dx*p->face>-4 && iabs(dx)<SZ(28)){ p->grab=40; o->move=M_NONE; o->shield=0; o->stun=0; o->kmag=0; o->vx=0; o->grabbed=2; p->vx=0; }
            else p->lag=18;
        }
        else if(held&K_R){
            p->vx=0; p->shield=1; if(!(p->anim&1)) p->sh--;
            if(p->sh<=0){ p->sh=40; p->shield=0; p->lag=150; }
            else if(down&(K_LEFT|K_RIGHT)){ p->shield=0; p->face=(down&K_RIGHT)?-1:1; p->roll=22; p->inv=16; }
            else if(down&K_DOWN){ p->shield=0; p->dodge=22; p->inv=16; }
        }
        else if(down&K_UP){ if(dir) p->face=dir; p->squat=4; p->vx=0; }
        else if(down&K_A){ if(held&K_DOWN) startMove(p,M_DOWN,held); else if(dir){ p->face=dir; startMove(p,M_SIDE,held);} else startMove(p,M_JAB,held); }
        else if(down&K_B) special(p,i,held,dir);
        else if(held&K_DOWN){ p->vx=0; if(p->plat && ++p->downT>7){ p->downT=0; p->ground=0; p->jumps=airJumps(p->c); p->dropT=14; p->y+=FX(2); } }
        else { p->downT=0; if(dir){ p->face=dir; p->vx=dir*f->run*(p->dash?f->dash:100)/100; } else { p->vx=0; } }
    }
    else if(!busy){                                // in der Luft
        p->vx+=dir*36; { int top=f->run*(p->dash?f->dash:100)/100; if(p->dash&&dir) p->vx=dir*top; if(p->vx>top) p->vx-=40; if(p->vx<-top) p->vx+=40; } if(!dir) p->vx=p->vx*15/16;
        if(dir) p->face=dir;
        if(down&K_A) startMove(p,(held&K_DOWN)?M_DAIR:(held&K_UP)?M_UP:M_NAIR,held);
        else if(down&K_B) special(p,i,held,dir);
        else if((down&K_UP) && p->jumps){ p->jumps--; p->vy=-f->jump*108/100; p->fast=0; sfx(0x5100,0x14); }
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
    int land=-1;
    if(!p->ground && p->y>=oldy) for(int k=0;k<4;k++){ const Plat* q=&STAGE[stg].p[k];
        if(oldy<=FX(q->y) && p->y>=FX(q->y) && x>=q->l-2 && x<=q->r+2 && !(k && (p->dropT || (held&K_DOWN)))){ land=k; break; } }
    if(p->ground){
        const Plat* q=&STAGE[stg].p[p->plat];
        if(x<q->l-2||x>q->r+2){ p->ground=0; p->jumps=airJumps(p->c); p->squat=0; p->shield=0; }
        else { p->y=FX(q->y); p->vy=0; }
    } else if(land>=0){
        p->plat=land; p->y=FX(STAGE[stg].p[land].y); if(p->vy>400||p->stun) emit(p->x>>8,p->y>>8,p->stun?8:3,300,6); p->ground=1; p->vy=0; p->jumps=airJumps(p->c); p->upUsed=0; p->airSide=0; p->helpless=0; p->airdodged=0; p->fast=0;
        if(p->move>=M_NAIR && p->move<=M_UPB && !p->chg && p->move!=M_SHOT){ p->move=M_NONE; p->lag=8; }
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
        if(side && !(o->ledge && o->face==side)){ p->ledge=1; p->face=side; p->x=FX(side>0?PLAT_L-5:PLAT_R+5); p->y=FX(PLAT_Y+28);
            p->vx=p->vy=p->kmag=0; p->move=M_NONE; p->helpless=0; p->upUsed=0; p->airSide=0; p->chg=0; p->airdodged=0; p->inv=30; }
    }
    x=p->x>>8; int y=p->y>>8;
    if(x<-44||x>428||y>300||(y<-48&&p->stun)||y<-100) ko(p,o);
}

static void updateShots(void){
    for(int i=0;i<2;i++){ Shot* s=&S[i]; if(!s->on) continue;
        s->x+=s->vx; if(--s->t<=0){ s->on=0; continue; }
        if(i==0 && onBoss((s->x>>8)-6,(s->y>>8)-6,12,12)){ hurtBoss((6+s->power/4)*F[P[i].c].power/100,0); s->on=0; continue; }
        Player *v=&P[i^1]; int dx=(s->x-v->x)>>8, dy=(v->y-s->y)>>8, r=s->power>=30?8:0;
        if(!v->dead && !v->inv && iabs(dx)<SZ(13)+r && dy>-6-r && dy<SZ(F[v->c].hh)+4+r){
            hit(v,&P[i],s->vx>0?1:-1,(6+s->power/4)*F[P[i].c].power/100,24+s->power/3,55+s->power/2,232,-108); s->on=0; }
    }
}

// ================= Effekte =================
static void emit(int x,int y,int n,int speed,int bank){
    for(int i=0;i<n;i++){ Part* q=&pt[ptn++%20]; q->x=FX(x); q->y=FX(y); q->vx=rnd(speed*2+1)-speed; q->vy=rnd(speed*2+1)-speed-speed/3; q->life=10+rnd(10); q->bank=bank; }
}
static void thud(int sweep,int freq){ REG(0x60)=sweep; REG(0x62)=0xF280; REG(0x64)=0x8000|freq; }
static void drawParts(void){
    for(int i=0;i<20;i++){ Part* q=&pt[i]; if(!q->life) continue; q->life--; q->x+=q->vx; q->y+=q->vy; q->vy+=22;
        obj((q->x>>8)-camx-4,(q->y>>8)-camy-4,0,208,q->bank,0,0); }
}
// ================= Finale Attacke =================
static const char* FIN[3]={"MEGAKUGEL","BLITZSTURM","METEORSCHAUER"};
static void barTiles(void){
    vu32* t=(vu32*)(VRAM+0xC000+160*32);
    for(int n=0;n<=8;n++) for(int y=0;y<8;y++){ u32 v=0; if(y>=1&&y<=5) for(int x=0;x<8;x++) v|=(u32)((y==1||y==5)?2:x<n?1:2)<<(4*x); t[n*8+y]=v; }
}
static void bar(int tx,int ty,int len,int val,int max,int col){
    int px=val*len*8/max; if(val>0&&!px) px=1;
    for(int i=0;i<len;i++){ int n=px-i*8; n=n<0?0:n>8?8:n; TXTMAP[ty*32+tx+i]=(160+n)|(col<<12); }
}
static void startFinale(int i){
    Player* p=&P[i]; Fin* f=&fin[i];
    p->meter=0; f->type=p->c%3; f->t=0; f->hit=0; f->who=i; p->move=M_NONE; p->chg=p->charge=0; p->kmag=p->stun=0; p->shield=0;
    banner=60; bannerC=i; hitstop=40; shake=20; p->inv=50; thud(0x0017,0x500); sfx(0xF600,0x45);
    f->x=p->x+p->face*FX(30); f->y=p->y-FX(20); f->vx=p->face*640;
    if(f->type==0) shapeTile(272,64,0), shapePal(2+i,F[p->c].pcol);
}

// ================= Boss =================
#define BOSSPAL ((const u16*)boss_data)

static void bossFrame(int pose){
    int key=B.id*12+pose; if(key==B.frame) return; B.frame=key;
    const u32* s=(const u32*)(boss_data+288+key*8192); vu32* d=(vu32*)(VRAM+0x10000+512*32); for(int i=0;i<2048;i++) d[i]=s[i];
}
static void bossPal(int red){
    for(int k=1;k<16;k++){ u16 c=BOSSPAL[B.id*16+k]; int r=c&31,g=(c>>5)&31,b=(c>>10)&31;
        if(red==1){ r=(r+31)/2; g=g*3/4; b=b*3/4; } if(red==2){ r=g=b=31; } palColor(1,k,C(r,g,b)); }
}
static void startBoss(int id){
    Boss z={0}; B=z; B.on=1; B.id=id; B.max=B.hp=level==0?300:level==1?440:600; B.x=FX(PLAT_R-50); B.y=FX(PLAT_Y); B.face=-1; B.t=100; B.frame=-1; bossPal(0);
}
static void hurtBoss(int dmg,int by){
    if(!B.on||B.dead) return;
    B.hp-=dmg; B.flash=6; if(B.state!=BS_ACT && dmg>7) B.hurt=10;
    if(fin[by].type<0) P[by].meter+=dmg; if(P[by].meter>MFULL) P[by].meter=MFULL;
    emit((B.x>>8)-B.face*6,(B.y>>8)-40,5,500,5); shake=4; hitstop=dmg/4+2; sfx(0xC200,0x52);
    if(!B.rage && B.hp<=B.max/2){ B.rage=1; B.hurt=0; shake=30; banner=0; thud(0x0026,0x300); }
    if(B.hp<=0){ B.hp=0; B.dead=110; }
}
// Trifft ein Rechteck den Boss?
static int onBoss(int x,int y,int w,int h){ int bx=B.x>>8, by=B.y>>8; return B.on&&!B.dead && x<bx+26 && x+w>bx-26 && y<by && y+h>by-88; }
static void bossHit(int dir,int dmg,int base,int grow){
    Player* p=&P[0]; if(p->dead||p->inv) return;
    hit(p,&P[1],dir,dmg*(10+level*2)/10,base+6,grow+level*8,209,-147); p->inv=45;
}
static void updateBoss(void){
    if(!B.on) return;
    if(B.flash) B.flash--;
    if(B.dead){ if(B.dead%6==0){ emit((B.x>>8)+rnd(50)-25,(B.y>>8)-rnd(80),6,600,(B.dead&2)?5:4); shake=6; sfx(0xF300,0x63); } B.dead--; return; }
    Player* p=&P[0]; int bx=B.x>>8, by=B.y>>8, px=p->x>>8, py=p->y>>8, dx=px-bx;
    for(int k=0;k<2;k++) if(B.won[k]){ B.wx[k]+=(k?1:-1)*(B.rage?900:640); int w=B.wx[k]>>8;
        if(iabs(px-w)<12 && py>by-14) bossHit(k?1:-1,14,45,60);
        if((w&7)<2) emit(w,by-2,1,200,6);
        if(w<PLAT_L-4||w>PLAT_R+4) B.won[k]=0; }
    if(B.hurt){ B.hurt--; return; }
    B.t--;
    if(B.state==BS_WALK){
        B.face=dx>0?1:-1;
        if(iabs(dx)>44) B.x+=B.face*(B.rage?330:200);
        if(B.t<=0){ B.atk=rnd(3); B.state=BS_TELL; B.t=B.rage?32:55; thud(0x0000,0x600); }
    } else if(B.state==BS_TELL){
        if(B.t<=0){ B.state=BS_ACT;
            if(B.atk==0){ B.t=50; B.wx[0]=B.wx[1]=B.x; B.won[0]=B.won[1]=1; shake=18; thud(0x001E,0x200); }
            else if(B.atk==1){ B.t=B.rage?26:34; sfx(0xA300,0x33); }
            else { B.t=45; shake=10; thud(0x0016,0x680); } }
    } else if(B.state==BS_ACT){
        if(B.atk==1){ B.x+=B.face*(B.rage?1500:1050);
            if(iabs(px-(B.x>>8))<30 && py>by-48) bossHit(B.face,18,50,70);
            if((B.t&3)==0) emit(B.x>>8,by-3,2,250,6); }
        if(B.atk==2 && B.t<38){   // Strahl in Brusthoehe: ducken oder darueber springen
            int front=dx*B.face, top=py-(p->duck?17:32);
            if(front>10 && top<by-24 && py>by-40) bossHit(B.face,16,45,65); }
        if(B.t<=0){ B.state=BS_REST; B.t=B.rage?28:60; }
    } else if(B.t<=0){ B.state=BS_WALK; B.t=(B.rage?20:45)+rnd(40); }
    if(B.x<FX(PLAT_L+28)) B.x=FX(PLAT_L+28); if(B.x>FX(PLAT_R-28)) B.x=FX(PLAT_R-28);
}
static int bossPose(void){
    static const int tell[3]={4,3,8}, act[3]={9,5,7};
    if(B.dead||B.hurt) return 10;
    if(B.state==BS_TELL) return tell[B.atk];
    if(B.state==BS_ACT) return act[B.atk];
    if(B.state==BS_REST) return B.t>40?act[B.atk]:0;
    if(B.rage && B.t>45) return 11;
    return ((stateT/12)&1)?1:((stateT/12)&2)?2:0;
}
static void drawBoss(void){
    if(!B.on) return;
    bossFrame(bossPose());
    bossPal(B.flash&2?2:(B.rage || (B.state==BS_TELL&&(B.t&4)))?1:0);
    int x=(B.x>>8)-camx, y=(B.y>>8)-camy;
    if(B.state==BS_ACT && B.atk==2 && B.t<38 && !B.dead)
        for(int k=34;k<260;k+=20) obj(x+B.face*k-16,y-32-16+((B.t+k/20)&1)*2,2,212,5,B.face<0,0);
    for(int k=0;k<2;k++) if(B.won[k]) obj((B.wx[k]>>8)-camx-16,y-24,2,212,6,!k,0);
    if(!(B.dead && (B.dead&4)))
        for(int q=0;q<4;q++){ int col=q&1, row=q>>1, sx=x-64+(B.face<0?(1-col):col)*64; obj(sx,y-124+row*64,3,512+q*64,1,B.face<0,0); }
    if(B.state==BS_TELL && (B.t&8)){ int m=y-106; if(m<20)m=20; int cx=x<8?8:x>232?232:x; TXTMAP[(m/8)*32+cx/8]=(40)|(RED<<12); }
}
static void bossHud(void){
    text(1,0,BNAME[B.id],YELLOW); bar(1,1,28,B.hp,B.max,RED);
    if(B.state==BS_TELL){ static const char* W[3]={"BEBEN! SPRINGEN!","ANSTURM! AUSWEICHEN!","STRAHL! DUCKEN!"}; ctext(3,W[B.atk],(stateT&8)?RED:WHITE); }
    else if(B.rage && B.hp>B.max/2-60 && B.hp>0) ctext(3,"WUTMODUS!",RED);
}

// ================= Finale: Ablauf =================
static void updateFinale(void){
    for(int i=0;i<2;i++){ Fin* f=&fin[i]; if(f->type<0) continue;
        Player *p=&P[i], *o=&P[i^1]; f->t++;
        int boss=B.on && !B.dead && i==0;
        int tx=boss?B.x:o->x, ty=boss?B.y-FX(40):o->y-FX(16);
        if(!boss && o->dead){ if(f->type==1) f->type=-1; tx=f->x; ty=f->y; if(f->type<0) continue; }
        if(f->type==0){                                   // Megakugel
            f->x+=f->vx; if(f->y<ty) f->y+=180; else f->y-=180;
            int x=f->x>>8,y=f->y>>8;
            if(!f->hit){ if(boss){ if(onBoss(x-28,y-28,56,56)){ hurtBoss(40,i); f->hit=1; } }
                else if(!o->dead&&!o->inv && iabs((o->x>>8)-x)<34 && iabs((o->y>>8)-16-y)<36){ hit(o,p,f->vx>0?1:-1,24,45,70,209,-147); f->hit=1; emit(x,y,16,800,5); shake=24; } }
            if(f->t>100) f->type=-1;
        } else if(f->type==1){                            // Blitzsturm
            int dx=tx-p->x, dy=(ty+FX(16))-p->y; if(boss) dy=FX(PLAT_Y)-p->y;
            p->x+=dx>FX(5)?FX(5):dx<-FX(5)?-FX(5):dx; p->y+=dy>FX(4)?FX(4):dy<-FX(4)?-FX(4):dy; p->vx=p->vy=0; p->face=dx>0?1:-1; p->inv=4; p->ground=0;
            if((f->t&2)) emit(p->x>>8,(p->y>>8)-16,2,300,2+i);
            if(iabs(dx)<FX(boss?30:14) && iabs(dy)<FX(16)){
                if(boss){ hurtBoss(40,i); } else if(!o->inv){ hit(o,p,p->face,22,45,70,196,-165); }
                emit(tx>>8,ty>>8,16,800,5); shake=24; f->type=-1; }
            else if(f->t>40) f->type=-1;
        } else {                                          // Meteorschauer: 6 Brocken, man kann weglaufen
            if(f->t%10==1 && f->hit<6){ Met* q=&met[i][f->hit]; q->x=tx+(f->hit?FX(rnd(41)-20):0); q->y=ty-FX(100); q->on=1; f->hit++; }
            int any=f->hit<6;
            for(int k=0;k<6;k++){ Met* q=&met[i][k]; if(!q->on) continue; any=1;
                q->y+=FX(4); int x=q->x>>8,y=q->y>>8; if((f->t&3)==0) emit(x,y-10,1,100,5);
                if(boss){ if(onBoss(x-8,y-8,16,16)){ hurtBoss(7,i); q->on=0; } }
                else if(!o->dead&&!o->inv && iabs((o->x>>8)-x)<SZ(13) && iabs((o->y>>8)-SZ(16)-y)<SZ(20)){ hit(o,p,x<(o->x>>8)?1:-1,5,18,20,150,-200); o->inv=12; q->on=0; }
                if(y>PLAT_Y){ emit(x,PLAT_Y,3,300,6); q->on=0; } }
            if(!any || f->t>110) f->type=-1;
        }
    }
}
static void drawFinale(void){
    for(int i=0;i<2;i++){ Fin* f=&fin[i]; if(f->type<0) continue; int x=(f->x>>8)-camx, y=(f->y>>8)-camy;
        if(f->type==0) obj(x-32,y-32,3,272,2+i,f->vx<0,0);
        if(f->type==2) for(int k=0;k<6;k++) if(met[i][k].on) obj((met[i][k].x>>8)-camx-16,(met[i][k].y>>8)-camy-16,2,212+i*16,2+i,0,0); }
}

// ---------- Computergegner: haelt Abstand, greift an, zieht sich zurueck ----------
enum { AI_NEUTRAL, AI_ATTACK, AI_RETREAT, AI_DEFEND };
static void cpu(int me,int* held,int* down){
    Player *p=&P[me], *o=&P[me^1];
    static int hs[2], ph[2], gl[2], it[2], tm[2], think[2], dist[2], wasMove[2], swing[2];
    int x=p->x>>8, y=p->y>>8, ox=o->x>>8, dx=ox-x, dy=(o->y>>8)-y, ad=iabs(dx), d=0, h=hs[me];
    int react=level==0?24:level==1?13:6;
    int toward=dx>0?K_RIGHT:K_LEFT, away=dx>0?K_LEFT:K_RIGHT, facing=(dx>0)==(p->face>0);
    int reach=SZ(24)*F[p->c].range/100;
    *held=0; *down=0;
    if(p->dead) return;
    if(p->spawn){ if(p->spawn<100) *held=K_LEFT; return; }
    if(p->ledge){ if(p->ledge>20+rnd(30)) *down=rnd(4)?K_UP:K_DOWN; return; }
    if(p->grab){ if(p->grab<30) *down=dx>0?K_RIGHT:K_LEFT; return; }
    if(!p->ground && (x<PLAT_L+2||x>PLAT_R-2)){              // zurueck zur Buehne
        *held=x<192?K_RIGHT:K_LEFT;
        if(p->vy>0 && y>PLAT_Y-8 && !p->stun){
            if(p->jumps) *down=K_UP;
            else if(!p->airSide && level>0 && (x<PLAT_L-20||x>PLAT_R+20)) *down=K_B;
            else if(!p->upUsed && y>PLAT_Y+6 && (level>0||rnd(8)==0)){ *held|=K_UP; *down=K_B; } }
        it[me]=AI_RETREAT; tm[me]=20; ph[me]=0; return;
    }
    if(tm[me]) tm[me]--;
    // nach jedem Angriff erst einmal Luft holen
    if(wasMove[me] && p->move==M_NONE){ swing[me]=0; if(rnd(100)<62){ it[me]=AI_RETREAT; tm[me]=(level==2?10:14)+rnd(20); } else { it[me]=AI_ATTACK; tm[me]=30; } }
    wasMove[me]=(p->move!=M_NONE);
    if(--think[me]<=0){
        think[me]=react+rnd(react);
        int oOff=!o->dead && (ox<PLAT_L-4||ox>PLAT_R+4);
        int danger=!o->dead && o->move!=M_NONE && ad<56 && iabs(dy)<36;
        int punish=!o->dead && (o->lag>6 || (o->move!=M_NONE && o->mt>MV[o->move].end)) && ad<90;
        h=0;
        if(o->dead){ it[me]=AI_NEUTRAL; h=x<192?K_RIGHT:K_LEFT; if(iabs(x-192)<30) h=rnd(6)?0:K_UP; }
        else if(danger && rnd(100)<25+level*22){ it[me]=AI_DEFEND; tm[me]=12+rnd(14);
            int r=rnd(100); if(r<45) h=K_R; else if(r<70){ h=K_R|away; } else if(r<88){ h=away; d=K_UP; } else { h=away; } }
        else if(oOff){                                        // an der Kante lauern
            int edge=ox<192?PLAT_L+22:PLAT_R-22;
            if(iabs(x-edge)>8) h=x<edge?K_RIGHT:K_LEFT;
            else if(!facing) h=toward;
            else if(rnd(100)<20+level*15) d=(ad<reach+10)?K_A:K_B, h=(ad<reach+10)?toward:0; }
        else {
            if(punish && level>0 && rnd(100)<40+level*20){ it[me]=AI_ATTACK; tm[me]=50; }
            if(!tm[me]){                                      // neue Absicht
                int r=rnd(100), agg=62+level*13;
                if(r<agg){ it[me]=AI_ATTACK; tm[me]=60+rnd(45); }
                else if(r<agg+15){ it[me]=AI_RETREAT; tm[me]=15+rnd(25); }
                else { it[me]=AI_NEUTRAL; tm[me]=16+rnd(26); dist[me]=52+rnd(40); } }
            if(it[me]==AI_NEUTRAL){                           // Abstand halten
                int r=rnd(100);
                if(ad>dist[me]+14) h=toward; else if(ad<dist[me]-14) h=away; else if(!facing) h=toward;
                if(r<12) d=K_UP;
                else if(r<12+level*9 && ad>70 && iabs(dy)<24 && facing){ d=K_B; h=0; }
                else if(ad<reach+6 && iabs(dy)<30 && r<70){ d=K_A; h=rnd(2)?toward:0; } }
            else if(it[me]==AI_RETREAT){
                h=ad<90?away:0;
                if((dx>0 && x<PLAT_L+34)||(dx<0 && x>PLAT_R-34)){ h=rnd(2)?toward:0; if(rnd(2)) d=K_UP; }   // nicht in die Ecke
                else if(rnd(100)<16) d=K_UP;
                if(ad>70 && iabs(dy)<24 && facing && level>0 && rnd(100)<18){ d=K_B; h=0; } }
            else if(it[me]==AI_ATTACK){
                if(ad<reach+8 && iabs(dy)<34){
                    int r=rnd(100); h=facing?0:toward;
                    if(level==0 && r<35){}
                    else if(r<24) d=K_A, h=0;
                    else if(r<50) d=K_A, h=toward;
                    else if(r<60) d=K_A, h=K_DOWN;
                    else if(r<68) d=K_L;
                    else if(r<80) d=K_UP, h=toward;
                    else if(r<86 && level>0) h=K_DOWN, d=K_B;
                    else d=K_A;
                    if(d&(K_A|K_B|K_L)) swing[me]++;
                } else {
                    h=toward;
                    if(dy<-24 && ad<70) d=K_UP;
                    else if(ad>44 && ad<80 && iabs(dy)<24 && level>0 && rnd(100)<14) d=K_B;
                    else if(ad<60 && rnd(100)<18) d=K_UP;       // Luftangriff vorbereiten
                }
                if(!p->ground && ad<reach+16 && iabs(dy)<40) d=K_A;
            }
        }
    }
    if(it[me]==AI_DEFEND && !tm[me]){ it[me]=AI_ATTACK; tm[me]=30; h=0; }
    if(p->ground && ((x<PLAT_L+8&&(h&K_LEFT))||(x>PLAT_R-8&&(h&K_RIGHT)))) h&=~(K_LEFT|K_RIGHT);
    if(p->ground && p->plat && dy>24) h=K_DOWN;
    hs[me]=h;
    *held=h|d; *down=d|(h&~ph[me]&(K_A|K_B|K_R|K_DOWN)); ph[me]=h;
    if(p->meter>=MFULL && level>0 && !o->dead && ad<130 && rnd(level==2?40:120)==0){ *down|=K_B; *held|=K_B|K_DOWN; }
    if(p->chg){ if(p->charge<=1) gl[me]=rnd(level*25+2); if(p->charge<gl[me]) *held|=p->btn; else *held&=~p->btn; }
    hs[me]&=~(K_A|K_B); 
}

// ---------- Zeichnen ----------
static int poseOf(Player* p){
    if(p->stun||p->grabbed) return 10;
    if(p->lag>60) return 3;
    if(p->ledge) return 4;
    if(p->roll) return 5;
    if(p->dodge||p->shield||p->grab) return 8;
    if(p->chg) return p->move==M_SHOT?F[p->c].ppose:p->move==M_DOWN?3:p->move==M_UP?3:p->move==M_DASH?2:8;
    if(p->move==M_SHOT) return F[p->c].ppose;
    if(p->move!=M_NONE) return (p->mt<MV[p->move].start/2)?0:MV[p->move].pose;
    if(p->squat||p->lag) return 3;
    if(!p->ground) return 4;
    if(iabs(p->vx)>60) return ((p->anim/7)&1)?1:2;
    return 0;
}
static void chargePal(int i,int white){
    const u16* s=charPal(P[i].c,i); vu16* d=(vu16*)(PAL+0x200)+128+i*64;
    for(int k=1;k<64;k++){ u16 c=s[k]; if(white){ int r=(c&31),g=(c>>5)&31,b=c>>10; c=C((r+31)/2,(g+31)/2,(b+20)/2); } d[k]=c; }
}
// Werwolf: nutzt das zweite Blatt als Zwischenbilder
static int animPose(Player* p){
    int q=poseOf(p);
    if(p->c!=ANIMC) return q;
    if(q==1||q==2){ static const uint8_t run[4]={1,2,13,14}; return run[(p->anim/6)&3]; }
    if(p->move!=M_NONE && !p->chg && !p->stun && p->mt<MV[p->move].start && (q==0||q==MV[p->move].pose)) return NPOSES+MV[p->move].pose;
    return q;
}
static void drawFight(void){
    int tx,ty; camTarget(&tx,&ty); camx+=(tx-camx)/6+(tx>camx)-(tx<camx); camy+=(ty-camy)/6+(ty>camy)-(ty<camy); scroll();
    for(int i=0;i<2;i++){ Player* p=&P[i]; if(p->dead) continue;
        int q=animPose(p), f=p->c*64+q; if(f!=p->shownFrame){ loadFrame(i,p->c,q); p->shownFrame=f; }
        if(p->flash) p->flash--;
        int w=p->flash>1 || ((p->chg||p->stored>=MAX_CHARGE) && (p->anim&4)); if(w!=p->palState){ p->palState=w; chargePal(i,w); } }
    drawParts(); drawFinale();
    if(sparkT){ sparkT--; obj(sparkX-camx-16,sparkY-camy-16,2,244,5,sparkT&1,0); }
    for(int i=0;i<2;i++){ Shot* s=&S[i]; if(!s->on) continue;
        int x=(s->x>>8)-camx, y=(s->y>>8)-camy;
        if(s->power>=30) obj(x-16,y-16,2,212+i*16,2+i,s->vx<0,0); else obj(x-8,y-8,1,128+i*4,2+i,s->vx<0,0); }
    for(int i=0;i<2;i++){ Player* p=&P[i]; if(p->dead) continue;
        int x=(p->x>>8)-camx, y=(p->y>>8)-camy;
        if(p->chg && p->charge>20) x+=(p->anim&2)?1:-1;
        if(p->shield) obj(x-32,y-SZ(50),3,144,4,0,1);
        if(!(p->inv && (p->anim&4) && !p->roll)) charObj(x-32,y-62,i,p->face<0);
        if(p->chg && p->move==M_SHOT){ if(p->charge>=30) obj(x+p->face*16-16,y-34,2,212+i*16,2+i,p->face<0,0); else if(p->charge>6) obj(x+p->face*14-8,y-26,1,128+i*4,2+i,p->face<0,0); }
        if(p->spawn) for(int k=-2;k<2;k++) obj(x+k*8,y-1,0,208,5,0,0);
        if(x<0||x>239||y<10||y>176){ int cx=x<8?8:x>232?232:x, cy=y<24?24:y>150?150:y-20;
            TXTMAP[(cy/8)*32+cx/8]=(i?1+2:1+15)|((i?RED:YELLOW)<<12); }
    }
    drawBoss();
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
    for(int i=0;i<2;i++){ if(B.on&&i) continue; int tx=i?20:2; bar(tx,14,8,P[i].meter,MFULL,P[i].meter>=MFULL?((stateT&8)?WHITE:RED):YELLOW); }
    if(P[0].meter>=MFULL && !B.on) ctext(13,"UNTEN+B: FINALE!",(stateT&16)?YELLOW:WHITE);
    if(banner){ banner--; ctext(5,F[P[bannerC].c].name,YELLOW); ctext(7,FIN[P[bannerC].c%3],(banner&4)?RED:WHITE); }
    if(B.on) bossHud();
    for(int i=0;i<(B.on?1:2);i++){ Player* p=&P[i]; int tx=i?20:2;
        int col=p->pct<50?WHITE:p->pct<100?YELLOW:RED;
        number(tx,17,p->pct,col);
        text(tx,15,F[p->c].name,i?RED:YELLOW);
        text(tx,16,i?"CPU":"P1",WHITE);
        if(gameMode==2){} else if(fightMode==0||sudden){ for(int k=0;k<p->stocks;k++) text(tx+4+k,16,"!",YELLOW); }
        else { text(tx+4,16,"<>",WHITE); small(tx+6,16,p->score,p->score<0?RED:YELLOW); }
    }
    if(fightMode==1 && !sudden){ int s=(timeLeft+59)/60; char b[5]={'0'+s/60,':','0'+(s%60)/10,'0'+s%10,0}; ctext(0,b,s<=10?RED:WHITE); }
    if(sudden && stateT<120) ctext(5,"SUDDEN DEATH!",RED);
    else if(!sudden && stateT<60) ctext(5,"LOS!",YELLOW);
}

static void bigQ(int tx,int ty){ for(int q=0;q<4;q++) TXTMAP[(ty+(q>>1))*32+tx+(q&1)]=(108+q)|(WHITE<<12); }
static void loadSky(int s){ vu16* bp=(vu16*)PAL; for(int i=0;i<11;i++) bp[193+i]=sky_col[s][i]; bp[0]=sky_col[s][0]; }
static const char* MODEN[2]={"3 LEBEN","2 MINUTEN"};
static const char* STUFEN[3]={"LEICHT","MITTEL","SCHWER"};
static void showMenu(void){
    musicStop(); musicPos=0; cheat=0; selPresses=0; adv=0; B.on=0;
    cls(); REG(0x00)=0x1000|0x40|0x100|0x400; REG(0x18)=0; REG(0x1A)=0;
    loadSky(stg);
    ctext(1,"B R A W L E R",YELLOW);
    static const char* L[7]={"ABENTEUER","ARCADE","TRAINING","GALERIE","REGELN:","CPU:","FIGUREN:"};
    for(int i=0;i<7;i++){ int y=3+i*2+(i>3); text(7,y,cursor==i?">":" ",RED); text(9,y,L[i],cursor==i?YELLOW:WHITE); }
    text(17,12,MODEN[mode],YELLOW); text(17,14,STUFEN[level],YELLOW); text(18,16,bigger?"GROSS":"NORMAL",YELLOW);
    if(nextLocked()>=0){ text(2,18,"SIEGE BIS HERAUSFORDERER:",WHITE); small(28,18,3-wins,YELLOW); }
    else ctext(18,"ALLE KAEMPFER FREI!",YELLOW);
}

static void copy32(u32 tile,const unsigned int* s,int words){ vu32* d=(vu32*)(VRAM+0x10000+tile*32); for(int i=0;i<words;i++) d[i]=s[i]; }
// ---------- Level-Auswahl ----------
static const short TX[5]={20,92,20,92,168}, TY[5]={30,30,78,78,54};
static void showStage(void){
    cls(); ctext(1,"WAEHLE DAS LEVEL",YELLOW);
    bigQ((TX[4]+24)/8,(TY[4]+8)/8); text((TX[4]+8)/8,(TY[4]+32)/8+1,"ZUFALL",stagePick==4?YELLOW:WHITE);
    ctext(15,stagePick<4?STAGE[stagePick].name:"ZUFALL",YELLOW);
    { char t[10]="SOUND 1"; t[6]='1'+snd; ctext(17,t,WHITE); ctext(19,"L-R: SOUND WAEHLEN",WHITE); text(10,17,"<",RED); text(19,17,">",RED); }
}
static void drawStage(void){
    for(int i=0;i<5;i++){
        u16 frameCol=(stagePick==i)?((stateT&8)?C(31,31,0):C(31,8,4)):C(9,9,12);
        if(i<4){ palColor(10+i,15,frameCol); wideObj(TX[i],TY[i],768+i*32,10+i); }
        else { palColor(8,2,frameCol); obj(TX[i]+16,TY[i],2,640,8,0,0); }
    }
}
static void cursorTiles(void);
static void enterStage(void){
    state=ST_STAGE; REG(0x00)=0x1000|0x40|0x100|0x400; loadSky(stg);
    musicStop(); musicPos=0; musicStart();
    { vu32* d=(vu32*)(VRAM+0x10000+640*32); for(int t=0;t<16;t++) for(int y=0;y<8;y++){ u32 v=0; for(int x=0;x<8;x++){ int px=(t%4)*8+x, py=(t/4)*8+y; v|=(u32)((px<2||py<2||px>29||py>29)?2:1)<<(4*x); } d[t*8+y]=v; }
      palColor(8,1,C(5,5,8)); }
    for(int i=0;i<4;i++){ copy32(768+i*32,&thumb_gfx[i*256],256); for(int k=0;k<16;k++) palColor(10+i,k,thumb_pal[i*16+k]); }
    showStage();
}

// ---------- Herausforderer / Freischaltung ----------
static void backdrop(int red){
    vu16* bp=(vu16*)PAL; for(int i=0;i<11;i++){ int v=4+(i<6?i:10-i)*3; bp[193+i]=red?C(v+5,0,1):C(1,v/2+3,v+9); } bp[0]=bp[193];
}
static void enterChallenger(void){
    state=ST_CHALLENGER; stateT=0; challenger=nextLocked(); cls(); musicStop();
    REG(0x00)=0x1000|0x40|0x100|0x400; REG(0x18)=0; REG(0x1A)=0; backdrop(1);
    loadPortrait(0,challenger,0,1,0); col[1]=0;
    shapeTile(640,64,0); palColor(5,1,C(31,31,31)); palColor(5,2,C(31,24,24)); palColor(5,3,C(28,10,10));
    sfx(0xF700,0x33);
}
static void enterUnlock(void){
    state=ST_UNLOCK; stateT=0; unlocked=challenger-NBASE+1; wins=0; save(); cls(); musicStop();
    REG(0x00)=0x1000|0x40|0x100|0x400; REG(0x18)=0; REG(0x1A)=0; backdrop(0);
    loadPortrait(0,challenger,1,0,0); sfx(0xF700,0x21);
}
// grosses Sprite (2x) mit Affin-Modus
static void bigObj(int cx,int cy,int tile,int bank){
    if(nobj>=128) return;
    oam[nobj].a0=((cy-64)&255)|0x300; oam[nobj].a1=((cx-64)&511)|(3<<14); oam[nobj].a2=tile|(bank<<12); nobj++;
    oam[0].pad=0x80; oam[1].pad=0; oam[2].pad=0; oam[3].pad=0x80;
}
static void startMatch(void){
    sudden=0; musicPos=0; if(stagePick==4) stg=rnd(NSTAGES); else stg=stagePick; startFight();
}

// ================= Ablauf: VS-Bildschirm, Abenteuer, Ergebnis =================
static void backdrop2(void){ vu16* bp=(vu16*)PAL; for(int i=0;i<11;i++){ int v=6+(i<6?i:10-i)*3; bp[193+i]=i<6?C(v+4,1,2):C(1,3,v+2); } bp[0]=bp[193]; }
static void bigFlip(int cx,int cy,int tile,int bank,int group){
    if(nobj>=128) return;
    oam[nobj].a0=((cy-64)&255)|0x300; oam[nobj].a1=((cx-64)&511)|(3<<14)|(group<<9); oam[nobj].a2=tile|(bank<<12); nobj++;
    oam[group*4].pad=group?0xFF80:0x80; oam[group*4+1].pad=0; oam[group*4+2].pad=0; oam[group*4+3].pad=0x80;
}
static void enterVS(void){
    state=ST_VS; stateT=0; musicStop(); REG(0x00)=0x80; cls(); backdrop2(); REG(0x18)=0; REG(0x1A)=0;
    stg=stagePick==4?rnd(NSTAGES):stagePick; nextStg=stg;
    int bossNow=adv && advStep==3;
    loadPortrait(0,sel[0],0,0,col[0]);
    if(bossNow){ B.id=bossId; B.frame=-1; bossPal(0); bossFrame(0); }
    else loadPortrait(1,sel[1],0,0,col[1]);
    REG(0x00)=0x1000|0x40|0x100|0x400; thud(0x0017,0x480);
}
static void drawVS(void){
    int slide=stateT<20?(20-stateT)*9:0, bossNow=adv&&advStep==3;
    cls();
    if(adv){ if(bossNow) ctext(1,"BOSSKAMPF!",(stateT&8)?RED:YELLOW); else { ctext(1,"ABENTEUER",YELLOW); text(19,2,"KAMPF",WHITE); small(25,2,advStep+1,WHITE); } }
    ctext(9,"VS",(stateT&8)?YELLOW:WHITE);
    portrait(-4-slide,10,0,0);
    if(bossNow){ for(int q=0;q<4;q++) obj(112+slide+(1-(q&1))*64,16+(q>>1)*64,3,512+q*64,1,1,0); }
    else portrait(116+slide,10,1,1);
    text(1,17,F[sel[0]].name,YELLOW);
    const char* n=bossNow?BNAME[bossId]:F[sel[1]].name; int l=0; while(n[l])l++; text(29-l,17,n,RED);
}
static void setupFight(void){
    stg=nextStg; sudden=0; musicStop(); musicPos=0;
    if(adv){ static const uint8_t N[6]={0,1,2,3,5,6}; snd=(advStep==3)?(rnd(2)?4:7):N[rnd(6)]; }
    int keep=mode; if(gameMode!=1) mode=0;
    int bossNow=adv&&advStep==3;
    startFight(); mode=keep;
    if(gameMode!=1){ fightMode=0; } else fightMode=mode;
    if(adv && !bossNow){ P[0].stocks=P[1].stocks=2; }
    if(bossNow){ startBoss(bossId); P[1].dead=1; P[0].x=FX(PLAT_L+50); bossFrame(0); }
    if(gameMode==2){ P[0].meter=MFULL; }
}
static void advOpponent(void){ int c; do c=rnd(NCHARS); while(c==sel[0]||c==sel[1]); sel[1]=c; stagePick=rnd(NSTAGES); }
static void startAdventure(void){ adv=1; advStep=0; bossId=rnd(9); sel[1]=sel[0]; advOpponent(); enterVS(); }

// ---------- Kaempfer-Auswahl und Galerie (nach dem Entwurf) ----------
#define COLS 7
#define SLOTS 35
#define UI (char_data+CHAR_BYTES)
#define U_BASE 384
#define U_TILE 77184
#define U_NAME 94608
#define U_CUR 123728
#define U_GPAL 124752
#define U_GBASE 125136
#define U_GSM 163536
#define U_GBIG 177792
static int opt, optRow, gal;
static void fbSet(int x,int y,int c){
    if((unsigned)x>=240||(unsigned)y>=160) return;
    int o=((y>>3)*30+(x>>3))*64+(y&7)*8+(x&7); vu16* p=(vu16*)(VRAM+(o&~1));
    *p=(o&1)?((*p&0x00FF)|(c<<8)):((*p&0xFF00)|c);
}
static void fbRect(int x,int y,int w,int h,int c){ for(int j=0;j<h;j++) for(int i=0;i<w;i++) fbSet(x+i,y+j,c); }
static void fbImg(int x,int y,const uint8_t* s,int w,int h){ for(int j=0;j<h;j++) for(int i=0;i<w;i++) fbSet(x+i,y+j,s[j*w+i]); }
// '[' = Ae, ']' = Ue
static const char SG[]="ABCDEFGHIKLMNOPRSTUVWZ0123456789:>-./+";
static const u16 SF[]={0x2BED,0x6BAE,0x3923,0x6B6E,0x79A7,0x79A4,0x396B,0x5BED,0x7497,0x5BAD,0x4927,0x5FED,0x6B6D,0x2B6A,0x6BA4,0x6BAD,0x388E,0x7492,0x5B6F,0x5B6A,0x5BFD,0x72A7,
    0x7B6F,0x2C97,0x62A7,0x628E,0x5BC9,0x79CF,0x39EF,0x72A4,0x7BEF,0x7BCE,0x0410,0x4454,0x01C0,0x0002,0x12A4,0x05D0};
static void fbText(int x,int y,const char* s,int c,int sc){
    for(;*s;s++,x+=4*sc){ char ch=*s; int um=0; if(ch=='['){ch='A';um=1;} if(ch==']'){ch='U';um=1;}
        for(int g=0;SG[g];g++) if(SG[g]==ch){ for(int i=um?3:0;i<15;i++) if((SF[g]>>(14-i))&1) fbRect(x+(i%3)*sc,y+(i/3)*sc,sc,sc,c); break; }
        if(um){ fbRect(x,y-sc+1,sc,sc,c); fbRect(x+2*sc,y-sc+1,sc,sc,c); } }
}
static void fbNum(int x,int y,int v,int c){ char b[3]={'0'+v/10,'0'+v%10,0}; fbText(x,y,b,c,1); }
static int slen(const char* s){ int n=0; while(s[n]) n++; return n; }
enum { U_WHITE=1,U_DARK,U_YELLOW,U_RED,U_GREEN,U_PANEL,U_GRID,U_CYAN,U_ORANGE,U_DGREEN,U_DRED,U_GREY };
static int slotX(int i){ return 7+(i%COLS)*23; }
static int slotY(int i){ return 18+(i/COLS)*24; }
static void drawHeads(void){ for(int i=0;i<SLOTS;i++) fbImg(slotX(i),slotY(i),UI+U_TILE+(isOpen(i)?i:NCHARS)*484,22,22); }
static void restore(const uint8_t* b,int x0,int y0,int x1,int y1){
    for(int y=y0;y<y1;y++) for(int x=x0&~1;x<x1;x+=2){ int o=((y>>3)*30+(x>>3))*64+(y&7)*8+(x&7); *(vu16*)(VRAM+o)=b[o]|(b[o+1]<<8); }
}
static void drawPanel(void){
    restore(UI+U_BASE+pick*38400,170,16,240,146);
    int c=sel[pick];
    if(!isOpen(c)){ fbText(189,91,"GESPERRT",U_RED,1); fbText(183,112,"BESIEGE DEN",U_WHITE,1); fbText(177,121,"HERAUSFORDERER",U_WHITE,1); return; }
    loadFrame(pick,c,0); loadPal(pick,c);
    { char f[8]="FARBE 1"; f[6]='1'+col[pick]; fbText(209,20,f,U_WHITE,1); }
    fbImg(173,87,UI+U_NAME+c*832,64,13);
    static const char* L[4]={"ANGRIFF","REICHWEITE","TEMPO","SPRUNG"}; static const int BC[4]={U_RED,U_GREEN,U_YELLOW,U_CYAN};
    const int* st=F[c].st;
    for(int i=0;i<4;i++){ int y=104+i*7; fbText(191,y,L[i],U_WHITE,1); fbRect(191,y+5,38,1,U_DARK); fbRect(191,y+5,st[i],1,BC[i]); fbNum(230,y,st[i],BC[i]); }
    int cx=181, cy=117, R=8;                   // Netzdiagramm
    int up=st[0]*R/38, ri=st[1]*R/38, dn=st[2]*R/38, le=st[3]*R/38;
    for(int dy=-R;dy<=R;dy++) for(int dx=-R;dx<=R;dx++){
        int a=iabs(dx),b=iabs(dy), rx=dx>0?ri:le, ry=dy>0?dn:up;
        if(a+b==R||a+b==R/2||((!a||!b)&&a+b<R)) fbSet(cx+dx,cy+dy,U_GRID);
        if(rx&&ry&&a*ry+b*rx<=rx*ry) fbSet(cx+dx,cy+dy,(a*ry+b*rx>rx*ry-rx)?U_GREEN:U_DGREEN); }
    fbText(172,133,"+",U_GREEN,1); fbText(175,133,F[c].plus,U_GREEN,1);
    fbText(172,139,"-",U_RED,1); fbText(175,139,F[c].minus,U_RED,1);
}
static void drawOptions(void){
    fbRect(28,44,184,76,U_ORANGE); fbRect(30,46,180,72,U_PANEL);
    fbText(92,50,"OPTIONEN",U_YELLOW,2);
    static const char* L[3]={"REGELN","CPU","FIGUREN"};
    const char* v[3]={MODEN[mode],STUFEN[level],bigger?"GROSS":"NORMAL"};
    for(int i=0;i<3;i++){ int y=66+i*13; if(optRow==i) fbText(38,y,">",U_RED,2); fbText(50,y,L[i],U_WHITE,2); fbText(126,y,v[i],optRow==i?U_YELLOW:U_GREY,2); }
    fbText(70,108,"B: SCHLIESSEN",U_GREY,1);
}
static void showSelect(void){
    const u32* s=(const u32*)(UI+U_BASE+pick*38400); vu32* d=(vu32*)VRAM; for(int i=0;i<9600;i++) d[i]=s[i];
    drawHeads(); if(pick) loadFrame(0,sel[0],0); drawPanel(); if(opt) drawOptions();
}
static void cursorTiles(void){            // Rahmen mit P1 (Kacheln 400) und CPU (416)
    copy32(400,(const unsigned int*)(UI+U_CUR),256);
}
static void drawSelect(void){
    if(opt) return;
    for(int k=pick;k>=0;k--){ int blink=(stateT&8)&&k==pick;
        palColor(6+k,1,k?C(6,16,31):C(31,8,3)); palColor(6+k,2,blink?C(31,31,8):(k?C(14,24,31):C(31,19,4))); palColor(6+k,3,C(31,31,31));
        obj(slotX(sel[k])-4,slotY(sel[k])-6,2,400+k*16,6+k,0,0); }
    if(isOpen(sel[pick])) charObj(173,21,pick,0);
}
static void enterSelect(void){
    state=ST_SELECT; pick=0; opt=0; REG(0x00)=0x80;
    if(!isOpen(sel[0])) sel[0]=0;
    const u16* up=(const u16*)UI; vu16* bp=(vu16*)PAL; for(int i=0;i<192;i++) bp[i]=up[i];
    vu16* map=(vu16*)(VRAM+0xE000); for(int i=0;i<2048;i++) map[i]=0;
    for(int y=0;y<20;y++) for(int x=0;x<30;x++) map[y*32+x]=y*30+x;
    cursorTiles(); cls(); REG(0x14)=0; REG(0x16)=0; showSelect(); REG(0x00)=0x1000|0x40|0x200;
}
static void selectStep(int down){
    if(opt){
        int ch=0;
        if(down&K_UP){ optRow=(optRow+2)%3; ch=1; } if(down&K_DOWN){ optRow=(optRow+1)%3; ch=1; }
        if(down&(K_LEFT|K_RIGHT|K_A)){ int s=(down&K_LEFT)?-1:1; if(optRow==0) mode^=1; else if(optRow==1) level=(level+s+3)%3; else bigger^=1; ch=1; }
        if(down&(K_B|K_START)){ opt=0; showSelect(); } else if(ch) showSelect();
        return;
    }
    if(down&K_START){ opt=1; optRow=0; drawOptions(); return; }
    int s=sel[pick], old=s;
    if(down&K_LEFT) s=(s%COLS==0)?s+COLS-1:s-1; if(down&K_RIGHT) s=(s%COLS==COLS-1)?s-COLS+1:s+1;
    if(down&K_UP) s=(s+SLOTS-COLS)%SLOTS; if(down&K_DOWN) s=(s+COLS)%SLOTS;
    if(s!=old){ sel[pick]=s; sfx(0x3100,0x14); drawPanel(); }
    if((down&(K_L|K_R)) && isOpen(sel[pick])){ col[pick]=(col[pick]+((down&K_R)?1:4))%5; sfx(0x4100,0x20); drawPanel(); }
    if((down&K_SEL) && !cheat && ++selPresses>=3){ cheat=1; sfx(0xF700,0x22); showSelect(); }
    if(down&K_B){ if(pick){ pick=0; showSelect(); } else { state=ST_MENU; showMenu(); return; } }
    if((down&K_A) && isOpen(sel[pick])){
        if(gameMode==0){ startAdventure(); return; }
        if(!pick){ pick=1; sel[1]=randomOpen(); col[1]=(sel[1]==sel[0])?(col[0]+1)%5:0; showSelect(); }
        else { if(sel[1]==sel[0] && col[1]==col[0]) col[1]=(col[0]+1)%5; stagePick=stg; enterStage(); return; }
    }
    drawSelect();
}
// ---------- Galerie ----------
#define NTROPHY (NCHARS+NBOSS)
static int hasTrophy(int i){ return (troph[i>>3]>>(i&7))&1; }
static const char* trophyName(int i){ return i<NCHARS?F[i].name:BNAME[i-NCHARS]; }
static void galItem(int i,int on){
    int x=4+(i%8)*20, y=20+(i/8)*20;
    restore(UI+U_GBASE,x,y,x+20,y+20);
    if(hasTrophy(i)) fbImg(x+1,y+1,UI+U_GSM+i*324,18,18); else { fbRect(x+8,y+5,5,2,U_GRID); fbRect(x+12,y+7,2,3,U_GRID); fbRect(x+9,y+10,4,2,U_GRID); fbRect(x+9,y+12,2,2,U_GRID); fbRect(x+9,y+15,2,2,U_GRID); }
    if(on){ fbRect(x,y,20,1,U_ORANGE); fbRect(x,y+19,20,1,U_ORANGE); fbRect(x,y,1,20,U_ORANGE); fbRect(x+19,y,1,20,U_ORANGE); }
}
static void galPanel(void){
    restore(UI+U_GBASE,166,16,240,146);
    int have=hasTrophy(gal), n=0; for(int i=0;i<NTROPHY;i++) n+=hasTrophy(i);
    if(have){ fbImg(170,34,UI+U_GBIG+gal*4096,64,64); const char* t=trophyName(gal); fbText(202-slen(t)*4+1,106,t,U_YELLOW,2); }
    else { fbRect(170,34,64,64,U_DARK); fbText(196,58,"-",U_GREY,4); fbText(181,108,"GESPERRT",U_RED,1); }
    fbText(178,124,"GESAMMELT",U_GREY,1); char b[6]={'0'+n/10,'0'+n%10,'/','4','4',0}; fbText(192,133,b,U_WHITE,1);
}
static void enterGallery(void){
    state=ST_GALLERY; gal=0; REG(0x00)=0x80;
    const u16* up=(const u16*)(UI+U_GPAL); vu16* bp=(vu16*)PAL; for(int i=0;i<192;i++) bp[i]=up[i];
    vu16* map=(vu16*)(VRAM+0xE000); for(int i=0;i<2048;i++) map[i]=0;
    for(int y=0;y<20;y++) for(int x=0;x<30;x++) map[y*32+x]=y*30+x;
    const u32* s=(const u32*)(UI+U_GBASE); vu32* d=(vu32*)VRAM; for(int i=0;i<9600;i++) d[i]=s[i];
    cls(); REG(0x14)=0; REG(0x16)=0; for(int i=0;i<NTROPHY;i++) galItem(i,i==0); galPanel(); REG(0x00)=0x1000|0x40|0x200;
}
static void galleryStep(int down){
    int s=gal;
    if(down&K_LEFT) s=(s+NTROPHY-1)%NTROPHY; if(down&K_RIGHT) s=(s+1)%NTROPHY;
    if(down&K_UP) s=(s>=8)?s-8:s; if(down&K_DOWN) s=(s+8<NTROPHY)?s+8:s;
    if(s!=gal){ galItem(gal,0); gal=s; galItem(gal,1); galPanel(); sfx(0x3100,0x14); }
    if(down&K_B){ state=ST_MENU; showMenu(); }
}

static void frame(int held,int down){
    stateT++;
    if(state==ST_MENU){
        if(down&K_UP){ cursor=(cursor+6)%7; showMenu(); }
        if(down&K_DOWN){ cursor=(cursor+1)%7; showMenu(); }
        if(down&(K_LEFT|K_RIGHT|K_A)){
            int s=(down&K_LEFT)?-1:1;
            if(cursor==4){ mode^=1; showMenu(); } else if(cursor==5){ level=(level+s+3)%3; showMenu(); }
            else if(cursor==6){ bigger^=1; showMenu(); }
            else if(cursor==3){ if(down&K_A){ enterGallery(); return; } }
            else if(down&K_A){ gameMode=cursor; enterSelect(); return; }
        }
        if((down&K_START) && cursor<3){ gameMode=cursor; enterSelect(); return; }
    } else if(state==ST_SELECT){
        selectStep(down);
    } else if(state==ST_GALLERY){
        galleryStep(down);
    } else if(state==ST_STAGE){
        static const signed char NX[4][5]={{4,0,4,2,1},{1,4,3,4,0},{2,3,0,1,0},{2,3,0,1,4}};  // links,rechts,hoch,runter
        int s=stagePick;
        if(down&K_LEFT) s=NX[0][s]; if(down&K_RIGHT) s=NX[1][s]; if(down&K_UP) s=NX[2][s]; if(down&K_DOWN) s=NX[3][s];
        if(s!=stagePick){ stagePick=s; sfx(0x3100,0x14); showStage(); }
        if(down&(K_L|K_R)){ musicStop(); snd=(snd+((down&K_R)?1:7))%8; musicPos=0; musicStart(); showStage(); }
        if(down&K_B){ musicStop(); enterSelect(); return; }
        if(down&(K_A|K_START)){ enterVS(); return; }
        drawStage();
    } else if(state==ST_CHALLENGER){
        portrait(108,16,0,0); bigObj(172,84,640,5);
        ctext(1,"EIN NEUER HERAUSFORDERER!",(stateT&16)?YELLOW:WHITE);
        if(stateT>60){ ctext(18,"A: KAMPF ANNEHMEN",WHITE);
            if(down&(K_A|K_START)){ challenge=1; keepLevel=level; keepSel=sel[1]; level=1; sel[1]=challenger; stagePick=4; adv=0; gameMode=1; enterVS(); return; } }
    } else if(state==ST_UNLOCK){
        portrait(56,14,0,0);
        ctext(1,F[challenger].name,YELLOW); ctext(17,"WURDE FREIGESCHALTET!",(stateT&16)?YELLOW:WHITE);
        if(stateT>90 && (down&(K_A|K_START))){ state=ST_MENU; showMenu(); }
    } else if(state==ST_VS){
        drawVS();
        if(stateT>170 || (stateT>30 && (down&(K_A|K_START)))){ setupFight(); return; }
    } else if(state==ST_ADVEND){
        portrait(56,14,0,0);
        ctext(1,"ABENTEUER GESCHAFFT!",(stateT&16)?YELLOW:WHITE); ctext(3,F[sel[0]].name,WHITE); if(newTroph) ctext(19,"NEUE TROPHAEEN IN DER GALERIE!",YELLOW);
        if(stateT>90){ ctext(17,"A DRUECKEN",WHITE); if(down&(K_A|K_START)){ adv=0;
            if(!cheat && level>=1 && nextLocked()>=0){ enterChallenger(); return; }
            state=ST_MENU; showMenu(); } }
    } else if(state==ST_FIGHT){
        if(down&K_START){ paused^=1; if(paused) musicStop(); else musicStart(); }
        if(paused){
            if(down&K_SEL){ if(challenge){ challenge=0; level=keepLevel; sel[1]=keepSel; } state=ST_MENU; showMenu(); return; }
            ctext(8,"PAUSE",YELLOW); ctext(10,"SELECT: MENUE",WHITE);
            if(gameMode==2){ static const char* D[3]={"STEHT","SPRINGT","KAEMPFT"}; if(down&K_R) dummy=(dummy+1)%3; text(7,12,"R: GEGNER",WHITE); text(17,12,"       ",WHITE); text(17,12,D[dummy],YELLOW); if(down&K_L) trainFin^=1; text(7,14,"L: FINALE",WHITE); text(17,14,trainFin?"AN ":"AUS",YELLOW); }
            drawFight(); return;
        }
        if(hitstop) hitstop--;
        else {
            int ch=0,cd=0;
            if(!B.on && (gameMode!=2 || dummy==2)) cpu(1,&ch,&cd);
            if(gameMode==2 && dummy==1 && (stateT%50)==0) ch=cd=K_UP;
            update(0,held,down); if(!B.on) update(1,ch,cd); updateShots(); updateFinale(); updateBoss();
            if(gameMode==2){ P[0].meter=trainFin?MFULL:0; if(P[0].stocks<3) P[0].stocks=3; if(P[1].stocks<3) P[1].stocks=3; }
            if(fightMode==1 && !sudden && timeLeft>0) timeLeft--;
        }
        hud(); drawFight();
        int end=0;
        if(B.on){ if(P[0].stocks<=0){ winner=1; end=1; } else if(B.hp<=0 && !B.dead){ newTroph=0; if(!cheat){ giveTrophy(sel[0]); giveTrophy(NCHARS+B.id); saveTroph(); } musicStop(); B.on=0; state=ST_ADVEND; stateT=0; cls(); nobj=0; REG(0x00)=0x1000|0x40|0x100|0x400; REG(0x18)=0; REG(0x1A)=0; backdrop(0); loadPortrait(0,sel[0],1,0,col[0]); thud(0x0017,0x600); return; } }
        else if(fightMode==0||sudden){ for(int i=0;i<2;i++) if(P[i].stocks<=0){ winner=i^1; end=1; } }
        else if(timeLeft<=0){
            if(P[0].score==P[1].score){ sudden=1; startFight(); return; }
            winner=P[1].score>P[0].score; end=1;
        }
        if(end){
            state=ST_RESULT; stateT=0; cls(); nobj=0; musicStop(); REG(0x00)=0x1000|0x40|0x100|0x400; REG(0x18)=0; REG(0x1A)=0;
            if(B.on){ B.on=0; winner=1; loadPortrait(0,sel[0],0,0,col[0]); }
            else loadPortrait(0,P[winner].c,1,0,col[winner]);
        }
    } else {
        portrait(56,10,0,0);
        if(adv){
            ctext(1,winner?"VERLOREN!":"SIEG!",winner?RED:YELLOW);
            if(stateT>50){ if(winner){ ctext(16,"A: NOCHMAL",WHITE); ctext(18,"B: MENUE",WHITE); if(down&K_B){ state=ST_MENU; showMenu(); } else if(down&K_A) enterVS(); }
                else { ctext(16,"A: WEITER",WHITE); if(down&(K_A|K_START)){ advStep++; if(advStep<3) advOpponent(); else stagePick=rnd(NSTAGES); enterVS(); } } }
        } else {
        ctext(0,winner?"CPU GEWINNT!":"DU GEWINNST!",winner?RED:YELLOW);
        ctext(2,F[P[winner].c].name,WHITE);
        if(stateT>60){ ctext(18,"A DRUECKEN",WHITE); if(down&(K_A|K_START)){
            if(challenge){ challenge=0; level=keepLevel; sel[1]=keepSel;
                if(!winner){ enterUnlock(); return; }
                wins=2; save(); }
            else if(!winner && !cheat && level>=1 && nextLocked()>=0){ if(wins<3) wins++; save(); if(wins>=3){ enterChallenger(); return; } }
            state=ST_MENU; showMenu(); } }
        }
    }
}

static void init(void){
    REG(0x00)=0x80; REG(0x204)=0x4317;          // schnellerer ROM-Zugriff
    static const u16 tc[3]={C(31,31,31),C(31,27,4),C(31,8,6)};
    vu16* bp=(vu16*)PAL; for(int i=0;i<3;i++){ bp[(13+i)*16+1]=tc[i]; bp[(13+i)*16+2]=C(1,1,3); }
    makeFont();
    vu32* t=(vu32*)(VRAM+0xC000+128*32);        // Himmel-Kacheln 128..
    for(int b=0;b<11;b++) for(int star=0;star<2;star++) for(int y=0;y<8;y++){ u32 v=0;
        for(int x=0;x<8;x++){ int c=b+1; if(y>5 && b<10 && ((x+y)&1)) c=b+2; if(star && x==3 && y==2) c=12; v|=(u32)c<<(4*x); }
        t[(b*2+star)*8+y]=v; }
    vu16* sky=(vu16*)(VRAM+0xF800);
    for(int y=0;y<32;y++) for(int x=0;x<32;x++){ int b=y*11/23; if(b>10)b=10; sky[y*32+x]=(128+b*2+(b<5 && (x*7+y*13)%23==0))|(12<<12); }
    REG(0x08)=(3<<2)|(30<<8)|0;                 // BG0 Text
    REG(0x0A)=0x80|(28<<8)|0x4000|2;            // BG1 Buehne 512x256
    REG(0x0C)=(3<<2)|(31<<8)|3;                 // BG2 Himmel
    REG(0x50)=0x2600; REG(0x52)=0x0A09;         // durchsichtiger Schild
    REG(0x84)=0x80; REG(0x80)=0x9977; REG(0x82)=2;
    loadSave(); loadStage(); state=ST_MENU; showMenu(); flushOAM();
}

#ifndef HOST
int main(void){
    init();
    int prev=0;
    while(1){
        while(REG(0x06)>=160); while(REG(0x06)<160);
        flushOAM(); musicTick();
        int held=~REG(0x130)&0x3FF, down=held&~prev; prev=held;
        rnd_s+=held;
        frame(held,down);
    }
}
#endif
