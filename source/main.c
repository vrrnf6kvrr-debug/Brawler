#include <gba.h>
#include "sprites.h"
#include "levels.h"
#include "wolf_art.h"

#define SCREEN_W 240
#define SCREEN_H 160
#define NUM_CHARS 10
#define MAX_HP 100
#define MAX_SPECIAL 100
#define SPECIAL_COST 35

#define POSE_IDLE     0
#define POSE_RUN      1
#define POSE_JUMP     2
#define POSE_CROUCH   3
#define POSE_PUNCH    4
#define POSE_KICK     5
#define POSE_ROLL     6
#define POSE_SPECIAL  7
#define POSE_HURT     8
#define POSE_WIN      9

typedef enum { STATE_MENU, STATE_SELECT, STATE_FIGHT, STATE_RESULT } GameState;

typedef struct {
    const char* name;
    u16 projColor;
    int speed;
    int jump;
} Character;

static const Character chars[NUM_CHARS] = {
    {"Frank",  RGB5(10, 31, 10), 2, 9},
    {"Cyborg", RGB5(31, 26, 4),  3, 10},
    {"Wolf",   RGB5(12, 28, 31), 4, 10},
    {"Drac",   RGB5(31, 4, 6),   3, 11},
    {"Hero",   RGB5(31, 28, 4),  3, 10},
    {"Zorg",   RGB5(8, 31, 8),   3, 10},
    {"Ryu",    RGB5(8, 24, 31),  3, 10},
    {"Ork",    RGB5(26, 20, 8),  2, 9},
    {"Mage",   RGB5(24, 10, 31), 2, 10},
    {"Knight", RGB5(31, 22, 6),  2, 9},
};

typedef struct {
    int active;
    int x, y, vx;
    u16 color;
    int owner;
} Projectile;

static Projectile projs[6];

typedef struct {
    int charIdx;
    int x, y, w, h;
    int vx, vy;
    int onGround;
    int jumpsLeft;
    int isCrouching;
    int facing;
    int hp;
    int special;
    int specialRegenTick;
    int attackTimer;
    int attackType;
    int comboStep;
    int specialTimer;
    int grabTimer;
    int grabbedTimer;
    int invuln;
    int isCPU;
    int isDummy;
    int aiTimer;
    int animTick;
    u16 projColor;
    int speed, jump;
} Player;

static Player p1, p2;
static int selectedChar[2] = {0, 1};
static int menuOption = 0;
static int isTrainingMode = 0;
static GameState state = STATE_MENU;
static u32 frameCounter = 0;
static int roundTimer = 99;
static int timerTick = 0;

EWRAM_BSS static u16 bgBuffer[SCREEN_W * SCREEN_H];

// ---------- Kleiner 5x5 Pixel-Font (A-Z und 0-9) ----------
static const u8 font5x5[26][5] = {
    {0x0E,0x11,0x1F,0x11,0x11}, // A
    {0x1E,0x11,0x1E,0x11,0x1E}, // B
    {0x0F,0x10,0x10,0x10,0x0F}, // C
    {0x1E,0x11,0x11,0x11,0x1E}, // D
    {0x1F,0x10,0x1E,0x10,0x1F}, // E
    {0x1F,0x10,0x1E,0x10,0x10}, // F
    {0x0F,0x10,0x13,0x11,0x0F}, // G
    {0x11,0x11,0x1F,0x11,0x11}, // H
    {0x0E,0x04,0x04,0x04,0x0E}, // I
    {0x01,0x01,0x01,0x11,0x0E}, // J
    {0x11,0x12,0x1C,0x12,0x11}, // K
    {0x10,0x10,0x10,0x10,0x1F}, // L
    {0x11,0x1B,0x15,0x11,0x11}, // M
    {0x11,0x19,0x15,0x13,0x11}, // N
    {0x0E,0x11,0x11,0x11,0x0E}, // O
    {0x1E,0x11,0x1E,0x10,0x10}, // P
    {0x0E,0x11,0x15,0x12,0x0D}, // Q
    {0x1E,0x11,0x1E,0x12,0x11}, // R
    {0x0F,0x10,0x0E,0x01,0x1E}, // S
    {0x1F,0x04,0x04,0x04,0x04}, // T
    {0x11,0x11,0x11,0x11,0x0E}, // U
    {0x11,0x11,0x11,0x0A,0x04}, // V
    {0x11,0x11,0x15,0x1B,0x11}, // W
    {0x11,0x0A,0x04,0x0A,0x11}, // X
    {0x11,0x0A,0x04,0x04,0x04}, // Y
    {0x1F,0x02,0x04,0x08,0x1F}  // Z
};

static const u8 digits5x5[10][5] = {
    {0x0E,0x11,0x11,0x11,0x0E}, // 0
    {0x04,0x0C,0x04,0x04,0x0E}, // 1
    {0x1E,0x01,0x0E,0x10,0x1F}, // 2
    {0x1E,0x01,0x0E,0x01,0x1E}, // 3
    {0x11,0x11,0x1F,0x01,0x01}, // 4
    {0x1F,0x10,0x1E,0x01,0x1E}, // 5
    {0x0F,0x10,0x1E,0x11,0x0E}, // 6
    {0x1F,0x01,0x02,0x04,0x04}, // 7
    {0x0E,0x11,0x0E,0x11,0x0E}, // 8
    {0x0E,0x11,0x0F,0x01,0x1E}  // 9
};

static inline void drawRectMode3(u16* dstBuf, int x, int y, int w, int h, u16 color) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SCREEN_W) w = SCREEN_W - x;
    if (y + h > SCREEN_H) h = SCREEN_H - y;
    if (w <= 0 || h <= 0) return;

    for (int row = 0; row < h; row++) {
        u16* dst = dstBuf + (y + row) * SCREEN_W + x;
        for (int col = 0; col < w; col++) dst[col] = color;
    }
}

static void drawText(u16* dstBuf, int x, int y, const char* str, int scale, u16 color) {
    int cx = x;
    while (*str) {
        char c = *str++;
        if (c >= 'a' && c <= 'z') c -= 32;
        if (c >= 'A' && c <= 'Z') {
            int idx = c - 'A';
            for (int r = 0; r < 5; r++) {
                u8 rowBits = font5x5[idx][r];
                for (int col = 0; col < 5; col++) {
                    if (rowBits & (1 << (4 - col))) {
                        drawRectMode3(dstBuf, cx + col * scale, y + r * scale, scale, scale, color);
                    }
                }
            }
        } else if (c >= '0' && c <= '9') {
            int idx = c - '0';
            for (int r = 0; r < 5; r++) {
                u8 rowBits = digits5x5[idx][r];
                for (int col = 0; col < 5; col++) {
                    if (rowBits & (1 << (4 - col))) {
                        drawRectMode3(dstBuf, cx + col * scale, y + r * scale, scale, scale, color);
                    }
                }
            }
        }
        cx += 6 * scale;
    }
}

static inline u16 getCharSpritePixel(int charIdx, int pose, int col, int row) {
    if (charIdx == 2) {
        return wolfColor(wolfArt[pose][row][col]);
    }
    return allSprites[charIdx][pose][row * SPR_W + col];
}

static void drawSprite32(u16* dstBuf, int charIdx, int pose, int x, int y, int facing) {
    for (int row = 0; row < SPR_H; row++) {
        int dy = y + row;
        if (dy < 0 || dy >= SCREEN_H) continue;

        for (int col = 0; col < SPR_W; col++) {
            int dx = x + col;
            if (dx < 0 || dx >= SCREEN_W) continue;

            int srcCol = (facing == 1) ? col : (SPR_W - 1 - col);
            u16 pixel = getCharSpritePixel(charIdx, pose, srcCol, row);
            if (pixel != 0x0000) {
                dstBuf[dy * SCREEN_W + dx] = pixel;
            }
        }
    }
}

// Zeichnet das 16x16 Charakter-Porträt (Kopf-Ausschnitt) für das HUD
static void drawPortrait16(u16* dstBuf, int charIdx, int x, int y, int facing) {
    drawRectMode3(dstBuf, x - 2, y - 2, 20, 20, RGB5(28, 28, 30));
    drawRectMode3(dstBuf, x - 1, y - 1, 18, 18, RGB5(3, 4, 8));
    drawRectMode3(dstBuf, x, y, 16, 16, RGB5(8, 12, 20));

    for (int row = 0; row < 16; row++) {
        int srcY = 2 + row; // Fokus auf Kopf & Schultern
        for (int col = 0; col < 16; col++) {
            int rawX = 8 + col;
            int srcX = (facing == 1) ? rawX : (SPR_W - 1 - rawX);
            u16 px = getCharSpritePixel(charIdx, POSE_IDLE, srcX, srcY);
            if (px != 0x0000) {
                dstBuf[(y + row) * SCREEN_W + (x + col)] = px;
            }
        }
    }
}

static int overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

static void initPlayers(void) {
    const Character* c1 = &chars[selectedChar[0]];
    const Character* c2 = &chars[selectedChar[1]];

    p1 = (Player){selectedChar[0], 45, 114, 22, 28, 0, 0, 0, 2, 0, 1,
                  MAX_HP, MAX_SPECIAL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                  c1->projColor, c1->speed, c1->jump};

    p2 = (Player){selectedChar[1], 170, 114, 22, 28, 0, 0, 0, 2, 0, -1,
                  MAX_HP, MAX_SPECIAL, 0, 0, 0, 0, 0, 0, 0,
                  isTrainingMode ? 0 : 1, isTrainingMode ? 1 : 0, 0, 0,
                  c2->projColor, c2->speed, c2->jump};

    roundTimer = 99;
    timerTick = 0;
    for (int i = 0; i < 6; i++) projs[i].active = 0;
}

static void spawnProjectile(Player* p, int owner) {
    for (int i = 0; i < 6; i++) {
        if (!projs[i].active) {
            projs[i].active = 1;
            projs[i].x = p->facing == 1 ? p->x + p->w + 2 : p->x - 10;
            projs[i].y = p->y + 12;
            projs[i].vx = p->facing * 5;
            projs[i].color = p->projColor;
            projs[i].owner = owner;
            break;
        }
    }
}

static void applyDamage(Player* target, int dmg) {
    if (target->isDummy) {
        target->hp = MAX_HP;
        return;
    }
    target->hp -= dmg;
    if (target->hp < 0) target->hp = 0;
}

static void gainSpecial(Player* p, int amount) {
    p->special += amount;
    if (p->special > MAX_SPECIAL) p->special = MAX_SPECIAL;
}

static void updatePlayer(Player* p, Player* other, int id, u16 held, u16 down) {
    int left = 0, right = 0, crouch = 0, jump = 0, attack = 0, special = 0, grab = 0;

    // Spezialleiste lädt sich langsam automatisch wieder auf (+1 alle 4 Frames -> voll in ~6,5 Sek.)
    if (p->special < MAX_SPECIAL) {
        p->specialRegenTick++;
        if (p->specialRegenTick >= 4) {
            p->specialRegenTick = 0;
            p->special++;
        }
    }

    if (p->grabbedTimer > 0) {
        p->grabbedTimer--;
    } else if (p->isDummy) {
        p->facing = (other->x < p->x) ? -1 : 1;
    } else if (!p->isCPU) {
        left    = (held & KEY_LEFT);
        right   = (held & KEY_RIGHT);
        crouch  = (held & KEY_DOWN);
        jump    = (down & KEY_UP);
        attack  = (down & KEY_A);
        special = (down & KEY_B);
        grab    = (down & KEY_L);
    } else {
        int dx = other->x - p->x;
        int dy = other->y - p->y;
        int distX = dx < 0 ? -dx : dx;
        int distY = dy < 0 ? -dy : dy;

        if (p->aiTimer > 0) p->aiTimer--;

        if (dx > 20) right = 1;
        else if (dx < -20) left = 1;

        if (dy < -24 && p->jumpsLeft > 0 && p->aiTimer == 0) {
            jump = 1;
            p->aiTimer = 22;
        }
        if (distX <= 26 && distY <= 20 && p->aiTimer == 0) {
            attack = 1;
            p->aiTimer = 18;
        } else if (distX > 70 && distY <= 18 && p->aiTimer == 0 &&
                   p->specialTimer == 0 && p->special >= SPECIAL_COST) {
            special = 1;
            p->aiTimer = 38;
        }
    }

    p->isCrouching = (crouch && p->onGround && p->grabbedTimer <= 0) ? 1 : 0;

    if (p->grabbedTimer <= 0) {
        p->vx = 0;
        if (left) {
            p->facing = -1;
if (!p->isCrouching) { p->vx = -p->speed; p->animTick++; }
}
if (right) {
p->facing = 1;
if (!p->isCrouching) { p->vx = p->speed; p->animTick++; }
}
// Sprung & Doppelsprung
if (jump && p->jumpsLeft > 0) {
p->vy = -p->jump;
p->onGround = 0;
p->isCrouching = 0;
p->jumpsLeft--;
}
// Taste A: Schlagen & Treten im Wechsel (10 HP Schaden + Bonus-Spezialenergie)
if (attack && !p->isCrouching && p->attackTimer <= 0) {
p->attackTimer = 12;
p->attackType = p->comboStep;
p->comboStep = 1 - p->comboStep;
int hx = p->facing == 1 ? p->x + p->w : p->x - 16;
if (p->invuln <= 0 && other->invuln <= 0 &&
overlap(hx, p->y + 2, 16, 22, other->x, other->y, other->w, other->h)) {
if (other->isCrouching) {
other->vx = p->facing * 2;
} else {
applyDamage(other, 10);
gainSpecial(p, 8);
other->invuln = 28;
other->vx = p->facing * 4;
other->vy = -3;
}
}
}
// Taste B: Spezialattacke (kostet 35 Spezialenergie)
if (special && !p->isCrouching && p->specialTimer <= 0 && p->special >= SPECIAL_COST) {
p->special -= SPECIAL_COST;
p->specialTimer = 26;
spawnProjectile(p, id);
}
// Taste L: Greifen & Werfen (14 HP Schaden, durchbricht Ducken)
if (grab && p->grabTimer <= 0) {
p->grabTimer = 22;
int gx = p->facing == 1 ? p->x + p->w - 2 : p->x - 16;
if (other->invuln <= 0 &&
overlap(gx, p->y, 18, 26, other->x, other->y, other->w, other->h)) {
other->isCrouching = 0;
other->x = p->facing == 1 ? p->x + p->w + 4 : p->x - other->w - 4;
other->y = p->y - 6;
other->vx = p->facing * 7;
other->vy = -6;
other->onGround = 0;
other->grabbedTimer = 14;
applyDamage(other, 14);
gainSpecial(p, 10);
other->invuln = 35;
}
}
}
p->vy += 1;
if (p->vy > 8) p->vy = 8;
p->x += p->vx;
if (p->x < 8) p->x = 8;
if (p->x + p->w > SCREEN_W - 8) p->x = SCREEN_W - 8 - p->w;
p->y += p->vy;
p->onGround = 0;
// Fester Wald-Steinboden bei Y = 142
if (p->y + p->h >= 142) {
p->y = 142 - p->h;
p->vy = 0;
p->onGround = 1;
p->jumpsLeft = 2;
}
if (p->attackTimer > 0) p->attackTimer--;
if (p->specialTimer > 0) p->specialTimer--;
if (p->grabTimer > 0) p->grabTimer--;
if (p->invuln > 0) p->invuln--;
}
static void updateProjectiles(void) {
for (int i = 0; i < 6; i++) {
if (!projs[i].active) continue;
projs[i].x += projs[i].vx;
if (projs[i].x < -12 || projs[i].x > SCREEN_W + 12) {
projs[i].active = 0;
continue;
}
Player* target = (projs[i].owner == 1) ? &p2 : &p1;
if (target->invuln <= 0 &&
overlap(projs[i].x, projs[i].y, 10, 6, target->x, target->y, target->w, target->h)) {
if (target->isCrouching) {
continue;
}
applyDamage(target, 16);
target->invuln = 28;
target->vy = -2;
projs[i].active = 0;
}
}
}
static int getPlayerPose(Player* p) {
if (p->grabbedTimer > 0 || p->invuln > 20) return POSE_HURT;
if (p->grabTimer > 8) return POSE_ROLL;
if (p->specialTimer > 14) return POSE_SPECIAL;
if (p->attackTimer > 0) return p->attackType ? POSE_KICK : POSE_PUNCH;
if (p->isCrouching) return POSE_CROUCH;
if (!p->onGround) return POSE_JUMP;
if (p->vx != 0) return ((p->animTick / 5) % 2) ? POSE_RUN : POSE_IDLE;
return POSE_IDLE;
}
static void drawPlayer(u16* dstBuf, Player* p) {
if (p->invuln > 0 && (p->invuln / 4) % 2 == 0) return;
int pose = getPlayerPose(p);
drawSprite32(dstBuf, p->charIdx, pose, p->x - 5, p->y - 4, p->facing);
if (p->isCrouching) {
drawRectMode3(dstBuf, p->x + 5, p->y - 4, 12, 2, RGB5(12, 26, 31));
}
}
// Zeichnet das komplette Arcade-HUD oben (Porträts, Lebensleisten, aufladbare Spezialleisten, Timer)
static void drawFightHUD(u16* vram) {
// 1. Porträts oben links (Spieler 1) und oben rechts (Spieler 2)
drawPortrait16(vram, p1.charIdx, 6, 5, 1);
drawPortrait16(vram, p2.charIdx, 218, 5, -1);
// 2. Timer-Box in der Mitte oben (X = 109..131, Y = 4..21)
drawRectMode3(vram, 108, 4, 24, 18, RGB5(28, 28, 30));
drawRectMode3(vram, 109, 5, 22, 16, RGB5(3, 4, 8));
char tStr[3];
tStr[0] = '0' + (roundTimer / 10);
tStr[1] = '0' + (roundTimer % 10);
tStr[2] = '\0';
drawText(vram, 115, 10, tStr, 1, RGB5(31, 26, 4));
// 3. Spieler 1 Lebensleiste (X = 27..105, Breite 78)
drawRectMode3(vram, 26, 5, 80, 9, RGB5(28, 28, 30));
drawRectMode3(vram, 27, 6, 78, 7, RGB5(4, 4, 6));
int hpW1 = (p1.hp * 78) / MAX_HP;
if (hpW1 > 0) {
u16 hpCol1 = (p1.hp > 50) ? RGB5(6, 29, 6) : (p1.hp > 25 ? RGB5(31, 22, 3) : RGB5(31, 5, 4));
drawRectMode3(vram, 27, 6, hpW1, 7, hpCol1);
}
// 4. Spieler 1 Spezialleiste darunter (blaue Leiste, lädt automatisch auf)
drawRectMode3(vram, 26, 15, 62, 6, RGB5(22, 24, 28));
drawRectMode3(vram, 27, 16, 60, 4, RGB5(3, 5, 10));
int spW1 = (p1.special * 60) / MAX_SPECIAL;
if (spW1 > 0) {
u16 spCol1 = (p1.special >= SPECIAL_COST) ? RGB5(8, 24, 31) : RGB5(4, 12, 22);
drawRectMode3(vram, 27, 16, spW1, 4, spCol1);
}
// 5. Spieler 2 Lebensleiste (X = 135..213, Breite 78, füllt von rechts nach links)
drawRectMode3(vram, 134, 5, 80, 9, RGB5(28, 28, 30));
drawRectMode3(vram, 135, 6, 78, 7, RGB5(4, 4, 6));
int hpW2 = (p2.hp * 78) / MAX_HP;
if (hpW2 > 0) {
u16 hpCol2 = (p2.hp > 50) ? RGB5(6, 29, 6) : (p2.hp > 25 ? RGB5(31, 22, 3) : RGB5(31, 5, 4));
drawRectMode3(vram, 135 + (78 - hpW2), 6, hpW2, 7, hpCol2);
}
// 6. Spieler 2 Spezialleiste darunter (rechtsbündig)
drawRectMode3(vram, 152, 15, 62, 6, RGB5(22, 24, 28));
drawRectMode3(vram, 153, 16, 60, 4, RGB5(3, 5, 10));
int spW2 = (p2.special * 60) / MAX_SPECIAL;
if (spW2 > 0) {
u16 spCol2 = (p2.special >= SPECIAL_COST) ? RGB5(8, 24, 31) : RGB5(4, 12, 22);
drawRectMode3(vram, 153 + (60 - spW2), 16, spW2, 4, spCol2);
}
if (isTrainingMode) {
drawText(vram, 72, 25, "TRAINING START ENDE", 1, RGB5(31, 31, 31));
}
}
static void drawMenu(u16* vram) {
drawRectMode3(vram, 0, 0, SCREEN_W, SCREEN_H, RGB5(2, 3, 6));
drawText(vram, 58, 16, "GBA BRAWLER", 2, RGB5(31, 26, 4));
drawSprite32(vram, 0, POSE_WIN, 35, 42, 1);
drawSprite32(vram, 2, POSE_WIN, 80, 42, 1);
drawSprite32(vram, 4, POSE_WIN, 125, 42, -1);
drawSprite32(vram, 9, POSE_WIN, 170, 42, -1);
u16 box1 = (menuOption == 0) ? RGB5(31, 26, 4) : RGB5(8, 10, 16);
u16 txt1 = (menuOption == 0) ? RGB5(2, 2, 4)   : RGB5(26, 26, 28);
drawRectMode3(vram, 42, 86, 156, 20, box1);
drawText(vram, 50, 91, "SPIELER VS COM", 2, txt1);
u16 box2 = (menuOption == 1) ? RGB5(31, 26, 4) : RGB5(8, 10, 16);
u16 txt2 = (menuOption == 1) ? RGB5(2, 2, 4)   : RGB5(26, 26, 28);
drawRectMode3(vram, 42, 114, 156, 20, box2);
drawText(vram, 72, 119, "TRAINING", 2, txt2);
}
static void drawSelect(u16* vram) {
drawRectMode3(vram, 0, 0, SCREEN_W, SCREEN_H, RGB5(3, 3, 7));
drawText(vram, 45, 8, isTrainingMode ? "TRAINING WAHL" : "KAEMPFER WAHL", 2, RGB5(31, 28, 4));
for (int i = 0; i < NUM_CHARS; i++) {
int col = i % 5;
int row = i / 5;
int x = 16 + col * 43;
int y = 28 + row * 58;
if (selectedChar[0] == i) {
drawRectMode3(vram, x - 3, y - 3, 38, 38, RGB5(31, 28, 4));
}
drawRectMode3(vram, x - 1, y - 1, 34, 34, RGB5(8, 8, 14));
drawSprite32(vram, i, (selectedChar[0] == i) ? POSE_WIN : POSE_IDLE, x, y, 1);
}
// Name des ausgewählten Kämpfers unten anzeigen
const char* cname = chars[selectedChar[0]].name;
int len = 0;
while (cname[len]) len++;
drawText(vram, (SCREEN_W - len * 12) / 2, 142, cname, 2, RGB5(31, 31, 31));
}
static void drawFight(u16* vram) {
dmaCopy(bgBuffer, vram, SCREEN_W * SCREEN_H * 2);
for (int i = 0; i < 6; i++) {
if (projs[i].active) {
drawRectMode3(vram, projs[i].x, projs[i].y, 10, 5, projs[i].color);
drawRectMode3(vram, projs[i].x + 2, projs[i].y + 1, 6, 3, RGB5(31, 31, 31));
}
}
drawPlayer(vram, &p1);
drawPlayer(vram, &p2);
drawFightHUD(vram);
}
static void drawResult(u16* vram) {
drawRectMode3(vram, 0, 0, SCREEN_W, SCREEN_H, RGB5(2, 2, 5));
int p1Won = (p1.hp >= p2.hp);
int winner = p1Won ? selectedChar[0] : selectedChar[1];
drawText(vram, 68, 14, p1Won ? "GEWONNEN" : "VERLOREN", 2, RGB5(31, 28, 4));
drawRectMode3(vram, 75, 38, 90, 80, p1Won ? RGB5(6, 20, 8) : RGB5(24, 6, 6));
drawSprite32(vram, winner, POSE_WIN, 104, 62, 1);
}
int main(void) {
irqInit();
irqEnable(IRQ_VBLANK);
REG_DISPCNT = MODE_3 | BG2_ON;
u16* vram = (u16*)0x06000000;
int needsRedraw = 1;
while (1) {
VBlankIntrWait();
frameCounter++;
scanKeys();
u16 held = keysHeld();
u16 keys = keysDown();
switch (state) {
case STATE_MENU:
if (needsRedraw) { drawMenu(vram); needsRedraw = 0; }
if (keys & (KEY_UP | KEY_DOWN)) {
menuOption = 1 - menuOption;
needsRedraw = 1;
}
if (keys & (KEY_START | KEY_A)) {
isTrainingMode = (menuOption == 1);
state = STATE_SELECT;
needsRedraw = 1;
}
break;
case STATE_SELECT:
if (needsRedraw) { drawSelect(vram); needsRedraw = 0; }
if (keys & KEY_LEFT)  { selectedChar[0] = (selectedChar[0] + NUM_CHARS - 1) % NUM_CHARS; needsRedraw = 1; }
if (keys & KEY_RIGHT) { selectedChar[0] = (selectedChar[0] + 1) % NUM_CHARS; needsRedraw = 1; }
if (keys & KEY_UP)    { selectedChar[0] = (selectedChar[0] + 5) % NUM_CHARS; needsRedraw = 1; }
if (keys & KEY_DOWN)  { selectedChar[0] = (selectedChar[0] + 5) % NUM_CHARS; needsRedraw = 1; }
if (keys & KEY_A) {
int offset = (frameCounter % (NUM_CHARS - 1)) + 1;
selectedChar[1] = (selectedChar[0] + offset) % NUM_CHARS;
renderForestRiverStage(bgBuffer);
initPlayers();
state = STATE_FIGHT;
}
break;
case STATE_FIGHT:
updatePlayer(&p1, &p2, 1, held, keys);
updatePlayer(&p2, &p1, 2, 0, 0);
updateProjectiles();
if (!isTrainingMode) {
timerTick++;
if (timerTick >= 60) {
timerTick = 0;
if (roundTimer > 0) roundTimer--;
}
}
drawFight(vram);
if (isTrainingMode) {
if (keys & KEY_START) {
state = STATE_MENU;
needsRedraw = 1;
}
} else if (p1.hp <= 0 || p2.hp <= 0 || roundTimer <= 0) {
state = STATE_RESULT;
needsRedraw = 1;
}
break;
case STATE_RESULT:
if (needsRedraw) { drawResult(vram); needsRedraw = 0; }
if (keys & (KEY_START | KEY_A)) { state = STATE_MENU; needsRedraw = 1; }
break;
}
}
return 0;
}
