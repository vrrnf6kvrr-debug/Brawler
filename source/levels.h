#ifndef LEVELS_H
#define LEVELS_H

#include <gba_types.h>
#include <gba_dma.h>
#include "stage_bg.h"

#define NUM_LEVELS 1

static inline void renderForestRiverStage(u16* buf) {
    dmaCopy(stage_bgBitmap, buf, 240 * 160 * 2);
}

#endif
