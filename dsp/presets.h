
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

/* Factory sound banks */
enum {
    UM_BANK_KRYOZONE = 0,
    UM_BANK_GUTTER_TO_GLORY = 1
};

/* Existing three-field presets default to KRYOZONE.
   New presets can specify their bank as the fourth field. */
typedef struct {
    const char *name;
    const char *category;
    const um_set_t *set;
    int bank;
} um_preset_t;

extern const um_preset_t UM_PRESETS[];
extern const int UM_NPRESETS;

void um_preset_values(int i, float *out);

#ifdef __cplusplus
}
#endif
