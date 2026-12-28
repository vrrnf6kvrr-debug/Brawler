#include <gba.h>
#include "sprites.h"

#define SCREEN_W 240
#define SCREEN_H 160
#define NUM_CHARS 10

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

typedef enum { STATE_MENU, STATE_SELECT, STATE_STAGE, STATE_FIGHT, STATE_RESULT } GameState;

typedef struct {
    const char* name;
    u16 projColor;
    int speed;
    int jump;
} Character;

// Erhöhte Sprungkraft, damit man locker alle Plattformen erreicht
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

typedef struct { int x, y, w, h; } Platform;
static Platform platforms[4];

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
    int jumpsLeft;       // Für Doppelsprung (2 Sprünge pro Bodenkontakt)
    int facing;
    int lives;
    int attackTimer;
    int attackType;      // 0 = Schlag, 1 = Tritt
    int comboStep;
    int specialTimer;
    int grabTimer;
    int grabbedTimer;
    int invuln;
    int isCPU;
    int isDummy;         // Trainings-Dummy (greift nicht an, hat unendlich Leben)
    int aiTimer;
    int animTick;
    u16 projColor;
    int speed, jump;
} Player;

static Player p1, p2;
static int selectedChar[2] = {0, 1};
static int menuOption = 0;      // 0 = Spieler vs COM, 1 = Training
static int isTrainingMode = 0;
static GameState state = STATE_MENU;
static u32 frameCounter = 0;

EWRAM_BSS static u16 bgBuffer[SCREEN_W * SCREEN_H];

// ---------- Kleiner 5x5 Pixel-Font für Menü-Texte ----------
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
        }
        cx += 6 * scale;
    }
}

static void drawSprite32(u16* dstBuf, int charIdx, int pose, int x, int y, int facing) {
    const u16* data = allSprites[charIdx][pose];

    for (int row = 0; row < SPR_H; row++) {
        int dy = y + row;
        if (dy < 0 || dy >= SCREEN_H) continue;

        for (int col = 0; col < SPR_W; col++) {
            int dx = x + col;
            if (dx < 0 || dx >= SCREEN_W) continue;

            int srcCol = (facing == 1) ? col : (SPR_W - 1 - col);
            u16 pixel = data[row * SPR_W + srcCol];
            if (pixel != 0x0000) {
                dstBuf[dy * SCREEN_W + dx] = pixel;
            }
        }
    }
}

static int overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

static void initPlatforms(void) {
    platforms[0] = (Platform){0, 142, 240, 18};
    platforms[1] = (Platform){25, 104, 65, 6};
    platforms[2] = (Platform){150, 104, 65, 6};
    platforms[3] = (Platform){88, 70, 64, 6};
}

static void initPlayers(void) {
    const Character* c1 = &chars[selectedChar[0]];
    const Character* c2 = &chars[selectedChar[1]];

    p1 = (Player){selectedChar[0], 45, 95, 22, 28, 0, 0, 0, 2, 1, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                  c1->projColor, c1->speed, c1->jump};

    p2 = (Player){selectedChar[1], 170, 95, 22, 28, 0, 0, 0, 2, -1, 5, 0, 0, 0, 0, 0, 0, 0,
                  isTrainingMode ? 0 : 1, isTrainingMode ? 1 : 0, 0, 0,
                  c2->projColor, c2->speed, c2->jump};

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
        // Im Trainingsmodus verliert der Dummy keine Leben (bleibt bei 5)
        target->lives = 5;
        return;
    }
    target->lives -= dmg;
    if (target->lives < 0) target->lives = 0;
}

static void updatePlayer(Player* p, Player* other, int id, u16 held, u16 down) {
    int left = 0, right = 0, jump = 0, attack = 0, special = 0, grab = 0;

    if (p->grabbedTimer > 0) {
        p->grabbedTimer--;
    } else if (p->isDummy) {
        // Trainings-Dummy dreht sich nur zum Spieler und steht bereit
        p->facing = (other->x < p->x) ? -1 : 1;
    } else if (!p->isCPU) {
        left    = (held & KEY_LEFT);
        right   = (held & KEY_RIGHT);
        jump    = (down & KEY_UP);     // Einzeln antippen für Sprung & Doppelsprung
        attack  = (down & KEY_A);      // Schlagen & Treten im Wechsel
        special = (down & KEY_B);      // Spezialattacke
        grab    = (down & KEY_L);      // Gegner greifen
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
        } else if (distX > 70 && distY <= 18 && p->aiTimer == 0 && p->specialTimer == 0) {
            special = 1;
            p->aiTimer = 38;
        }
    }

    if (p->grabbedTimer <= 0) {
        p->vx = 0;
        if (left) { p->vx = -p->speed; p->facing = -1; p->animTick++; }
        if (right) { p->vx = p->speed; p->facing = 1; p->animTick++; }

        // Hoher Sprung + Doppelsprung in der Luft
        if (jump && p->jumpsLeft > 0) {
            p->vy = -p->jump;
            p->onGround = 0;
            p->jumpsLeft--;
        }

        // Taste A: Schlagen und Treten im direkten Wechsel
        if (attack && p->attackTimer <= 0) {
            p->attackTimer = 12;
            p->attackType = p->comboStep;
            p->comboStep = 1 - p->comboStep;

            int hx = p->facing == 1 ? p->x + p->w : p->x - 16;
            if (p->invuln <= 0 && other->invuln <= 0 &&
                overlap(hx, p->y + 2, 16, 22, other->x, other->y, other->w, other->h)) {
                applyDamage(other, 1);
                other->invuln = 40;
                other->vx = p->facing * 4;
                other->vy = -3;
            }
        }

        // Taste B: Spezialattacke
        if (special && p->specialTimer <= 0) {
            p->specialTimer = 30;
            spawnProjectile(p, id);
        }

        // Taste L: Gegner greifen & werfen
        if (grab && p->grabTimer <= 0) {
            p->grabTimer = 22;
            int gx = p->facing == 1 ? p->x + p->w - 2 : p->x - 16;
            if (other->invuln <= 0 &&
                overlap(gx, p->y, 18, 26, other->x, other->y, other->w, other->h)) {
                other->x = p->facing == 1 ? p->x + p->w + 4 : p->x - other->w - 4;
                other->y = p->y - 6;
                other->vx = p->facing * 7;
                other->vy = -6;
                other->onGround = 0;
                other->grabbedTimer = 14;
                applyDamage(other, 1);
                other->invuln = 45;
            }
        }
    }

    p->vy += 1;
    if (p->vy > 8) p->vy = 8;

    p->x += p->vx;
    if (p->x < 0) p->x = 0;
    if (p->x + p->w > SCREEN_W) p->x = SCREEN_W - p->w;

    p->y += p->vy;
    p->onGround = 0;
    for (int i = 0; i < 4; i++) {
        Platform* pl = &platforms[i];
        if (p->vy >= 0 && p->x + p->w > pl->x && p->x < pl->x + pl->w &&
            p->y + p->h >= pl->y && p->y + p->h <= pl->y + pl->h + 8) {
            p->y = pl->y - p->h;
            p->vy = 0;
            p->onGround = 1;
            p->jumpsLeft = 2; // Doppelsprung am Boden wieder aufladen
        }
    }

    if (p->y > SCREEN_H + 40) {
        if (p->isDummy || isTrainingMode) {
            p->x = 120;
            p->y = 40;
            p->vy = 0;
        } else {
            p->lives = 0;
        }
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
            applyDamage(target, 1);
            target->invuln = 40;
            target->vy = -2;
            projs[i].active = 0;
        }
    }
}

static int getPlayerPose(Player* p) {
    if (p->grabbedTimer > 0 || p->invuln > 26) return POSE_HURT;
    if (p->grabTimer > 8) return POSE_ROLL;
    if (p->specialTimer > 16) return POSE_SPECIAL;
    if (p->attackTimer > 0) return p->attackType ? POSE_KICK : POSE_PUNCH;
    if (!p->onGround) return POSE_JUMP;
    if (p->vx != 0) return ((p->animTick / 5) % 2) ? POSE_RUN : POSE_IDLE;
    return POSE_IDLE;
}

static void drawPlayer(u16* dstBuf, Player* p) {
    if (p->invuln > 0 && (p->invuln / 4) % 2 == 0) return;
    int pose = getPlayerPose(p);
    drawSprite32(dstBuf, p->charIdx, pose, p->x - 5, p->y - 4, p->facing);
}

static void drawMenu(u16* vram) {
    drawRectMode3(vram, 0, 0, SCREEN_W, SCREEN_H, RGB5(2, 3, 6));

    // Titelbanner
    drawText(vram, 58, 16, "GBA BRAWLER", 2, RGB5(31, 26, 4));

    // 4 Kämpfer als Vorschau
    drawSprite32(vram, 0, POSE_WIN, 35, 42, 1);
    drawSprite32(vram, 1, POSE_WIN, 80, 42, 1);
    drawSprite32(vram, 4, POSE_WIN, 125, 42, -1);
    drawSprite32(vram, 9, POSE_WIN, 170, 42, -1);

    // Option 1: SPIELER VS COM
    u16 box1 = (menuOption == 0) ? RGB5(31, 26, 4) : RGB5(8, 10, 16);
    u16 txt1 = (menuOption == 0) ? RGB5(2, 2, 4)   : RGB5(26, 26, 28);
    drawRectMode3(vram, 42, 86, 156, 20, box1);
    drawText(vram, 50, 91, "SPIELER VS COM", 2, txt1);

    // Option 2: TRAINING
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
}

static void drawStage(u16* vram) {
    drawRectMode3(vram, 0, 0, SCREEN_W, SCREEN_H, RGB5(2, 4, 8));
    drawText(vram, 70, 12, "BEREIT A", 2, RGB5(31, 28, 4));
    for (int i = 0; i < 4; i++) {
        drawRectMode3(vram, 40 + platforms[i].x * 2 / 3, 55 + platforms[i].y / 3,
                 platforms[i].w * 2 / 3, platforms[i].h / 3 + 2, RGB5(6, 22, 8));
    }
    drawSprite32(vram, selectedChar[0], POSE_PUNCH, 50, 110, 1);
    drawSprite32(vram, selectedChar[1], isTrainingMode ? POSE_IDLE : POSE_PUNCH, 158, 110, -1);
}

static void buildStaticArena(void) {
    drawRectMode3(bgBuffer, 0, 0, SCREEN_W, SCREEN_H, RGB5(3, 5, 10));
    for (int i = 0; i < 4; i++) {
        drawRectMode3(bgBuffer, platforms[i].x, platforms[i].y, platforms[i].w, platforms[i].h, RGB5(6, 22, 8));
        drawRectMode3(bgBuffer, platforms[i].x, platforms[i].y, platforms[i].w, 2, RGB5(14, 30, 14));
    }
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

    if (isTrainingMode) {
        drawText(vram, 62, 6, "TRAINING START ENDE", 1, RGB5(26, 28, 31));
    } else {
        for (int i = 0; i < p1.lives; i++) drawRectMode3(vram, 10 + i * 12, 6, 8, 8, RGB5(31, 6, 6));
        for (int i = 0; i < p2.lives; i++) drawRectMode3(vram, 222 - i * 12, 6, 8, 8, RGB5(6, 16, 31));
    }
}

static void drawResult(u16* vram) {
    drawRectMode3(vram, 0, 0, SCREEN_W, SCREEN_H, RGB5(2, 2, 5));
    int winner = (p1.lives > 0) ? selectedChar[0] : selectedChar[1];
    drawText(vram, 68, 14, (p1.lives > 0) ? "GEWONNEN" : "VERLOREN", 2, RGB5(31, 28, 4));
    drawRectMode3(vram, 75, 38, 90, 80, (p1.lives > 0) ? RGB5(6, 20, 8) : RGB5(24, 6, 6));
    drawSprite32(vram, winner, POSE_WIN, 104, 62, 1);
}

int main(void) {
    irqInit();
    irqEnable(IRQ_VBLANK);
    REG_DISPCNT = MODE_3 | BG2_ON;
    initPlatforms();
    buildStaticArena();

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
                    state = STATE_STAGE;
                    needsRedraw = 1;
                }
                break;

            case STATE_STAGE:
                if (needsRedraw) { drawStage(vram); needsRedraw = 0; }
                if (keys & KEY_A) {
                    initPlayers();
                    state = STATE_FIGHT;
                }
                break;

            case STATE_FIGHT:
                updatePlayer(&p1, &p2, 1, held, keys);
                updatePlayer(&p2, &p1, 2, 0, 0);
                updateProjectiles();
                drawFight(vram);

                if (isTrainingMode) {
                    // Im Training kommt man mit START jederzeit zurück ins Hauptmenü
                    if (keys & KEY_START) {
                        state = STATE_MENU;
                        needsRedraw = 1;
                    }
                } else if (p1.lives <= 0 || p2.lives <= 0) {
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
