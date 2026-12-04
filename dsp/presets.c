
/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (UNFASSBAR M) */
#include "presets.h"

#define E { -1, 0 }
#define O1(p) P_OSC(0, OP_##p)
#define O2(p) P_OSC(1, OP_##p)
#define W1(tbl, wave, env) { O1(WT), tbl }, { O1(WAVE), wave }, { O1(ENVAMT), env }
#define W2(tbl, wave, env) { O2(WT), tbl }, { O2(WAVE), wave }, { O2(ENVAMT), env }
#define FENV(a, d, s, r) { P_FE_A, a }, { P_FE_D, d }, { P_FE_S, s }, { P_FE_R, r }
#define AENV(a, d, s, r) { P_AE_A, a }, { P_AE_D, d }, { P_AE_S, s }, { P_AE_R, r }
#define WENV4(t1, l1, t2, l2, t3, l3, t4, l4) { P_WE_T1, t1 }, { P_WE_L1, l1 }, { P_WE_T1 + 1, t2 }, { P_WE_L1 + 1, l2 }, \
    { P_WE_T1 + 2, t3 }, { P_WE_L1 + 2, l3 }, { P_WE_T1 + 3, t4 }, { P_WE_L1 + 3, l4 }
#define WREL(t5, l5) { P_WE_T1 + 4, t5 }, { P_WE_L1 + 4, l5 }, { P_WE_T1 + 5, 0 }, { P_WE_L1 + 5, l5 }, \
    { P_WE_T1 + 6, 0 }, { P_WE_L1 + 6, l5 }, { P_WE_T1 + 7, 0 }, { P_WE_L1 + 7, l5 }
#define FREE(t1, l1, t2, l2, t3, l3, t4, l4) { P_FR_T1, t1 }, { P_FR_L1, l1 }, { P_FR_T1 + 1, t2 }, { P_FR_L1 + 1, l2 }, \
    { P_FR_T1 + 2, t3 }, { P_FR_L1 + 2, l3 }, { P_FR_T1 + 3, t4 }, { P_FR_L1 + 3, l4 }
#define MODERN { P_OSCMODE, MODE_MODERN }
#define VIB { O1(PM_SRC), MS_LFO1 }, { O1(PM_CTRL), MC_WHEEL }, { O1(PM_AMT), 10 }, { O2(PM_SRC), MS_LFO1 }, { O2(PM_CTRL), MC_WHEEL }, { O2(PM_AMT), 10 }
#define ARP(mode, clk, pat, dir, rng) { P_AR_MODE, mode }, { P_AR_CLOCK, clk }, { P_AR_PATTERN, pat }, { P_AR_DIR, dir }, { P_AR_RANGE, rng }

static const um_set_t S_INIT[] = { E };

/* -------------------------------------------------------------------- PADS --- */
static const um_set_t S_MWPAD[] = {
    W1(72, 4, 38), W2(73, 10, 30), { O2(DETUNE), 9 }, { P_MIX_O1, 78 }, { P_MIX_O2, 70 }, { P_CUTOFF, 62 }, { P_RES, 18 },
    { P_F_ENVAMT, 10 }, FENV(70, 80, 70, 70), AENV(64, 70, 120, 76), WENV4(90, 127, 90, 60, 100, 100, 80, 80), WREL(90, 30), VIB, E };
static const um_set_t S_GLASSCHOIR[] = {
    MODERN, W1(26, 0, 50), W2(28, 6, 44), { O2(OCT), 1 }, { O2(DETUNE), 6 }, { P_MIX_O1, 80 }, { P_MIX_O2, 56 }, { P_CUTOFF, 74 },
    FENV(60, 70, 90, 70), AENV(60, 60, 116, 80), WENV4(80, 127, 86, 40, 86, 110, 86, 40), { P_WE_KEYOFF, 3 }, { P_WE_LOOPSTART, 1 },
    { P_WE_LOOP, 1 }, WREL(80, 0), VIB, E };
static const um_set_t S_DAWN[] = {
    W1(76, 20, 0), W2(77, 12, 0), { O2(DETUNE), 12 }, { P_MIX_O1, 76 }, { P_MIX_O2, 66 }, { O1(WM_SRC), MS_LFO2 }, { O1(WM_AMT), 22 },
    { O2(WM_SRC), MS_LFO2 }, { O2(WM_AMT), -18 }, { P_L2_RATE, 30 }, { P_L2_SHAPE, LS_TRI }, { P_CUTOFF, 66 }, { P_RES, 24 },
    AENV(58, 70, 118, 74), FENV(60, 70, 80, 70), { P_F_ENVAMT, 8 }, VIB, E };
static const um_set_t S_STRINGS[] = {
    MODERN, W1(80, 46, 0), W2(80, 52, 0), { O2(DETUNE), -10 }, { O1(DETUNE), 6 }, { P_MIX_O1, 74 }, { P_MIX_O2, 74 }, { P_CUTOFF, 40 },
    { P_F_ENVAMT, 22 }, FENV(70, 80, 60, 70), AENV(66, 60, 120, 74), { O1(WM_SRC), MS_LFO1 }, { O1(WM_AMT), 6 }, { P_L1_RATE, 54 }, VIB, E };
static const um_set_t S_FROZENCOMB[] = {
    MODERN, W1(88, 10, 0), W2(90, 30, 0), { O2(OCT), -1 }, { O2(DETUNE), 4 }, { P_MIX_O1, 76 }, { P_MIX_O2, 60 },
    { O1(WM_SRC), MS_FREEENV }, { O1(WM_AMT), 40 }, { O2(WM_SRC), MS_FREEENV }, { O2(WM_AMT), -36 },
    FREE(90, 63, 96, -40, 90, 50, 80, 0), { P_FR_LOOP, FL_LOOP }, { P_CUTOFF, 70 }, AENV(74, 70, 118, 84), E };
static const um_set_t S_DRIFT[] = {
    MODERN, W1(42, 0, 0), W2(46, 20, 0), { O2(DETUNE), 7 }, { P_MIX_O1, 70 }, { P_MIX_O2, 58 }, { O1(WM_SRC), MS_LFO2 }, { O1(WM_AMT), 40 },
    { O2(WM_SRC), MS_LFO1 }, { O2(WM_AMT), 30 }, { P_L1_RATE, 18 }, { P_L2_RATE, 12 }, { P_L1_SHAPE, LS_RANDOM }, { P_CUTOFF, 68 },
    AENV(80, 70, 120, 88), E };
static const um_set_t S_SLOWSCAN[] = {
    W1(58, 0, 60), W2(61, 0, 58), { O2(DETUNE), 10 }, { P_MIX_O1, 72 }, { P_MIX_O2, 64 }, { P_CUTOFF, 64 }, { P_RES, 20 },
    WENV4(108, 127, 108, 0, 108, 127, 108, 0), { P_WE_KEYOFF, 3 }, { P_WE_LOOPSTART, 0 }, { P_WE_LOOP, 1 }, WREL(90, 0),
    AENV(70, 70, 120, 82), E };

/* -------------------------------------------------------------------- KEYS --- */
static const um_set_t S_WAVEPIANO[] = {
    MODERN, W1(48, 0, 50), W2(49, 0, 30), { O2(DETUNE), 3 }, { P_MIX_O1, 80 }, { P_MIX_O2, 40 }, { O1(ENVVELO), 40 },
    WENV4(0, 70, 66, 10, 80, 0, 0, 0), { P_WE_KEYOFF, 2 }, WREL(40, 0), { P_CUTOFF, 78 }, AENV(0, 82, 0, 62), { P_A_VELO, 40 }, E };
static const um_set_t S_ORGAN[] = {
    W1(32, 10, 0), W2(33, 30, 0), { O2(OCT), 1 }, { P_MIX_O1, 76 }, { P_MIX_O2, 48 }, { P_CUTOFF, 90 }, AENV(0, 60, 127, 18),
    { P_A_VELO, 0 }, { O1(PM_SRC), MS_LFO1 }, { O1(PM_CTRL), MC_WHEEL }, { O1(PM_AMT), 14 }, { P_L1_RATE, 84 }, E };
static const um_set_t S_EPIANO[] = {
    MODERN, W1(49, 0, 40), W2(51, 0, 20), { O2(SEMI), 0 }, { O2(DETUNE), 4 }, { P_MIX_O1, 80 }, { P_MIX_O2, 30 }, { O1(ENVVELO), 50 },
    WENV4(0, 60, 54, 6, 60, 0, 0, 0), { P_WE_KEYOFF, 2 }, WREL(40, 0), { P_CUTOFF, 82 }, AENV(0, 86, 0, 60), { P_A_VELO, 40 },
    { P_PAN_MSRC, MS_LFO1 }, { P_PAN_MAMT, 24 }, { P_L1_RATE, 70 }, E };
static const um_set_t S_BELLS[] = {
    MODERN, W1(40, 30, -20), W2(44, 50, 0), { O2(OCT), 1 }, { O2(DETUNE), 9 }, { P_MIX_O1, 72 }, { P_MIX_O2, 50 },
    WENV4(0, 127, 80, 0, 0, 0, 0, 0), { P_WE_KEYOFF, 1 }, WREL(60, 0), { P_CUTOFF, 86 }, AENV(0, 96, 0, 92), E };
static const um_set_t S_HARPSI[] = {
    W1(9, 10, 26), W2(14, 0, 0), { O2(OCT), 1 }, { P_MIX_O1, 76 }, { P_MIX_O2, 44 }, WENV4(0, 127, 50, 0, 0, 0, 0, 0), { P_WE_KEYOFF, 1 },
    { P_CUTOFF, 54 }, { P_F_ENVAMT, 30 }, { P_F_KEY, 40 }, FENV(0, 58, 10, 50), AENV(0, 70, 0, 56), E };

/* -------------------------------------------------------------------- BASS --- */
static const um_set_t S_RESOBASS[] = {
    W1(1, 8, 44), W2(0, 4, 30), { O2(OCT), -1 }, { O1(OCT), -1 }, { O2(DETUNE), 5 }, { P_MIX_O1, 84 }, { P_MIX_O2, 74 },
    WENV4(0, 127, 44, 0, 0, 0, 0, 0), { P_WE_KEYOFF, 1 }, WREL(20, 0), { P_CUTOFF, 18 }, { P_RES, 46 }, { P_F_ENVAMT, 34 },
    FENV(0, 56, 20, 40), AENV(0, 64, 110, 30), E };
static const um_set_t S_SYNCBASS[] = {
    MODERN, { P_SYNC, 1 }, W1(0, 63, 0), W2(16, 63, 0), { O1(OCT), -1 }, { O2(OCT), -1 }, { O2(SEMI), 7 },
    { O2(PM_SRC), MS_VCFENV }, { O2(PM_CTRL), MC_MAX }, { O2(PM_AMT), 34 }, { P_MIX_O1, 30 }, { P_MIX_O2, 86 },
    { P_CUTOFF, 30 }, { P_RES, 28 }, { P_F_ENVAMT, 30 }, FENV(0, 58, 14, 40), AENV(0, 60, 116, 30), E };
static const um_set_t S_FOLDBASS[] = {
    MODERN, W1(64, 30, 30), W2(64, 0, 0), { O1(OCT), -1 }, { O2(OCT), -2 }, { P_MIX_O1, 80 }, { P_MIX_O2, 60 },
    WENV4(0, 127, 52, 10, 0, 10, 0, 10), { P_WE_KEYOFF, 2 }, WREL(30, 0), { P_CUTOFF, 48 }, { P_RES, 20 }, { P_F_ENVAMT, 14 },
    FENV(0, 60, 40, 40), AENV(0, 60, 116, 30), E };
static const um_set_t S_SUBWAVE[] = {
    MODERN, W1(80, 6, 0), W2(80, 0, 0), { O1(OCT), -1 }, { O2(OCT), -2 }, { P_MIX_O1, 64 }, { P_MIX_O2, 86 }, { P_CUTOFF, 36 },
    { P_F_ENVAMT, 18 }, FENV(0, 60, 30, 40), AENV(0, 60, 120, 28), { P_GLIDE, 1 }, { P_GLIDE_RATE, 30 }, { P_PLAYMODE, PM_LEGATO }, E };
static const um_set_t S_ASICGROWL[] = {
    { P_ASICBUG, 1 }, W1(2, 20, 24), W2(18, 10, 20), { O1(OCT), -1 }, { O2(OCT), -1 }, { O2(DETUNE), 14 }, { P_MIX_O1, 110 },
    { P_MIX_O2, 104 }, WENV4(0, 127, 60, 20, 0, 20, 0, 20), { P_WE_KEYOFF, 2 }, WREL(30, 0), { P_CUTOFF, 40 }, { P_RES, 30 },
    { P_F_ENVAMT, 20 }, FENV(0, 60, 40, 40), AENV(0, 60, 116, 30), { P_PLAYMODE, PM_LEGATO }, E };
static const um_set_t S_ACIDTABLE[] = {
    W1(13, 6, 20), { O1(OCT), -1 }, { P_MIX_O1, 90 }, WENV4(0, 127, 40, 0, 0, 0, 0, 0), { P_WE_KEYOFF, 1 }, { P_CUTOFF, 12 },
    { P_RES, 88 }, { P_F_ENVAMT, 40 }, { P_F_VELO, 30 }, FENV(0, 50, 4, 40), AENV(0, 60, 127, 26), { P_PLAYMODE, PM_LEGATO },
    { P_GLIDE, 1 }, { P_GLIDE_RATE, 34 }, E };

/* -------------------------------------------------------------------- LEADS --- */
static const um_set_t S_SYNCLEAD[] = {
    MODERN, { P_SYNC, 1 }, W1(0, 63, 0), W2(0, 63, 0), { O2(SEMI), 12 }, { O2(PM_SRC), MS_FREEENV }, { O2(PM_CTRL), MC_MAX },
    { O2(PM_AMT), 40 }, FREE(30, 63, 70, 20, 80, 10, 60, 0), { P_MIX_O1, 40 }, { P_MIX_O2, 84 }, { P_CUTOFF, 70 }, { P_RES, 14 },
    AENV(4, 70, 116, 44), { O1(PM_SRC), MS_LFO1 }, { O1(PM_CTRL), MC_WHEEL }, { O1(PM_AMT), 12 }, { P_PLAYMODE, PM_LEGATO },
    { P_GLIDE, 1 }, { P_GLIDE_RATE, 24 }, E };
static const um_set_t S_VOXLEAD[] = {
    MODERN, W1(25, 20, 0), W2(25, 26, 0), { O2(DETUNE), 8 }, { P_MIX_O1, 80 }, { P_MIX_O2, 64 }, { O1(WM_SRC), MS_LFO1 },
    { O1(WM_AMT), 16 }, { O2(WM_SRC), MS_LFO1 }, { O2(WM_AMT), 16 }, { P_L1_RATE, 66 }, { P_L1_DELAY, 70 }, { P_CUTOFF, 74 },
    AENV(10, 70, 116, 50), VIB, { P_PLAYMODE, PM_LEGATO }, { P_GLIDE, 1 }, { P_GLIDE_RATE, 30 }, E };
static const um_set_t S_RINGLEAD[] = {
    MODERN, W1(0, 63, 0), W2(48, 20, 0), { O2(SEMI), 7 }, { O2(DETUNE), 3 }, { P_MIX_O1, 66 }, { P_MIX_O2, 20 }, { P_MIX_RING, 74 },
    { P_CUTOFF, 68 }, { P_RES, 20 }, { P_F_ENVAMT, 10 }, FENV(0, 70, 60, 50), AENV(2, 70, 112, 46), VIB, { P_PLAYMODE, PM_LEGATO }, E };
static const um_set_t S_MONOGLIDE[] = {
    W1(80, 40, 0), W2(80, 44, 0), { O2(DETUNE), 6 }, { P_MIX_O1, 70 }, { P_MIX_O2, 70 }, { P_CUTOFF, 52 }, { P_RES, 24 },
    { P_F_ENVAMT, 20 }, FENV(0, 70, 60, 50), AENV(0, 70, 120, 44), { P_PLAYMODE, PM_UNISON }, { P_UNI_DETUNE, 30 },
    { P_GLIDE, 1 }, { P_GLIDE_RATE, 40 }, VIB, E };
static const um_set_t S_SCREAM[] = {
    { P_ASICBUG, 1 }, W1(20, 30, 20), W2(10, 20, 0), { O2(SEMI), 12 }, { P_MIX_O1, 104 }, { P_MIX_O2, 92 },
    WENV4(0, 127, 70, 40, 0, 40, 0, 40), { P_WE_KEYOFF, 2 }, WREL(30, 0), { P_CUTOFF, 62 }, { P_RES, 30 }, AENV(0, 70, 116, 40), VIB,
    { P_PLAYMODE, PM_LEGATO }, { P_GLIDE, 1 }, { P_GLIDE_RATE, 20 }, E };

/* -------------------------------------------------------------------- ARPS, PLUCKS --- */
static const um_set_t S_PLUCK[] = {
    MODERN, W1(75, 0, 50), W2(74, 0, 40), { O2(DETUNE), 8 }, { P_MIX_O1, 80 }, { P_MIX_O2, 60 }, WENV4(0, 127, 46, 0, 0, 0, 0, 0),
    { P_WE_KEYOFF, 1 }, WREL(30, 0), { P_CUTOFF, 48 }, { P_F_ENVAMT, 30 }, FENV(0, 54, 0, 50), AENV(0, 66, 0, 60), E };
static const um_set_t S_ARPSEQ[] = {
    W1(3, 10, 40), W2(5, 20, 20), { O2(DETUNE), 6 }, { P_MIX_O1, 80 }, { P_MIX_O2, 54 }, WENV4(0, 127, 44, 0, 0, 0, 0, 0),
    { P_WE_KEYOFF, 1 }, { P_CUTOFF, 34 }, { P_RES, 50 }, { P_F_ENVAMT, 30 }, FENV(0, 50, 0, 40), AENV(0, 56, 0, 44),
    ARP(AM_NORMAL, 12, 2, AD_UP, 2), E };
static const um_set_t S_CHORDARP[] = {
    MODERN, W1(81, 30, 30), W2(83, 20, 20), { O2(DETUNE), 8 }, { P_MIX_O1, 70 }, { P_MIX_O2, 60 }, WENV4(0, 127, 40, 0, 0, 0, 0, 0),
    { P_WE_KEYOFF, 1 }, { P_CUTOFF, 52 }, { P_F_ENVAMT, 20 }, FENV(0, 50, 10, 40), AENV(0, 58, 0, 46), ARP(AM_NORMAL, 11, 3, AD_CHORD, 2), E };
static const um_set_t S_STEPTABLE[] = {
    W1(78, 0, 60), WENV4(0, 0, 54, 127, 0, 127, 0, 127), { P_WE_KEYOFF, 2 }, { P_MIX_O1, 84 }, { P_CUTOFF, 58 }, { P_RES, 30 },
    AENV(0, 60, 0, 40), ARP(AM_NORMAL, 12, 6, AD_ALTUP, 3), E };
static const um_set_t S_BERLIN[] = {
    W1(0, 0, 40), W2(16, 10, 0), { O1(OCT), -1 }, { O2(OCT), -1 }, { O2(DETUNE), 6 }, { P_MIX_O1, 84 }, { P_MIX_O2, 60 },
    WENV4(0, 127, 40, 0, 0, 0, 0, 0), { P_WE_KEYOFF, 1 }, { P_CUTOFF, 18 }, { P_RES, 60 }, { P_F_ENVAMT, 36 }, FENV(0, 50, 0, 40),
    AENV(0, 54, 0, 40), ARP(AM_HOLD, 9, 0, AD_UP, 1), E };

/* -------------------------------------------------------------------- FX, DRUMS --- */
static const um_set_t S_LASER[] = {
    MODERN, W1(17, 60, -60), { O1(OCT), 1 }, { O1(PM_SRC), MS_VCFENV }, { O1(PM_CTRL), MC_MAX }, { O1(PM_AMT), 50 }, { P_MIX_O1, 90 },
    WENV4(0, 127, 60, 0, 0, 0, 0, 0), { P_WE_KEYOFF, 1 }, FENV(0, 66, 0, 60), { P_CUTOFF, 88 }, AENV(0, 70, 0, 60), E };
static const um_set_t S_NOISESTORM[] = {
    { P_MIX_O1, 0 }, { P_MIX_NOISE, 96 }, { P_CUTOFF, 38 }, { P_RES, 96 }, { P_F_MSRC, MS_LFO1 }, { P_F_MAMT, 40 }, { P_L1_RATE, 30 },
    { P_L1_SHAPE, LS_RANDOM }, { P_PAN_MSRC, MS_LFO2 }, { P_PAN_MAMT, 50 }, { P_L2_RATE, 50 }, AENV(70, 70, 120, 80), E };
static const um_set_t S_METALHIT[] = {
    MODERN, W1(45, 40, 0), W2(43, 30, 0), { O2(SEMI), 5 }, { O2(DETUNE), 20 }, { P_MIX_O1, 50 }, { P_MIX_O2, 40 }, { P_MIX_RING, 70 },
    { P_MIX_NOISE, 20 }, { P_CUTOFF, 82 }, AENV(0, 76, 0, 70), E };
static const um_set_t S_KICK[] = {
    MODERN, W1(0, 61, 0), { O1(OCT), -2 }, { O1(PM_SRC), MS_VCFENV }, { O1(PM_CTRL), MC_MAX }, { O1(PM_AMT), 46 }, FENV(0, 40, 0, 40),
    { P_MIX_O1, 100 }, { P_CUTOFF, 78 }, AENV(0, 56, 0, 50), { P_A_VELO, 30 }, E };
static const um_set_t S_ZAP[] = {
    MODERN, W1(52, 60, -60), WENV4(0, 127, 30, 0, 0, 0, 0, 0), { P_WE_KEYOFF, 1 }, { O1(PM_SRC), MS_WAVEENV }, { O1(PM_CTRL), MC_MAX },
    { O1(PM_AMT), 40 }, { P_MIX_O1, 90 }, { P_CUTOFF, 88 }, AENV(0, 50, 0, 40), E };
static const um_set_t S_TOYBOX[] = {
    W1(0, 62, 0), W2(40, 20, 0), { O1(OCT), 1 }, { O2(OCT), 2 }, { P_MIX_O1, 64 }, { P_MIX_O2, 40 }, { P_CUTOFF, 78 },
    AENV(0, 74, 0, 70), E };

/* =========================================================
   NEW SOUNDS - BANK 1: KRYOZONE
   ========================================================= */
static const um_set_t S_CRYSTAL_MOTION[] = {
    W1(72, 68, 35), W2(40, 42, 20), { P_MIX_O1, 90 }, { P_MIX_O2, 55 }, { P_CUTOFF, 82 },
    FENV(75, 90, 85, 110), AENV(80, 100, 90, 120), E };
static const um_set_t S_NIGHT_DRIVE[] = {
    W1(80, 35, 15), W2(16, 72, 25), { O1(OCT), -1 }, { P_MIX_O1, 90 }, { P_MIX_O2, 65 }, { P_CUTOFF, 65 },
    FENV(5, 75, 70, 90), AENV(5, 55, 85, 75), E };
static const um_set_t S_VAPOR_TRAIL[] = {
    W1(88, 60, 45), W2(72, 28, 35), { P_MIX_O1, 75 }, { P_MIX_O2, 80 }, { P_CUTOFF, 90 },
    FENV(90, 100, 90, 120), AENV(95, 110, 100, 125), E };
static const um_set_t S_IRON_HEART[] = {
    W1(40, 75, 15), W2(48, 55, 10), { O1(OCT), -1 }, { O2(OCT), -1 }, { P_MIX_O1, 100 }, { P_MIX_O2, 70 }, { P_CUTOFF, 72 },
    FENV(0, 65, 80, 65), AENV(0, 45, 100, 55), E };
static const um_set_t S_POLARITY[] = {
    W1(8, 45, 40), W2(64, 70, 35), { P_MIX_O1, 85 }, { P_MIX_O2, 85 }, { P_CUTOFF, 88 },
    FENV(65, 85, 75, 100), AENV(70, 90, 90, 110), E };

/* =========================================================
   NEW SOUNDS - BANK 2: GUTTER TO GLORY
   ========================================================= */
static const um_set_t S_ALTAR_FIRE[] = {
    W1(32, 45, 25), W2(24, 65, 35), { P_MIX_O1, 90 }, { P_MIX_O2, 75 }, { P_CUTOFF, 80 },
    FENV(55, 80, 85, 100), AENV(65, 95, 100, 115), E };
static const um_set_t S_GUTTER_HALO[] = {
    W1(72, 35, 30), W2(88, 75, 40), { P_MIX_O1, 85 }, { P_MIX_O2, 70 }, { P_CUTOFF, 75 },
    FENV(85, 100, 90, 120), AENV(90, 110, 100, 125), E };
static const um_set_t S_FLOOD_THIS_PLACE[] = {
    W1(24, 60, 50), W2(80, 45, 45), { P_MIX_O1, 80 }, { P_MIX_O2, 90 }, { P_CUTOFF, 92 },
    FENV(100, 110, 100, 125), AENV(110, 120, 100, 130), E };
static const um_set_t S_BREAKING_FREE[] = {
    W1(56, 70, 35), W2(16, 55, 25), { P_MIX_O1, 95 }, { P_MIX_O2, 65 }, { P_CUTOFF, 85 },
    FENV(20, 85, 90, 100), AENV(15, 75, 100, 90), E };
static const um_set_t S_GLORY_RISE[] = {
    W1(32, 70, 45), W2(72, 55, 40), { P_MIX_O1, 90 }, { P_MIX_O2, 90 }, { P_CUTOFF, 95 },
    FENV(100, 100, 100, 125), AENV(110, 115, 100, 130), E };

/* =========================================================
   FACTORY PRESET LIST
   Original 35 presets retained in their original positions.
   ========================================================= */
const um_preset_t UM_PRESETS[] = {
    { "INIT SOUND", "Init", S_INIT },
    { "WELLENSALAT PAD", "Pad", S_MWPAD },
    { "GLASS CHOIR", "Pad", S_GLASSCHOIR },
    { "DIGITAL DAWN", "Pad", S_DAWN },
    { "STACKED STRINGS", "Pad", S_STRINGS },
    { "FROZEN COMB", "Pad", S_FROZENCOMB },
    { "SPECTRAL DRIFT", "Pad", S_DRIFT },
    { "SLOW SCAN", "Pad", S_SLOWSCAN },
    { "WAVE PIANO", "Keys", S_WAVEPIANO },
    { "DRAWBAR ORGAN", "Keys", S_ORGAN },
    { "TINE PIANO", "Keys", S_EPIANO },
    { "BELL TOWER", "Keys", S_BELLS },
    { "8-BIT HARPSI", "Keys", S_HARPSI },
    { "RESO BASS", "Bass", S_RESOBASS },
    { "SYNC BASS", "Bass", S_SYNCBASS },
    { "FOLD BASS", "Bass", S_FOLDBASS },
    { "SUB WAVE", "Bass", S_SUBWAVE },
    { "ASIC GROWL", "Bass", S_ASICGROWL },
    { "ACID TABLE", "Bass", S_ACIDTABLE },
    { "SYNC LEAD", "Lead", S_SYNCLEAD },
    { "VOX LEAD", "Lead", S_VOXLEAD },
    { "RING LEAD", "Lead", S_RINGLEAD },
    { "UNISON GLIDE", "Lead", S_MONOGLIDE },
    { "8-BIT SCREAM", "Lead", S_SCREAM },
    { "DIGI PLUCK", "Arp", S_PLUCK },
    { "ARP SEQUENCE", "Arp", S_ARPSEQ },
    { "CHORD ARP", "Arp", S_CHORDARP },
    { "STEP TABLE", "Arp", S_STEPTABLE },
    { "BERLIN WAVES", "Arp", S_BERLIN },
    { "LASER SCAN", "FX", S_LASER },
    { "NOISE STORM", "FX", S_NOISESTORM },
    { "METAL HIT", "FX", S_METALHIT },
    { "WAVE KICK", "FX", S_KICK },
    { "FM ZAP", "FX", S_ZAP },
    { "TOY BOX", "FX", S_TOYBOX },

    /* BANK 1 - KRYOZONE */
    { "CRYSTAL MOTION", "Pad", S_CRYSTAL_MOTION, UM_BANK_KRYOZONE },
    { "NIGHT DRIVE", "Bass", S_NIGHT_DRIVE, UM_BANK_KRYOZONE },
    { "VAPOR TRAIL", "Pad", S_VAPOR_TRAIL, UM_BANK_KRYOZONE },
    { "IRON HEART", "Bass", S_IRON_HEART, UM_BANK_KRYOZONE },
    { "POLARITY", "Lead", S_POLARITY, UM_BANK_KRYOZONE },

    /* BANK 2 - GUTTER TO GLORY */
    { "ALTAR FIRE", "Pad", S_ALTAR_FIRE, UM_BANK_GUTTER_TO_GLORY },
    { "GUTTER HALO", "Pad", S_GUTTER_HALO, UM_BANK_GUTTER_TO_GLORY },
    { "FLOOD THIS PLACE", "Pad", S_FLOOD_THIS_PLACE, UM_BANK_GUTTER_TO_GLORY },
    { "BREAKING FREE", "Lead", S_BREAKING_FREE, UM_BANK_GUTTER_TO_GLORY },
    { "GLORY RISE", "Pad", S_GLORY_RISE, UM_BANK_GUTTER_TO_GLORY }
};

const int UM_NPRESETS = (int)(sizeof UM_PRESETS / sizeof UM_PRESETS[0]);

void um_preset_values(int i, float *out)
{
    for (int p = 0; p < UM_NPARAM; p++)
        out[p] = (float)um_param_info(p)->def;

    if (i < 0 || i >= UM_NPRESETS)
        return;

    for (const um_set_t *s = UM_PRESETS[i].set; s->p >= 0; s++)
        out[s->p] = s->v;
}
