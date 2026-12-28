#ifndef LEVELS_H
#define LEVELS_H

#include <gba_types.h>

#define NUM_LEVELS 1
#define LVL_W 120
#define LVL_H 80

static inline void setLvlPx(u16* buf, int x, int y, u16 c) {
    if (x >= 0 && x < 240 && y >= 0 && y < 160) {
        buf[y * 240 + x] = c;
    }
}

static inline void fillLvlRect(u16* buf, int x, int y, int w, int h, u16 c) {
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            setLvlPx(buf, px, py, c);
        }
    }
}

static inline void renderForestRiverStage(u16* buf) {
    // 1. Himmel (Farbverlauf von tiefblau oben zu hellblau unten)
    for (int y = 0; y < 95; y++) {
        int r = 10 + (y * 14) / 95;
        int g = 20 + (y * 9) / 95;
        int b = 30 + (y * 1) / 95;
        fillLvlRect(buf, 0, y, 240, 1, RGB5(r, g, b));
    }

    // 2. Weiße Pixel-Wolken
    u16 cloud1 = RGB5(31, 31, 31);
    u16 cloud2 = RGB5(26, 28, 31);
    fillLvlRect(buf, 75, 28, 36, 7, cloud1);
    fillLvlRect(buf, 82, 23, 22, 6, cloud1);
    fillLvlRect(buf, 75, 34, 36, 2, cloud2);

    fillLvlRect(buf, 132, 34, 34, 6, cloud1);
    fillLvlRect(buf, 138, 30, 18, 5, cloud1);
    fillLvlRect(buf, 132, 39, 34, 2, cloud2);

    // 3. Berge im Hintergrund
    u16 mtn1 = RGB5(13, 18, 21);
    u16 mtn2 = RGB5(10, 15, 18);
    for (int i = 0; i < 38; i++) {
        fillLvlRect(buf, 96 - i, 44 + i, i * 2, 1, mtn1);
        fillLvlRect(buf, 142 - i, 47 + i, i * 2, 1, mtn2);
    }

    // 4. Ferner Wald im Nebel
    u16 farTree = RGB5(7, 13, 13);
    fillLvlRect(buf, 40, 68, 160, 26, farTree);
    for (int tx = 44; tx < 196; tx += 12) {
        fillLvlRect(buf, tx, 60, 6, 10, farTree);
        fillLvlRect(buf, tx + 2, 56, 2, 5, farTree);
    }

    // 5. Grüne Wiesen links und rechts + Uferböschung
    u16 grassLight = RGB5(11, 23, 7);
    u16 grassMid   = RGB5(7, 18, 5);
    u16 grassDark  = RGB5(4, 12, 3);
    u16 dirtBank   = RGB5(13, 10, 6);

    fillLvlRect(buf, 0, 88, 240, 56, grassMid);
    fillLvlRect(buf, 0, 92, 95, 16, grassLight);
    fillLvlRect(buf, 145, 92, 95, 16, grassLight);

    // 6. Fluss in der Mitte (perspektivisch breiter werdend)
    u16 waterDeep  = RGB5(4, 11, 21);
    u16 waterMid   = RGB5(7, 16, 26);
    u16 waterLight = RGB5(15, 24, 31);

    for (int y = 88; y < 142; y++) {
        int dy = y - 88;
        int halfW = 8 + (dy * 52) / 54;
        int cx = 120 + (dy % 12 < 6 ? 1 : -1);
        // Uferrand
        fillLvlRect(buf, cx - halfW - 3, y, halfW * 2 + 6, 1, dirtBank);
        // Wasserfläche
        fillLvlRect(buf, cx - halfW, y, halfW * 2, 1, (y % 4 == 0) ? waterDeep : waterMid);
        // Glitzernde Wellenlinien
        if (y % 5 == 0) {
            fillLvlRect(buf, cx - halfW / 2, y, halfW, 1, waterLight);
        }
    }

    // 7. Mittelgroße Hintergrundbäume links & rechts
    u16 trunkMid  = RGB5(12, 8, 4);
    u16 trunkDark = RGB5(8, 5, 3);
    int bgTrees[4] = {46, 68, 166, 188};
    for (int i = 0; i < 4; i++) {
        int bx = bgTrees[i];
        fillLvlRect(buf, bx, 55, 8, 45, trunkMid);
        fillLvlRect(buf, bx + 5, 55, 3, 45, trunkDark);
        fillLvlRect(buf, bx - 10, 38, 28, 22, grassDark);
        fillLvlRect(buf, bx - 7, 34, 22, 18, grassMid);
    }

    // 8. Große Vordergrund-Bäume ganz links und ganz rechts (wie im Bild)
    u16 barkMain = RGB5(15, 9, 4);
    u16 barkHigh = RGB5(20, 13, 6);
    u16 barkShad = RGB5(9, 5, 2);

    // Linker Baumstamm & Wurzeln
    fillLvlRect(buf, 0, 26, 26, 116, barkMain);
    fillLvlRect(buf, 20, 26, 6, 116, barkHigh);
    fillLvlRect(buf, 0, 26, 7, 116, barkShad);
    fillLvlRect(buf, 26, 124, 14, 18, barkMain);
    fillLvlRect(buf, 40, 134, 10, 8, barkMain);

    // Rechter Baumstamm & Wurzeln
    fillLvlRect(buf, 214, 26, 26, 116, barkMain);
    fillLvlRect(buf, 214, 26, 6, 116, barkHigh);
    fillLvlRect(buf, 233, 26, 7, 116, barkShad);
    fillLvlRect(buf, 200, 124, 14, 18, barkMain);
    fillLvlRect(buf, 190, 134, 10, 8, barkMain);

    // Blätterdach & Ranken oben links und rechts
    fillLvlRect(buf, 0, 0, 74, 42, grassDark);
    fillLvlRect(buf, 0, 0, 66, 34, grassMid);
    fillLvlRect(buf, 4, 4, 52, 22, grassLight);

    fillLvlRect(buf, 166, 0, 74, 42, grassDark);
    fillLvlRect(buf, 174, 0, 66, 34, grassMid);
    fillLvlRect(buf, 184, 4, 52, 22, grassLight);

    // Hängende Lianen
    int vines[6] = {34, 52, 64, 175, 190, 206};
    for (int i = 0; i < 6; i++) {
        fillLvlRect(buf, vines[i], 38, 2, 16 + (i % 3) * 6, grassMid);
    }

    // 9. Felsen & Büsche am Ufer
    u16 rockLight = RGB5(20, 21, 22);
    u16 rockDark  = RGB5(12, 13, 14);
    fillLvlRect(buf, 54, 130, 14, 10, rockDark);
    fillLvlRect(buf, 56, 130, 10, 6, rockLight);
    fillLvlRect(buf, 172, 130, 14, 10, rockDark);
    fillLvlRect(buf, 174, 130, 10, 6, rockLight);

    // 10. Steinweg & Grasboden unten (Y = 142 bis 160)
    u16 stoneBase = RGB5(22, 17, 10);
    u16 stoneTop  = RGB5(28, 23, 14);
    u16 stoneGap  = RGB5(12, 9, 5);

    fillLvlRect(buf, 0, 142, 240, 18, grassDark);
    fillLvlRect(buf, 0, 142, 240, 3, grassLight);
    // Gepflasterter Weg in der Mitte
    fillLvlRect(buf, 68, 142, 104, 18, stoneGap);
    for (int sx = 70; sx < 168; sx += 16) {
        fillLvlRect(buf, sx, 143, 14, 6, stoneTop);
        fillLvlRect(buf, sx + 2, 151, 14, 7, stoneBase);
    }
}

#endif
