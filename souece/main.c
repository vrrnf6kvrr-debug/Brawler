#include <gba.h>

#define SCREEN_W 240
#define SCREEN_H 160

// Farben (RGB15)
#define COL_BG      0x0000
#define COL_PLAT    0x03E0  // Grün
#define COL_P1      0x001F  // Rot
#define COL_P2      0x7C00  // Blau
#define COL_WHITE   0x7FFF
#define COL_YELLOW  0x03FF
#define COL_GRAY    0x4210

// Spielzustände
typedef enum { STATE_MENU, STATE_SELECT, STATE_STAGE, STATE_FIGHT, STATE_RESULT } GameState;

// Charakterdaten
typedef struct {
    const char* name;
    u16 color;
    int speed;
    int jump;
} Character;

static const Character chars[4] = {
    {"Blaze", 0x001F, 2, 5},
    {"Frost", 0x7C00, 2, 6},
    {"Leaf",  0x03E0, 3, 4},
    {"Bolt",  0x03FF, 3, 5},
};

// Plattform
typedef struct { int x, y, w, h; } Platform;

// 4 Plattformen pro Level
static Platform platforms[4];

// Spieler
typedef struct {
    int x, y, w, h;
    int vx, vy;
    int onGround;
    int facing;
    int lives;
    int attackTimer;
    int invuln;
    int isCPU;
    int aiTimer;
    u16 color;
    int speed, jump;
} Player;

static Player p1, p2;
static int selectedChar[2] = {0, 1};
static GameState state = STATE_MENU;
static u32 frameCounter = 0;

// ---------- Hilfsfunktionen ----------
static void drawRect(int x, int y, int w, int h, u16 color) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SCREEN_W) w = SCREEN_W - x;
    if (y + h > SCREEN_H) h = SCREEN_H - y;
    if (w <= 0 || h <= 0) return;

    for (int row = 0; row < h; row++) {
        volatile u16* dst = (volatile u16*)0x06000000 + (y + row) * SCREEN_W + x;
        for (int col = 0; col < w; col++) dst[col] = color;
    }
}

static void clearScreen(u16 color) {
    drawRect(0, 0, SCREEN_W, SCREEN_H, color);
}

static int overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

// ---------- Initialisierung ----------
static void initPlatforms(void) {
    platforms[0] = (Platform){0, 140, 240, 20};
    platforms[1] = (Platform){40, 100, 60, 8};
    platforms[2] = (Platform){140, 100, 60, 8};
    platforms[3] = (Platform){90, 70, 60, 8};
}

static void initPlayers(void) {
    const Character* c1 = &chars[selectedChar[0]];
    const Character* c2 = &chars[selectedChar[1]];

    // Spieler 1 (Mensch)
    p1 = (Player){60, 100, 12, 16, 0, 0, 0, 1, 3, 0, 0, 0, 0,
                  c1->color, c1->speed, c1->jump};

    // Spieler 2 (CPU)
    p2 = (Player){170, 100, 12, 16, 0, 0, 0, -1, 3, 0, 0, 1, 0,
                  c2->color, c2->speed, c2->jump};
}

// ---------- Spieler- & KI-Update ----------
static void updatePlayer(Player* p, Player* other) {
    int left = 0;
    int right = 0;
    int jump = 0;
    int attack = 0;

    if (!p->isCPU) {
        // Steuerung für Spieler 1 (Steuerkreuz + A/B)
        u16 held = keysHeld();
        u16 down = keysDown();
        left = (held & KEY_LEFT);
        right = (held & KEY_RIGHT);
        jump = (down & (KEY_A | KEY_UP));
        attack = (down & KEY_B);
    } else {
        // Einfache KI für CPU-Gegner
        int dx = other->x - p->x;
        int dy = other->y - p->y;

        if (p->aiTimer > 0) p->aiTimer--;

        // Horizontal auf den Spieler zubewegen (mit kleinem Abstand zum Schlagen)
        if (dx > 14) {
            right = 1;
        } else if (dx < -14) {
            left = 1;
        }

        // Springen, wenn der Spieler deutlich weiter oben ist
        if (dy < -20 && p->onGround && p->aiTimer == 0) {
            jump = 1;
            p->aiTimer = 25;
        }

        // Angreifen, wenn in Reichweite und auf ähnlicher Höhe
        int distX = dx < 0 ? -dx : dx;
        int distY = dy < 0 ? -dy : dy;
        if (distX <= 22 && distY <= 16 && p->aiTimer == 0) {
            attack = 1;
            p->aiTimer = 20; // Kurze Pause zwischen Angriffen, damit die CPU fair bleibt
        }
    }

    p->vx = 0;
    if (left) { p->vx = -p->speed; p->facing = -1; }
    if (right) { p->vx = p->speed; p->facing = 1; }

    if (jump && p->onGround) { p->vy = -p->jump; p->onGround = 0; }

    if (attack && p->attackTimer <= 0) {
        p->attackTimer = 12;
        int hx = p->facing == 1 ? p->x + p->w : p->x - 10;
        if (p->invuln <= 0 && other->invuln <= 0 &&
            overlap(hx, p->y + 2, 10, 12, other->x, other->y, other->w, other->h)) {
            other->lives--;
            other->invuln = 60;
            other->vx = p->facing * 3;
            other->vy = -2;
        }
    }

    // Schwerkraft & Bewegung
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
        }
    }

    if (p->y > SCREEN_H + 50) p->lives = 0;

    if (p->attackTimer > 0) p->attackTimer--;
    if (p->invuln > 0) p->invuln--;
}

// ---------- Zeichnen ----------
static void drawPlayer(Player* p) {
    if (p->invuln > 0 && (p->invuln / 4) % 2 == 0) return;
    drawRect(p->x, p->y, p->w, p->h, p->color);
    int ex = p->facing == 1 ? p->x + 7 : p->x + 2;
    drawRect(ex, p->y + 4, 3, 3, COL_WHITE);
    if (p->attackTimer > 0) {
        int ax = p->facing == 1 ? p->x + p->w : p->x - 8;
        drawRect(ax, p->y + 4, 8, 4, COL_WHITE);
    }
}

static void drawMenu(void) {
    clearScreen(COL_BG);
    drawRect(60, 30, 120, 20, COL_YELLOW);
    drawRect(80, 60, 80, 8, COL_GRAY);
    drawRect(70, 80, 100, 8, COL_GRAY);
}

static void drawSelect(void) {
    clearScreen(COL_BG);
    for (int i = 0; i < 4; i++) {
        int x = 20 + i * 52;
        if (selectedChar[0] == i) drawRect(x - 3, 47, 46, 54, COL_WHITE);
        drawRect(x, 50, 40, 48, chars[i].color);
    }
}

static void drawStage(void) {
    clearScreen(COL_BG);
    for (int i = 0; i < 4; i++) {
        drawRect(40 + platforms[i].x * 2 / 3, 60 + platforms[i].y / 3,
                 platforms[i].w * 2 / 3, platforms[i].h / 3 + 1, COL_PLAT);
    }
}

static void drawFight(void) {
    clearScreen(COL_BG);
    for (int i = 0; i < 4; i++) {
        Platform* pl = &platforms[i];
        drawRect(pl->x, pl->y, pl->w, pl->h, COL_PLAT);
    }
    drawPlayer(&p1);
    drawPlayer(&p2);
    // Lebensanzeigen oben links (Spieler 1) & oben rechts (CPU)
    for (int i = 0; i < p1.lives; i++) drawRect(10 + i * 12, 5, 8, 8, p1.color);
    for (int i = 0; i < p2.lives; i++) drawRect(220 - i * 12, 5, 8, 8, p2.color);
}

static void drawResult(void) {
    clearScreen(COL_BG);
    // Zeigt die Farbe des Siegers an
    drawRect(60, 60, 120, 30, p1.lives > 0 ? p1.color : p2.color);
}

// ---------- Hauptschleife ----------
int main(void) {
    irqInit();
    irqEnable(IRQ_VBLANK);
    REG_DISPCNT = MODE_3 | BG2_ON;
    initPlatforms();

    while (1) {
        VBlankIntrWait();
        frameCounter++;
        scanKeys();
        u16 keys = keysDown();

        switch (state) {
            case STATE_MENU:
                drawMenu();
                if (keys & KEY_START) {
                    state = STATE_SELECT;
                }
                break;

            case STATE_SELECT:
                drawSelect();
                if (keys & KEY_LEFT) {
                    selectedChar[0] = (selectedChar[0] + 3) % 4;
                }
                if (keys & KEY_RIGHT) {
                    selectedChar[0] = (selectedChar[0] + 1) % 4;
                }
                if (keys & KEY_A) {
                    // CPU wählt zufällig einen der anderen 3 Charaktere
                    int offset = (frameCounter % 3) + 1;
                    selectedChar[1] = (selectedChar[0] + offset) % 4;
                    state = STATE_STAGE;
                }
                break;

            case STATE_STAGE:
                drawStage();
                if (keys & KEY_A) {
                    initPlayers();
                    state = STATE_FIGHT;
                }
                break;

            case STATE_FIGHT:
                updatePlayer(&p1, &p2);
                updatePlayer(&p2, &p1);
                drawFight();
                if (p1.lives <= 0 || p2.lives <= 0) state = STATE_RESULT;
                break;

            case STATE_RESULT:
                drawResult();
                if (keys & KEY_START) state = STATE_MENU;
                break;
        }
    }
    return 0;
}
