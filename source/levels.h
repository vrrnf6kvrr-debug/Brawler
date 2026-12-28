#ifndef LEVELS_H
#define LEVELS_H

#include <gba_types.h>

#define NUM_LEVELS 1

static inline u32 lvlHash(int x, int y) {
    u32 h = (u32)(x * 374761393 + y * 668265263);
    h = (h ^ (h >> 13)) * 1274126177;
    return h ^ (h >> 16);
}

static inline void setLvlPx(u16* buf, int x, int y, u16 c) {
    if (x >= 0 && x < 240 && y >= 0 && y < 160) {
        buf[y * 240 + x] = c;
    }
}

static void drawFoliageBlob(u16* buf, int cx, int cy, int rx, int ry, int brightBoost) {
    for (int dy = -ry; dy <= ry; dy++) {
        for (int dx = -rx; dx <= rx; dx++) {
            int d = (dx * dx * 100) / (rx * rx) + (dy * dy * 100) / (ry * ry);
            u32 n = lvlHash(cx + dx, cy + dy) & 31;
            if (d <= 82 + (int)(n % 22)) {
                int r, g, b;
                if (dy < -ry / 3) {
                    r = 10 + brightBoost + (n & 3);
                    g = 22 + brightBoost + (n & 3);
                    b = 6 + (n & 1);
                } else if (dy < ry / 4) {
                    r = 6 + brightBoost + (n & 1);
                    g = 17 + brightBoost + (n & 3);
                    b = 5;
                } else {
                    r = 3 + (n & 1);
                    g = 10 + (n & 3);
                    b = 3;
                }
                if (r > 31) r = 31;
                if (g > 31) g = 31;
                setLvlPx(buf, cx + dx, cy + dy, RGB5(r, g, b));
            }
        }
    }
}

static void drawBarkColumn(u16* buf, int x, int y, int w, int h, int lightRight) {
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            int rel = px - x;
            int wave = ((py / 7 + (lvlHash(px / 2, 0) & 3)) & 3) - 1;
            int rib = ((rel + wave) % 4 == 0) ? -3 : (((rel + wave) % 4 == 1) ? 2 : 0);
            int side = lightRight ? (rel * 8) / w : ((w - 1 - rel) * 8) / w;
            int r = 11 + side + rib;
            int g = 7 + (side * 6) / 8 + (rib * 2) / 3;
            int b = 3 + (side * 3) / 8;
            if (r < 4) r = 4; if (r > 26) r = 26;
            if (g < 2) g = 2; if (g > 18) g = 18;
            if (b < 1) b = 1; if (b > 9) b = 9;
            setLvlPx(buf, px, py, RGB5(r, g, b));
        }
    }
}

static void drawBoulder(u16* buf, int cx, int cy, int rx, int ry) {
    for (int dy = -ry; dy <= ry; dy++) {
        for (int dx = -rx; dx <= rx; dx++) {
            int d = (dx * dx * 100) / (rx * rx) + (dy * dy * 100) / (ry * ry);
            u32 n = lvlHash(cx + dx, cy + dy) & 7;
            if (d <= 88 + (int)n) {
                int lum = 16 - (dy * 6) / ry - (dx * 4) / rx + (n > 4 ? 2 : -1);
                if (lum < 7) lum = 7;
                if (lum > 26) lum = 26;
                setLvlPx(buf, cx + dx, cy + dy, RGB5(lum, lum + 1, lum + 1));
            }
        }
    }
}

static void drawFernCluster(u16* buf, int baseX, int baseY, int dir) {
    for (int f = 0; f < 5; f++) {
        int len = 18 + (f % 3) * 5;
        int angleY = -12 + f * 3;
        for (int i = 0; i < len; i++) {
            int px = baseX + dir * i;
            int py = baseY + (angleY * i) / len + (i * i) / (len * 3);
            int leafW = 3 - (i * 2) / len;
            for (int w = -leafW; w <= leafW; w++) {
                u16 c = (w < 0) ? RGB5(6, 17, 6) : RGB5(3, 11, 4);
                setLvlPx(buf, px, py + w, c);
            }
        }
    }
}

static inline void renderForestRiverStage(u16* buf) {
    // 1. Himmel (helles Arcade-Blau wie im Vorbild)
    for (int y = 0; y < 92; y++) {
        int r = 11 + (y * 14) / 92;
        int g = 21 + (y * 9) / 92;
        int b = 30 + (y * 1) / 92;
        for (int x = 0; x < 240; x++) {
            setLvlPx(buf, x, y, RGB5(r, g, b));
        }
    }

    // 2. Mehrstufige Wolken in der Mitte
    int cloudPuffs[11][3] = {
        {78, 30, 12}, {92, 26, 16}, {108, 29, 13}, {122, 32, 10},
        {142, 33, 15}, {158, 30, 14}, {172, 34, 11},
        {86, 48, 11}, {102, 47, 13}, {136, 50, 12}, {154, 49, 14}
    };
    for (int i = 0; i < 11; i++) {
        int cx = cloudPuffs[i][0], cy = cloudPuffs[i][1], rad = cloudPuffs[i][2];
        for (int dy = -rad / 2; dy <= rad / 3; dy++) {
            for (int dx = -rad; dx <= rad; dx++) {
                if ((dx * dx) / 3 + dy * dy <= (rad * rad) / 4) {
                    u16 col = (dy > rad / 7) ? RGB5(23, 27, 30) : RGB5(31, 31, 31);
                    setLvlPx(buf, cx + dx, cy + dy, col);
                }
            }
        }
    }

    // 3. Zwei blaugrüne Berge in der Mitte
    for (int x = 48; x < 192; x++) {
        int d1 = x - 95; if (d1 < 0) d1 = -d1;
        int d2 = x - 144; if (d2 < 0) d2 = -d2;
        int h1 = 44 - (d1 * 8) / 10;
        int h2 = 38 - (d2 * 8) / 10;
        int top1 = 92 - h1;
        int top2 = 92 - h2;

        if (h1 > 0) {
            for (int y = top1; y < 92; y++) {
                u16 c = (x < 95) ? RGB5(15, 21, 22) : RGB5(11, 17, 19);
                setLvlPx(buf, x, y, c);
            }
        }
        if (h2 > 0 && top2 < top1) {
            for (int y = top2; y < top1; y++) {
                u16 c = (x < 144) ? RGB5(14, 20, 22) : RGB5(10, 16, 18);
                setLvlPx(buf, x, y, c);
            }
        }
    }

    // 4. Nebliger Tannen- & Hintergrundwald
    for (int x = 36; x < 204; x++) {
        int spire = ((x % 7 == 0) ? 7 : ((x % 7 == 1 || x % 7 == 6) ? 4 : 0));
        int top = 74 - spire - ((lvlHash(x / 6, 3) & 3));
        for (int y = top; y < 94; y++) {
            u32 n = lvlHash(x, y) & 3;
            setLvlPx(buf, x, y, RGB5(8 + n, 14 + n, 14 + n));
        }
    }

    // 5. Grüne Wiesen mit Grashalmen & Blumenspots
    for (int y = 90; y < 144; y++) {
        for (int x = 0; x < 240; x++) {
            u32 n = lvlHash(x, y) & 15;
            int bright = (y > 122) ? 3 : 0;
            u16 gCol = (n < 3) ? RGB5(6 + bright, 15 + bright, 4)
                     : (n < 11) ? RGB5(10 + bright, 21 + bright, 5)
                                : RGB5(14 + bright, 25 + bright, 6);
            if (y > 125 && n == 15 && (x % 7 == 0)) gCol = RGB5(30, 30, 26);
            setLvlPx(buf, x, y, gCol);
        }
    }

    // 6. Geschwungener Fluss (hinten schmal nach rechts, vorne breit mit Spiegelungen)
    for (int y = 90; y < 142; y++) {
        int dy = y - 90;
        int halfW = 6 + (dy * 56) / 52;
        int cx = 122 + (dy < 16 ? (dy * 5) / 16 : 5 - ((dy - 16) * 7) / 36);

        for (int x = cx - halfW - 4; x <= cx + halfW + 4; x++) {
            int ad = x - cx;
            if (ad < 0) ad = -ad;
            u32 n = lvlHash(x, y) & 7;

            if (ad > halfW) {
                // Dunkle Uferböschung
                setLvlPx(buf, x, y, RGB5(8 + (n & 3), 10 + (n & 3), 5));
            } else if (ad > halfW - 2) {
                // Helle Schaum-/Wasserkante am Ufer
                setLvlPx(buf, x, y, RGB5(18, 25, 29));
            } else {
                // Lichtspiegelung in der Flussmitte + horizontale Wellen
                int centerGlow = (ad < halfW / 3) ? 5 : 0;
                int wave = ((y % 3 == 0) && ((x + y * 5 + (int)n) % 13 < 4));
                if (wave) {
                    setLvlPx(buf, x, y, RGB5(17 + centerGlow, 24 + centerGlow / 2, 31));
                } else {
                    setLvlPx(buf, x, y, RGB5(6 + centerGlow, 14 + centerGlow, 24 + (n & 3)));
                }
            }
        }
    }

    // 7. Die 4 mittelgroßen Hintergrundbäume links & rechts (wie auf dem Bild)
    int midTrees[4] = {47, 73, 162, 187};
    for (int i = 0; i < 4; i++) {
        int bx = midTrees[i];
        int topY = (i == 1 || i == 2) ? 58 : 52;
        int botY = (i == 1 || i == 2) ? 98 : 102;
        drawBarkColumn(buf, bx, topY, 9, botY - topY, i < 2 ? 1 : 0);
        // Kleine Wurzeln unten
        drawBarkColumn(buf, bx - 3, botY - 4, 4, 4, 1);
        drawBarkColumn(buf, bx + 8, botY - 4, 4, 4, 0);
        // Runde Blätterkrone
        drawFoliageBlob(buf, bx + 4, topY - 4, 18, 15, 2);
        drawFoliageBlob(buf, bx - 4, topY + 2, 12, 10, 0);
    }

    // 8. Große Vordergrund-Bäume links und rechts mit geschwungenen Wurzeln & Rinde
    drawBarkColumn(buf, 0, 22, 26, 114, 1);
    for (int r = 0; r < 18; r++) {
        drawBarkColumn(buf, 22 + r, 112 + r, 12, 18 - (r * 10) / 18, 1);
        drawBarkColumn(buf, 28 + (r * 22) / 18, 126 + (r * 12) / 18, 10, 8, 1);
    }

    drawBarkColumn(buf, 214, 22, 26, 114, 0);
    for (int r = 0; r < 18; r++) {
        drawBarkColumn(buf, 206 - r, 112 + r, 12, 18 - (r * 10) / 18, 0);
        drawBarkColumn(buf, 202 - (r * 22) / 18, 126 + (r * 12) / 18, 10, 8, 0);
    }

    // Grüne Ranken an den großen Stämmen
    for (int vy = 65; vy < 125; vy++) {
        int vxL = 8 + ((vy - 65) * 18) / 60;
        setLvlPx(buf, vxL, vy, RGB5(8, 20, 6));
        setLvlPx(buf, vxL + 1, vy, RGB5(11, 24, 7));

        int vxR = 232 - ((vy - 65) * 18) / 60;
        setLvlPx(buf, vxR, vy, RGB5(8, 20, 6));
        setLvlPx(buf, vxR - 1, vy, RGB5(11, 24, 7));
    }

    // 9. Große Blätterkronen & herabhängende Lianen oben links und rechts
    drawFoliageBlob(buf, 16, 14, 48, 25, 2);
    drawFoliageBlob(buf, 54, 10, 28, 18, 3);
    drawFoliageBlob(buf, 224, 14, 48, 25, 2);
    drawFoliageBlob(buf, 186, 10, 28, 18, 3);

    int vines[8] = {28, 42, 56, 68, 172, 184, 198, 212};
    for (int i = 0; i < 8; i++) {
        int vLen = 16 + ((i * 7) % 16);
        for (int vy = 26; vy < 26 + vLen; vy++) {
            int sway = (vy / 8) & 1;
            setLvlPx(buf, vines[i] + sway, vy, RGB5(6, 17, 5));
            setLvlPx(buf, vines[i] + sway + 1, vy, RGB5(10, 22, 6));
        }
    }

    // 10. Graue Uferfelsen & Buschwerk (exakt an den Stellen wie im Bild)
    drawBoulder(buf, 68, 134, 10, 6);
    drawBoulder(buf, 82, 137, 6, 4);
    drawBoulder(buf, 168, 133, 11, 7);
    drawBoulder(buf, 154, 137, 6, 4);

    // 11. Steinplattenweg in der Mitte & Grasboden (Y = 142..160)
    for (int y = 142; y < 160; y++) {
        int dy = y - 142;
int pathLeft = 86 - dy;
int pathRight = 154 + dy;
for (int x = 0; x < 240; x++) {
u32 n = lvlHash(x, y) & 7;
if (x >= pathLeft && x <= pathRight) {
int row = dy / 5;
int ly = dy % 5;
int shift = (row & 1) * 9;
int lx = (x - pathLeft + shift) % 18;
if (ly == 0 || lx == 0) {
setLvlPx(buf, x, y, RGB5(11, 8, 4));
} else {
int hi = (ly == 1 || lx == 1) ? 4 : 0;
setLvlPx(buf, x, y, RGB5(23 + hi + (n & 3), 18 + hi + (n & 3), 10 + (n & 1)));
}
} else {
int topHi = (dy < 3) ? 4 : 0;
setLvlPx(buf, x, y, RGB5(7 + topHi + (n & 3), 17 + topHi + (n & 3), 4));
}
}
}
// 12. Große dunkelgrüne Farnblätter in den unteren Ecken
drawFernCluster(buf, 0, 152, 1);
drawFernCluster(buf, 239, 152, -1);
}
#endif
