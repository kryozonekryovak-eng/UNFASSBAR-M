
/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (UNFASSBAR M) */
#pragma once

#include "um.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int p;
    float v;
} um_set_t;

typedef enum {
    UM_BANK_KRYOZONE = 0,
    UM_BANK_GUTTER_TO_GLORY = 1
} um_bank_t;

typedef struct {
    const char *name;
    const char *category;
    const um_set_t *set;
    um_bank_t bank;
} um_preset_t;

#define UM_PRESETS_PER_BANK 90
#define UM_FACTORY_BANKS 2
#define UM_FACTORY_PRESETS (UM_PRESETS_PER_BANK * UM_FACTORY_BANKS)

extern const um_preset_t UM_PRESETS[];
extern const int UM_NPRESETS;

void um_preset_values(int i, float *out);

#ifdef __cplusplus
}
#endif
