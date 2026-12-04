/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (UNFASSBAR M) */
/* The factory sounds: each INIT with what it changes, in the instrument's own units. The wavetables by family:
 * RESO 0-7, PULSE 8-15, SYNC 16-23, VOX 24-31, ORGAN 32-39, METAL 40-47, FM 48-55, PD 56-63, FOLD 64-71,
 * DIGITAL 72-79, STACK 80-87, COMB 88-95. Cutoff on the hardware's scale: 50 is C6 (1046.5 Hz). */
#include "presets.h"

#define E { -1, 0 }
#define O1(p) P_OSC(0, OP_##p)
#define O2(p) P_OSC(1, OP_##p)
#define W1(tbl, wave, env) { O1(WT), tbl }, { O1(WAVE), wave }, { O1(ENVAMT), env }
#define W2(tbl, wave, env) { O2(WT), tbl }, { O2(WAVE), wave }, { O2(ENVAMT), env }
#define FENV(a, d, s, r) { P_FE_A, a }, { P_FE_D, d }, { P_FE_S, s }, { P_FE_R, r }
#define AENV(a, d, s, r) { P_AE_A, a }, { P_AE_D, d }, { P_AE_S, s }, { P_AE_R, r }
/* the WAVE envelope: four points to the key off point (the rest falls back to level 4's place) */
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
static const um_set_t S_MWPAD[] = {   /* the classic: two stepped digital tables a hair apart, the wave envelope scanning slowly */
    W1(72, 4, 38), W2(73, 10, 30), { O2(DETUNE), 9 }, { P_MIX_O1, 78 }, { P_MIX_O2, 70 }, { P_CUTOFF, 62 }, { P_RES, 18 },
    { P_F_ENVAMT, 10 }, FENV(70, 80, 70, 70), AENV(64, 70, 120, 76), WENV4(90, 127, 90, 60, 100, 100, 80, 80), WREL(90, 30), VIB, E };
static const um_set_t S_GLASSCHOIR[] = {   /* vowels, the wave envelope looping between two of them */
    MODERN, W1(26, 0, 50), W2(28, 6, 44), { O2(OCT), 1 }, { O2(DETUNE), 6 }, { P_MIX_O1, 80 }, { P_MIX_O2, 56 }, { P_CUTOFF, 74 },
    FENV(60, 70, 90, 70), AENV(60, 60, 116, 80), WENV4(80, 127, 86, 40, 86, 110, 86, 40), { P_WE_KEYOFF, 3 }, { P_WE_LOOPSTART, 1 },
    { P_WE_LOOP, 1 }, WREL(80, 0), VIB, E };
static const um_set_t S_DAWN[] = {   /* a table that steps (DIGITAL 5), LFO 2 walking it */
    W1(76, 20, 0), W2(77, 12, 0), { O2(DETUNE), 12 }, { P_MIX_O1, 76 }, { P_MIX_O2, 66 }, { O1(WM_SRC), MS_LFO2 }, { O1(WM_AMT), 22 },
    { O2(WM_SRC), MS_LFO2 }, { O2(WM_AMT), -18 }, { P_L2_RATE, 30 }, { P_L2_SHAPE, LS_TRI }, { P_CUTOFF, 66 }, { P_RES, 24 },
    AENV(58, 70, 118, 74), FENV(60, 70, 80, 70), { P_F_ENVAMT, 8 }, VIB, E };
static const um_set_t S_STRINGS[] = {   /* harmonics stacking, a slow filter swell */
    MODERN, W1(80, 46, 0), W2(80, 52, 0), { O2(DETUNE), -10 }, { O1(DETUNE), 6 }, { P_MIX_O1, 74 }, { P_MIX_O2, 74 }, { P_CUTOFF, 40 },
    { P_F_ENVAMT, 22 }, FENV(70, 80, 60, 70), AENV(66, 60, 120, 74), { O1(WM_SRC), MS_LFO1 }, { O1(WM_AMT), 6 }, { P_L1_RATE, 54 }, VIB, E };
static const um_set_t S_FROZENCOMB[] = {   /* notches drifting through a saw, the free envelope looping */
    MODERN, W1(88, 10, 0), W2(90, 30, 0), { O2(OCT), -1 }, { O2(DETUNE), 4 }, { P_MIX_O1, 76 }, { P_MIX_O2, 60 },
    { O1(WM_SRC), MS_FREEENV }, { O1(WM_AMT), 40 }, { O2(WM_SRC), MS_FREEENV }, { O2(WM_AMT), -36 },
    FREE(90, 63, 96, -40, 90, 50, 80, 0), { P_FR_LOOP, FL_LOOP }, { P_CUTOFF, 70 }, AENV(74, 70, 118, 84), E };
static const um_set_t S_DRIFT[] = {   /* partials sliding up and down, very slowly */
    MODERN, W1(42, 0, 0), W2(46, 20, 0), { O2(DETUNE), 7 }, { P_MIX_O1, 70 }, { P_MIX_O2, 58 }, { O1(WM_SRC), MS_LFO2 }, { O1(WM_AMT), 40 },
    { O2(WM_SRC), MS_LFO1 }, { O2(WM_AMT), 30 }, { P_L1_RATE, 18 }, { P_L2_RATE, 12 }, { P_L1_SHAPE, LS_RANDOM }, { P_CUTOFF, 68 },
    AENV(80, 70, 120, 88), E };
static const um_set_t S_SLOWSCAN[] = {   /* the wave envelope crossing a whole PD table and back */
    W1(58, 0, 60), W2(61, 0, 58), { O2(DETUNE), 10 }, { P_MIX_O1, 72 }, { P_MIX_O2, 64 }, { P_CUTOFF, 64 }, { P_RES, 20 },
    WENV4(108, 127, 108, 0, 108, 127, 108, 0), { P_WE_KEYOFF, 3 }, { P_WE_LOOPSTART, 0 }, { P_WE_LOOP, 1 }, WREL(90, 0),
    AENV(70, 70, 120, 82), E };

/* -------------------------------------------------------------------- KEYS --- */
static const um_set_t S_WAVEPIANO[] = {   /* FM: bright at the strike, the wave envelope closing it */
    MODERN, W1(48, 0, 50), W2(49, 0, 30), { O2(DETUNE), 3 }, { P_MIX_O1, 80 }, { P_MIX_O2, 40 }, { O1(ENVVELO), 40 },
    WENV4(0, 70, 66, 10, 80, 0, 0, 0), { P_WE_KEYOFF, 2 }, WREL(40, 0), { P_CUTOFF, 78 }, AENV(0, 82, 0, 62), { P_A_VELO, 40 }, E };
static const um_set_t S_ORGAN[] = {   /* drawbars, the old way */
    W1(32, 10, 0), W2(33, 30, 0), { O2(OCT), 1 }, { P_MIX_O1, 76 }, { P_MIX_O2, 48 }, { P_CUTOFF, 90 }, AENV(0, 60, 127, 18),
    { P_A_VELO, 0 }, { O1(PM_SRC), MS_LFO1 }, { O1(PM_CTRL), MC_WHEEL }, { O1(PM_AMT), 14 }, { P_L1_RATE, 84 }, E };
static const um_set_t S_EPIANO[] = {   /* a tine: FM with a fast decaying index */
    MODERN, W1(49, 0, 40), W2(51, 0, 20), { O2(SEMI), 0 }, { O2(DETUNE), 4 }, { P_MIX_O1, 80 }, { P_MIX_O2, 30 }, { O1(ENVVELO), 50 },
    WENV4(0, 60, 54, 6, 60, 0, 0, 0), { P_WE_KEYOFF, 2 }, WREL(40, 0), { P_CUTOFF, 82 }, AENV(0, 86, 0, 60), { P_A_VELO, 40 },
    { P_PAN_MSRC, MS_LFO1 }, { P_PAN_MAMT, 24 }, { P_L1_RATE, 70 }, E };
static const um_set_t S_BELLS[] = {   /* clustered partials, a long ring */
    MODERN, W1(40, 30, -20), W2(44, 50, 0), { O2(OCT), 1 }, { O2(DETUNE), 9 }, { P_MIX_O1, 72 }, { P_MIX_O2, 50 },
    WENV4(0, 127, 80, 0, 0, 0, 0, 0), { P_WE_KEYOFF, 1 }, WREL(60, 0), { P_CUTOFF, 86 }, AENV(0, 96, 0, 92), E };
static const um_set_t S_HARPSI[] = {   /* 8-bit pulses, plucked */
    W1(9, 10, 26), W2(14, 0, 0), { O2(OCT), 1 }, { P_MIX_O1, 76 }, { P_MIX_O2, 44 }, WENV4(0, 127, 50, 0, 0, 0, 0, 0), { P_WE_KEYOFF, 1 },
    { P_CUTOFF, 54 }, { P_F_ENVAMT, 30 }, { P_F_KEY, 40 }, FENV(0, 58, 10, 50), AENV(0, 70, 0, 56), E };

/* -------------------------------------------------------------------- BASS --- */
static const um_set_t S_RESOBASS[] = {   /* the RESO table's peak sweeping down with the note, the ladder behind it */
    W1(1, 8, 44), W2(0, 4, 30), { O2(OCT), -1 }, { O1(OCT), -1 }, { O2(DETUNE), 5 }, { P_MIX_O1, 84 }, { P_MIX_O2, 74 },
    WENV4(0, 127, 44, 0, 0, 0, 0, 0), { P_WE_KEYOFF, 1 }, WREL(20, 0), { P_CUTOFF, 18 }, { P_RES, 46 }, { P_F_ENVAMT, 34 },
    FENV(0, 56, 20, 40), AENV(0, 64, 110, 30), E };
static const um_set_t S_SYNCBASS[] = {   /* hard sync (MODERN), the slave's pitch on the VCF envelope */
    MODERN, { P_SYNC, 1 }, W1(0, 63, 0), W2(16, 63, 0), { O1(OCT), -1 }, { O2(OCT), -1 }, { O2(SEMI), 7 },
    { O2(PM_SRC), MS_VCFENV }, { O2(PM_CTRL), MC_MAX }, { O2(PM_AMT), 34 }, { P_MIX_O1, 30 }, { P_MIX_O2, 86 },
    { P_CUTOFF, 30 }, { P_RES, 28 }, { P_F_ENVAMT, 30 }, FENV(0, 58, 14, 40), AENV(0, 60, 116, 30), E };
static const um_set_t S_FOLDBASS[] = {   /* a wavefolder closing as the note dies */
    MODERN, W1(64, 30, 30), W2(64, 0, 0), { O1(OCT), -1 }, { O2(OCT), -2 }, { P_MIX_O1, 80 }, { P_MIX_O2, 60 },
    WENV4(0, 127, 52, 10, 0, 10, 0, 10), { P_WE_KEYOFF, 2 }, WREL(30, 0), { P_CUTOFF, 48 }, { P_RES, 20 }, { P_F_ENVAMT, 14 },
    FENV(0, 60, 40, 40), AENV(0, 60, 116, 30), E };
static const um_set_t S_SUBWAVE[] = {   /* a round sub under a touch of a stacked wave */
    MODERN, W1(80, 6, 0), W2(80, 0, 0), { O1(OCT), -1 }, { O2(OCT), -2 }, { P_MIX_O1, 64 }, { P_MIX_O2, 86 }, { P_CUTOFF, 36 },
    { P_F_ENVAMT, 18 }, FENV(0, 60, 30, 40), AENV(0, 60, 120, 28), { P_GLIDE, 1 }, { P_GLIDE_RATE, 30 }, { P_PLAYMODE, PM_LEGATO }, E };
static const um_set_t S_ASICGROWL[] = {   /* CLASSIC with the ASIC bug: both oscillators hot, the sum wrapping */
    { P_ASICBUG, 1 }, W1(2, 20, 24), W2(18, 10, 20), { O1(OCT), -1 }, { O2(OCT), -1 }, { O2(DETUNE), 14 }, { P_MIX_O1, 110 },
    { P_MIX_O2, 104 }, WENV4(0, 127, 60, 20, 0, 20, 0, 20), { P_WE_KEYOFF, 2 }, WREL(30, 0), { P_CUTOFF, 40 }, { P_RES, 30 },
    { P_F_ENVAMT, 20 }, FENV(0, 60, 40, 40), AENV(0, 60, 116, 30), { P_PLAYMODE, PM_LEGATO }, E };
static const um_set_t S_ACIDTABLE[] = {   /* a resonant pulse table, the arp's sixteenths, glide in between */
    W1(13, 6, 20), { O1(OCT), -1 }, { P_MIX_O1, 90 }, WENV4(0, 127, 40, 0, 0, 0, 0, 0), { P_WE_KEYOFF, 1 }, { P_CUTOFF, 12 },
    { P_RES, 88 }, { P_F_ENVAMT, 40 }, { P_F_VELO, 30 }, FENV(0, 50, 4, 40), AENV(0, 60, 127, 26), { P_PLAYMODE, PM_LEGATO },
    { P_GLIDE, 1 }, { P_GLIDE_RATE, 34 }, E };

/* -------------------------------------------------------------------- LEADS --- */
static const um_set_t S_SYNCLEAD[] = {   /* the slave swept by the free envelope, vibrato on the wheel */
    MODERN, { P_SYNC, 1 }, W1(0, 63, 0), W2(0, 63, 0), { O2(SEMI), 12 }, { O2(PM_SRC), MS_FREEENV }, { O2(PM_CTRL), MC_MAX },
    { O2(PM_AMT), 40 }, FREE(30, 63, 70, 20, 80, 10, 60, 0), { P_MIX_O1, 40 }, { P_MIX_O2, 84 }, { P_CUTOFF, 70 }, { P_RES, 14 },
    AENV(4, 70, 116, 44), { O1(PM_SRC), MS_LFO1 }, { O1(PM_CTRL), MC_WHEEL }, { O1(PM_AMT), 12 }, { P_PLAYMODE, PM_LEGATO },
    { P_GLIDE, 1 }, { P_GLIDE_RATE, 24 }, E };
static const um_set_t S_VOXLEAD[] = {   /* a voice: LFO 1 on the vowel, delayed */
    MODERN, W1(25, 20, 0), W2(25, 26, 0), { O2(DETUNE), 8 }, { P_MIX_O1, 80 }, { P_MIX_O2, 64 }, { O1(WM_SRC), MS_LFO1 },
    { O1(WM_AMT), 16 }, { O2(WM_SRC), MS_LFO1 }, { O2(WM_AMT), 16 }, { P_L1_RATE, 66 }, { P_L1_DELAY, 70 }, { P_CUTOFF, 74 },
    AENV(10, 70, 116, 50), VIB, { P_PLAYMODE, PM_LEGATO }, { P_GLIDE, 1 }, { P_GLIDE_RATE, 30 }, E };
static const um_set_t S_RINGLEAD[] = {   /* ring modulation (MODERN): metal on a lead */
    MODERN, W1(0, 63, 0), W2(48, 20, 0), { O2(SEMI), 7 }, { O2(DETUNE), 3 }, { P_MIX_O1, 66 }, { P_MIX_O2, 20 }, { P_MIX_RING, 74 },
    { P_CUTOFF, 68 }, { P_RES, 20 }, { P_F_ENVAMT, 10 }, FENV(0, 70, 60, 50), AENV(2, 70, 112, 46), VIB, { P_PLAYMODE, PM_LEGATO }, E };
static const um_set_t S_MONOGLIDE[] = {   /* unison: every voice on the note, spread */
    W1(80, 40, 0), W2(80, 44, 0), { O2(DETUNE), 6 }, { P_MIX_O1, 70 }, { P_MIX_O2, 70 }, { P_CUTOFF, 52 }, { P_RES, 24 },
    { P_F_ENVAMT, 20 }, FENV(0, 70, 60, 50), AENV(0, 70, 120, 44), { P_PLAYMODE, PM_UNISON }, { P_UNI_DETUNE, 30 },
    { P_GLIDE, 1 }, { P_GLIDE_RATE, 40 }, VIB, E };
static const um_set_t S_SCREAM[] = {   /* 8-bit, the ASIC bug on a lead */
    { P_ASICBUG, 1 }, W1(20, 30, 20), W2(10, 20, 0), { O2(SEMI), 12 }, { P_MIX_O1, 104 }, { P_MIX_O2, 92 },
    WENV4(0, 127, 70, 40, 0, 40, 0, 40), { P_WE_KEYOFF, 2 }, WREL(30, 0), { P_CUTOFF, 62 }, { P_RES, 30 }, AENV(0, 70, 116, 40), VIB,
    { P_PLAYMODE, PM_LEGATO }, { P_GLIDE, 1 }, { P_GLIDE_RATE, 20 }, E };

/* -------------------------------------------------------------------- ARPS, PLUCKS --- */
static const um_set_t S_PLUCK[] = {   /* a digital pluck, the wave envelope's snap */
    MODERN, W1(75, 0, 50), W2(74, 0, 40), { O2(DETUNE), 8 }, { P_MIX_O1, 80 }, { P_MIX_O2, 60 }, WENV4(0, 127, 46, 0, 0, 0, 0, 0),
    { P_WE_KEYOFF, 1 }, WREL(30, 0), { P_CUTOFF, 48 }, { P_F_ENVAMT, 30 }, FENV(0, 54, 0, 50), AENV(0, 66, 0, 60), E };
static const um_set_t S_ARPSEQ[] = {   /* the arp: up two octaves, sixteenths, pattern 2 */
    W1(3, 10, 40), W2(5, 20, 20), { O2(DETUNE), 6 }, { P_MIX_O1, 80 }, { P_MIX_O2, 54 }, WENV4(0, 127, 44, 0, 0, 0, 0, 0),
    { P_WE_KEYOFF, 1 }, { P_CUTOFF, 34 }, { P_RES, 50 }, { P_F_ENVAMT, 30 }, FENV(0, 50, 0, 40), AENV(0, 56, 0, 44),
    ARP(AM_NORMAL, 12, 2, AD_UP, 2), E };
static const um_set_t S_CHORDARP[] = {   /* CHORD: the held keys at once, up the octaves */
    MODERN, W1(81, 30, 30), W2(83, 20, 20), { O2(DETUNE), 8 }, { P_MIX_O1, 70 }, { P_MIX_O2, 60 }, WENV4(0, 127, 40, 0, 0, 0, 0, 0),
    { P_WE_KEYOFF, 1 }, { P_CUTOFF, 52 }, { P_F_ENVAMT, 20 }, FENV(0, 50, 10, 40), AENV(0, 58, 0, 46), ARP(AM_NORMAL, 11, 3, AD_CHORD, 2), E };
static const um_set_t S_STEPTABLE[] = {   /* a stepping DIGITAL table under an arp in pattern 6 */
    W1(78, 0, 60), WENV4(0, 0, 54, 127, 0, 127, 0, 127), { P_WE_KEYOFF, 2 }, { P_MIX_O1, 84 }, { P_CUTOFF, 58 }, { P_RES, 30 },
    AENV(0, 60, 0, 40), ARP(AM_NORMAL, 12, 6, AD_ALTUP, 3), E };
static const um_set_t S_BERLIN[] = {   /* a sequencer bass in eighths, held: HOLD */
    W1(0, 0, 40), W2(16, 10, 0), { O1(OCT), -1 }, { O2(OCT), -1 }, { O2(DETUNE), 6 }, { P_MIX_O1, 84 }, { P_MIX_O2, 60 },
    WENV4(0, 127, 40, 0, 0, 0, 0, 0), { P_WE_KEYOFF, 1 }, { P_CUTOFF, 18 }, { P_RES, 60 }, { P_F_ENVAMT, 36 }, FENV(0, 50, 0, 40),
    AENV(0, 54, 0, 40), ARP(AM_HOLD, 9, 0, AD_UP, 1), E };

/* -------------------------------------------------------------------- FX, DRUMS --- */
static const um_set_t S_LASER[] = {   /* the wave envelope and the pitch down together */
    MODERN, W1(17, 60, -60), { O1(OCT), 1 }, { O1(PM_SRC), MS_VCFENV }, { O1(PM_CTRL), MC_MAX }, { O1(PM_AMT), 50 }, { P_MIX_O1, 90 },
    WENV4(0, 127, 60, 0, 0, 0, 0, 0), { P_WE_KEYOFF, 1 }, FENV(0, 66, 0, 60), { P_CUTOFF, 88 }, AENV(0, 70, 0, 60), E };
static const um_set_t S_NOISESTORM[] = {   /* noise through a resonant filter, LFOs moving it */
    { P_MIX_O1, 0 }, { P_MIX_NOISE, 96 }, { P_CUTOFF, 38 }, { P_RES, 96 }, { P_F_MSRC, MS_LFO1 }, { P_F_MAMT, 40 }, { P_L1_RATE, 30 },
    { P_L1_SHAPE, LS_RANDOM }, { P_PAN_MSRC, MS_LFO2 }, { P_PAN_MAMT, 50 }, { P_L2_RATE, 50 }, AENV(70, 70, 120, 80), E };
static const um_set_t S_METALHIT[] = {   /* a struck plate: METAL and ring modulation */
    MODERN, W1(45, 40, 0), W2(43, 30, 0), { O2(SEMI), 5 }, { O2(DETUNE), 20 }, { P_MIX_O1, 50 }, { P_MIX_O2, 40 }, { P_MIX_RING, 70 },
    { P_MIX_NOISE, 20 }, { P_CUTOFF, 82 }, AENV(0, 76, 0, 70), E };
static const um_set_t S_KICK[] = {   /* a sine falling two octaves */
    MODERN, W1(0, 61, 0), { O1(OCT), -2 }, { O1(PM_SRC), MS_VCFENV }, { O1(PM_CTRL), MC_MAX }, { O1(PM_AMT), 46 }, FENV(0, 40, 0, 40),
    { P_MIX_O1, 100 }, { P_CUTOFF, 78 }, AENV(0, 56, 0, 50), { P_A_VELO, 30 }, E };
static const um_set_t S_ZAP[] = {   /* an FM zap: the index and the pitch falling */
    MODERN, W1(52, 60, -60), WENV4(0, 127, 30, 0, 0, 0, 0, 0), { P_WE_KEYOFF, 1 }, { O1(PM_SRC), MS_WAVEENV }, { O1(PM_CTRL), MC_MAX },
    { O1(PM_AMT), 40 }, { P_MIX_O1, 90 }, { P_CUTOFF, 88 }, AENV(0, 50, 0, 40), E };
static const um_set_t S_TOYBOX[] = {   /* a music box in 8 bits: the classic square, a high bell */
    W1(0, 62, 0), W2(40, 20, 0), { O1(OCT), 1 }, { O2(OCT), 2 }, { P_MIX_O1, 64 }, { P_MIX_O2, 40 }, { P_CUTOFF, 78 },
    AENV(0, 74, 0, 70), E };


/* ===================== TRAP 808 BANK — 20 SOUNDS ===================== */
#define T808(name, wt, wave, cut, res, det, dec, glide) \
static const um_set_t name[] = { \
    MODERN, W1(wt, wave, 0), \
    { O1(OCT), -1 }, { O2(OCT), -2 }, \
    { O2(DETUNE), det }, \
    { P_MIX_O1, 110 }, { P_MIX_O2, 48 }, \
    { P_CUTOFF, cut }, { P_RES, res }, \
    { P_F_ENVAMT, 24 }, FENV(0, dec, 24, 32), \
    AENV(0, 64, 120, 30), \
    { P_GLIDE, glide }, { P_GLIDE_RATE, 28 }, \
    { P_PLAYMODE, PM_LEGATO }, E \
}

T808(S_T808_01, 80, 0, 30, 18, 2, 52, 1);
T808(S_T808_02, 80, 8, 24, 32, 5, 44, 1);
T808(S_T808_03, 1, 12, 20, 54, 3, 48, 1);
T808(S_T808_04, 64, 20, 42, 24, 8, 38, 1);
T808(S_T808_05, 72, 14, 28, 40, 4, 56, 1);
T808(S_T808_06, 0, 61, 34, 12, 0, 60, 0);
T808(S_T808_07, 16, 28, 26, 48, 7, 42, 1);
T808(S_T808_08, 80, 4, 18, 20, 1, 64, 1);
T808(S_T808_09, 72, 32, 38, 30, 9, 46, 1);
T808(S_T808_10, 64, 40, 44, 36, 12, 40, 1);
T808(S_T808_11, 80, 2, 32, 10, 0, 58, 0);
T808(S_T808_12, 88, 16, 22, 62, 6, 50, 1);
T808(S_T808_13, 48, 10, 36, 28, 3, 54, 1);
T808(S_T808_14, 52, 24, 26, 42, 8, 44, 1);
T808(S_T808_15, 64, 12, 30, 50, 5, 48, 1);
T808(S_T808_16, 16, 36, 40, 34, 10, 38, 1);
T808(S_T808_17, 80, 6, 20, 14, 2, 62, 0);
T808(S_T808_18, 40, 18, 48, 56, 14, 42, 1);
T808(S_T808_19, 72, 44, 24, 46, 9, 52, 1);
T808(S_T808_20, 0, 61, 16, 8, 0, 66, 0);

#undef T808

/* ================= AGGRESSIVE TRAP BASS BANK — 12 SOUNDS ================= */

#define TGRIT(name, wt1, w1, wt2, w2, semi, det, mix1, mix2, cut, res, fenv, dec, bug) \
static const um_set_t name[] = { \
    MODERN, \
    { P_ASICBUG, bug }, \
    W1(wt1, w1, 0), W2(wt2, w2, 0), \
    { O1(OCT), -1 }, { O2(OCT), -1 }, \
    { O2(SEMI), semi }, { O2(DETUNE), det }, \
    { P_MIX_O1, mix1 }, { P_MIX_O2, mix2 }, \
    { P_CUTOFF, cut }, { P_RES, res }, \
    { P_F_ENVAMT, fenv }, FENV(0, dec, 18, 32), \
    AENV(0, 58, 116, 30), \
    { P_PLAYMODE, PM_LEGATO }, \
    { P_GLIDE, 1 }, { P_GLIDE_RATE, 26 }, E \
}

TGRIT(S_TGRIT_01, 40, 18, 42, 24, 7, 12, 110, 90, 34, 42, 30, 48, 1);
TGRIT(S_TGRIT_02, 64, 30, 66, 12, 0, 8, 116, 72, 26, 56, 36, 42, 1);
TGRIT(S_TGRIT_03, 16, 42, 18, 20, 12, 16, 104, 100, 44, 32, 28, 54, 1);
TGRIT(S_TGRIT_04, 88, 14, 90, 28, 5, 10, 112, 88, 30, 64, 40, 38, 1);
TGRIT(S_TGRIT_05, 48, 32, 52, 18, 0, 6, 108, 96, 38, 48, 32, 46, 0);
TGRIT(S_TGRIT_06, 72, 26, 74, 34, 7, 14, 118, 80, 22, 58, 34, 44, 1);
TGRIT(S_TGRIT_07, 40, 50, 44, 12, 12, 18, 100, 104, 48, 36, 26, 58, 1);
TGRIT(S_TGRIT_08, 64, 8, 68, 40, 0, 4, 120, 76, 32, 44, 38, 40, 0);
TGRIT(S_TGRIT_09, 88, 36, 92, 16, 5, 20, 106, 100, 40, 60, 42, 36, 1);
TGRIT(S_TGRIT_10, 48, 44, 50, 28, 12, 10, 114, 84, 28, 52, 34, 50, 1);
TGRIT(S_TGRIT_11, 16, 24, 20, 48, 0, 16, 110, 94, 36, 68, 44, 42, 1);
TGRIT(S_TGRIT_12, 72, 52, 76, 20, 7, 6, 116, 86, 24, 46, 30, 56, 0);

#undef TGRIT

/* ===================== TRAP LEAD BANK — 15 SOUNDS ===================== */

#define TLEAD(name, wt1, wave1, wt2, wave2, semi, det, mix1, mix2, cut, res, fenv, dec, glide) \
static const um_set_t name[] = { \
    MODERN, \
    W1(wt1, wave1, 0), W2(wt2, wave2, 0), \
    { O1(OCT), 0 }, { O2(OCT), 0 }, \
    { O2(SEMI), semi }, { O2(DETUNE), det }, \
    { P_MIX_O1, mix1 }, { P_MIX_O2, mix2 }, \
    { P_CUTOFF, cut }, { P_RES, res }, \
    { P_F_ENVAMT, fenv }, \
    FENV(0, dec, 24, 38), \
    AENV(4, 48, 112, 42), \
    { P_PLAYMODE, PM_LEGATO }, \
    { P_GLIDE, glide }, { P_GLIDE_RATE, 28 }, E \
}

TLEAD(S_TLEAD_01, 26, 4, 28, 12, 0, 8, 100, 76, 72, 22, 18, 48, 1);
TLEAD(S_TLEAD_02, 72, 18, 74, 26, 0, 12, 112, 72, 58, 34, 26, 42, 1);
TLEAD(S_TLEAD_03, 40, 22, 44, 34, 7, 10, 94, 82, 66, 28, 22, 54, 1);
TLEAD(S_TLEAD_04, 48, 8, 52, 20, 12, 6, 108, 68, 78, 18, 16, 38, 1);
TLEAD(S_TLEAD_05, 24, 16, 26, 28, 0, 16, 96, 88, 62, 42, 30, 50, 1);
TLEAD(S_TLEAD_06, 64, 34, 66, 42, 7, 14, 110, 78, 48, 54, 38, 44, 1);
TLEAD(S_TLEAD_07, 88, 12, 90, 36, 5, 18, 100, 86, 56, 62, 34, 46, 1);
TLEAD(S_TLEAD_08, 32, 6, 34, 18, 0, 5, 116, 60, 84, 16, 12, 36, 0);
TLEAD(S_TLEAD_09, 48, 40, 50, 48, 12, 20, 92, 94, 70, 38, 28, 52, 1);
TLEAD(S_TLEAD_10, 72, 50, 76, 14, 0, 10, 106, 82, 52, 48, 36, 40, 1);
TLEAD(S_TLEAD_11, 16, 30, 18, 38, 7, 8, 104, 90, 60, 44, 32, 56, 1);
TLEAD(S_TLEAD_12, 40, 56, 42, 24, 0, 14, 114, 74, 76, 26, 20, 44, 0);
TLEAD(S_TLEAD_13, 80, 20, 82, 44, 12, 22, 98, 88, 46, 58, 40, 48, 1);
TLEAD(S_TLEAD_14, 56, 10, 58, 30, 5, 12, 108, 80, 64, 36, 24, 50, 1);
TLEAD(S_TLEAD_15, 24, 42, 28, 52, 0, 24, 118, 66, 82, 46, 34, 42, 1);

#undef TLEAD



/* ================= DARK TRAP KEYS & BELLS — 12 SOUNDS ================= */

#define TKEY(name, wt, wave, sub, det, mix1, mix2, cut, res, decay, fenv) \
static const um_set_t name[] = { \
    MODERN, \
    W1(wt, wave, 0), \
    W2(sub, 12, 0), \
    { O1(OCT), 0 }, { O2(OCT), 0 }, \
    { O2(SEMI), 12 }, { O2(DETUNE), det }, \
    { P_MIX_O1, mix1 }, { P_MIX_O2, mix2 }, \
    { P_CUTOFF, cut }, { P_RES, res }, \
    { P_F_ENVAMT, fenv }, \
    FENV(0, decay, 18, 34), \
        AENV(2, decay, 0, 48), E \
}

TKEY(S_TKEY_01, 24, 12, 26, 8, 110, 48, 72, 24, 62, 18);
TKEY(S_TKEY_02, 88, 20, 90, 14, 104, 62, 58, 48, 76, 28);
TKEY(S_TKEY_03, 72, 36, 74, 10, 116, 44, 84, 18, 48, 14);
TKEY(S_TKEY_04, 40, 28, 42, 18, 100, 72, 64, 42, 68, 24);
TKEY(S_TKEY_05, 56, 44, 58, 6, 112, 52, 76, 32, 58, 20);
TKEY(S_TKEY_06, 16, 52, 18, 12, 108, 64, 68, 54, 82, 30);
TKEY(S_TKEY_07, 80, 16, 82, 20, 114, 46, 52, 38, 72, 26);
TKEY(S_TKEY_08, 48, 32, 50, 8, 106, 70, 88, 22, 54, 16);
TKEY(S_TKEY_09, 64, 40, 66, 16, 118, 42, 60, 60, 90, 34);
TKEY(S_TKEY_10, 32, 24, 34, 4, 102, 76, 80, 28, 64, 22);
TKEY(S_TKEY_11, 88, 48, 90, 12, 110, 58, 46, 46, 78, 28);
TKEY(S_TKEY_12, 24, 56, 26, 22, 116, 50, 74, 36, 86, 32);

#undef TKEY
/* ===================== TRAP PLUCK BANK — 12 SOUNDS ===================== */

#define TPLUCK(name, wt1, wave1, wt2, wave2, det, mix1, mix2, cut, res, decay, fenv) \
static const um_set_t name[] = { \
    MODERN, \
    W1(wt1, wave1, 0), W2(wt2, wave2, 0), \
    { O1(OCT), 0 }, { O2(OCT), 1 }, \
    { O2(DETUNE), det }, \
    { P_MIX_O1, mix1 }, { P_MIX_O2, mix2 }, \
    { P_CUTOFF, cut }, { P_RES, res }, \
    { P_F_ENVAMT, fenv }, \
    FENV(0, decay, 0, 36), \
    AENV(0, decay, 0, 48), \
    WENV4(0, 127, 42, 0, 0, 0, 0, 0), \
    { P_WE_KEYOFF, 1 }, WREL(30, 0), E \
}

TPLUCK(S_TPLUCK_01, 72, 8, 74, 20, 6, 100, 54, 78, 24, 48, 24);
TPLUCK(S_TPLUCK_02, 88, 12, 90, 28, 10, 96, 62, 66, 42, 56, 30);
TPLUCK(S_TPLUCK_03, 48, 32, 50, 44, 4, 112, 42, 84, 18, 38, 18);
TPLUCK(S_TPLUCK_04, 40, 16, 42, 36, 14, 90, 72, 72, 36, 62, 28);
TPLUCK(S_TPLUCK_05, 64, 24, 66, 40, 8, 108, 50, 58, 52, 44, 32);
TPLUCK(S_TPLUCK_06, 24, 48, 26, 56, 12, 104, 64, 88, 20, 52, 22);
TPLUCK(S_TPLUCK_07, 80, 10, 82, 30, 5, 116, 38, 74, 48, 60, 34);
TPLUCK(S_TPLUCK_08, 56, 20, 58, 42, 16, 94, 76, 62, 46, 46, 26);
TPLUCK(S_TPLUCK_09, 16, 36, 18, 52, 7, 110, 56, 80, 30, 54, 30);
TPLUCK(S_TPLUCK_10, 32, 14, 34, 46, 18, 100, 68, 70, 56, 64, 36);
TPLUCK(S_TPLUCK_11, 88, 40, 92, 24, 9, 114, 44, 60, 50, 42, 24);
TPLUCK(S_TPLUCK_12, 72, 52, 76, 16, 20, 98, 72, 82, 28, 58, 32);

#undef TPLUCK

/* ================= ATMOSPHERIC TRAP PAD BANK — 9 SOUNDS ================= */

#define TPAD(name, wt1, wave1, wt2, wave2, det, mix1, mix2, cut, res, rate, amt, attack, release) \
static const um_set_t name[] = { \
    MODERN, \
    W1(wt1, wave1, 0), W2(wt2, wave2, 0), \
    { O1(OCT), 0 }, { O2(OCT), 0 }, \
    { O2(DETUNE), det }, \
    { P_MIX_O1, mix1 }, { P_MIX_O2, mix2 }, \
    { P_CUTOFF, cut }, { P_RES, res }, \
    { O1(WM_SRC), MS_LFO1 }, { O1(WM_AMT), amt }, \
    { O2(WM_SRC), MS_LFO2 }, { O2(WM_AMT), -amt }, \
    { P_L1_RATE, rate }, { P_L2_RATE, rate + 8 }, \
    { P_L1_SHAPE, LS_TRI }, \
    FENV(attack, 80, 90, release), \
    AENV(attack, 80, 120, release), \
    VIB, E \
}

TPAD(S_TPAD_01, 24, 4, 26, 18, 8, 86, 70, 58, 22, 22, 18, 60, 76);
TPAD(S_TPAD_02, 72, 12, 74, 28, 12, 78, 76, 64, 18, 16, 24, 72, 88);
TPAD(S_TPAD_03, 26, 20, 28, 36, 6, 92, 62, 72, 26, 30, 16, 54, 80);
TPAD(S_TPAD_04, 88, 16, 90, 32, 10, 74, 82, 48, 34, 18, 28, 66, 92);
TPAD(S_TPAD_05, 40, 8, 42, 24, 14, 88, 68, 60, 30, 26, 20, 80, 96);
TPAD(S_TPAD_06, 56, 30, 58, 42, 8, 82, 74, 68, 20, 14, 22, 64, 84);
TPAD(S_TPAD_07, 32, 14, 34, 38, 16, 90, 58, 54, 38, 34, 18, 76, 90);
TPAD(S_TPAD_08, 80, 22, 82, 46, 5, 76, 80, 62, 24, 20, 26, 70, 86);
TPAD(S_TPAD_09, 48, 26, 50, 50, 18, 84, 72, 70, 28, 28, 20, 88, 100);

#undef TPAD
/* ================= TRAP ARPS & SEQUENCES — 5 SOUNDS ================= */

#define TARP(name, wt1, wave1, wt2, wave2, det, mix1, mix2, cut, res, decay, clock, pattern, direction, range) \
static const um_set_t name[] = { \
    MODERN, \
    W1(wt1, wave1, 0), W2(wt2, wave2, 0), \
    { O1(OCT), 0 }, { O2(OCT), 1 }, \
    { O2(DETUNE), det }, \
    { P_MIX_O1, mix1 }, { P_MIX_O2, mix2 }, \
    { P_CUTOFF, cut }, { P_RES, res }, \
    { P_F_ENVAMT, 24 }, \
    FENV(0, decay, 0, 36), \
    AENV(0, decay, 0, 42), \
    WENV4(0, 127, 40, 0, 0, 0, 0, 0), \
    { P_WE_KEYOFF, 1 }, \
    ARP(AM_NORMAL, clock, pattern, direction, range), E \
}

TARP(S_TARP_01, 72, 8, 74, 20, 6, 104, 52, 72, 28, 42, 12, 2, AD_UP, 2);
TARP(S_TARP_02, 88, 16, 90, 32, 12, 96, 68, 58, 44, 54, 9, 6, AD_ALTUP, 3);
TARP(S_TARP_03, 48, 24, 50, 40, 4, 112, 44, 82, 18, 36, 12, 4, AD_UP, 1);
TARP(S_TARP_04, 40, 36, 42, 52, 16, 92, 76, 64, 36, 48, 11, 3, AD_DOWN, 2);
TARP(S_TARP_05, 80, 12, 82, 28, 8, 108, 60, 68, 32, 46, 12, 7, AD_ALTUP, 2);

#undef TARP

/* ================= TRAP FX & TEXTURES — FINAL 5 SOUNDS ================= */

#define TFX(name, wt1, wave1, wt2, wave2, mix1, mix2, noise, cut, res, pitch, decay, attack, release) \
static const um_set_t name[] = { \
    MODERN, \
    W1(wt1, wave1, pitch), W2(wt2, wave2, 0), \
    { P_MIX_O1, mix1 }, { P_MIX_O2, mix2 }, \
    { P_MIX_NOISE, noise }, \
    { P_CUTOFF, cut }, { P_RES, res }, \
    { P_F_ENVAMT, 28 }, \
    FENV(attack, decay, 0, release), \
    AENV(attack, decay, 0, release), \
    { O1(PM_SRC), MS_VCFENV }, \
    { O1(PM_CTRL), MC_MAX }, \
    { O1(PM_AMT), 18 }, E \
}

TFX(S_TFX_01, 0, 61, 40, 30, 112, 36, 20, 72, 38, -48, 48, 0, 56);
TFX(S_TFX_02, 76, 44, 92, 20, 84, 72, 54, 46, 78, 12, 62, 0, 72);
TFX(S_TFX_03, 88, 32, 24, 48, 42, 34, 104, 38, 64, -12, 90, 48, 100);
TFX(S_TFX_04, 45, 40, 43, 30, 66, 54, 36, 84, 58, 24, 52, 0, 64);
TFX(S_TFX_05, 17, 60, 72, 36, 104, 30, 12, 88, 42, -60, 44, 0, 58);

#undef TFX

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

    { "TRAP SUB 01", "Bass", S_T808_01 },
    { "TRAP SUB 02", "Bass", S_T808_02 },
    { "RESONANT 808", "Bass", S_T808_03 },
    { "ACID SUB 808", "Bass", S_T808_04 },
    { "FOLD 808", "Bass", S_T808_05 },
    { "PURE SUB", "Bass", S_T808_06 },
    { "SYNC SLIDE", "Bass", S_T808_07 },
    { "DEEP SINE 808", "Bass", S_T808_08 },
    { "DIGITAL SUB", "Bass", S_T808_09 },
    { "DISTORTED 808", "Bass", S_T808_10 },
    { "CLEAN LOW END", "Bass", S_T808_11 },
    { "RESONANCE SLIDE", "Bass", S_T808_12 },
    { "COMB SUB", "Bass", S_T808_13 },
    { "FM SUB", "Bass", S_T808_14 },
    { "FOLD SLIDE", "Bass", S_T808_15 },
    { "HARD SYNC 808", "Bass", S_T808_16 },
    { "ROUND SUB", "Bass", S_T808_17 },
    { "METAL BASS", "Bass", S_T808_18 },
    { "GLITCH SUB", "Bass", S_T808_19 },
    { "PURE DEEP 808", "Bass", S_T808_20 },

    { "GRIT ENGINE", "Bass", S_TGRIT_01 },
    { "IRON FANG", "Bass", S_TGRIT_02 },
    { "SYNC MONSTER", "Bass", S_TGRIT_03 },
    { "COMB CRUSHER", "Bass", S_TGRIT_04 },
    { "FM WARHEAD", "Bass", S_TGRIT_05 },
    { "DIGITAL FURY", "Bass", S_TGRIT_06 },
    { "METAL GRINDER", "Bass", S_TGRIT_07 },
    { "LOW END RIOT", "Bass", S_TGRIT_08 },
    { "GLITCH BEAST", "Bass", S_TGRIT_09 },
    { "DARK MATTER", "Bass", S_TGRIT_10 },
    { "HARDCORE SUB", "Bass", S_TGRIT_11 },
    { "FOLD DESTROYER", "Bass", S_TGRIT_12 },

    { "FROSTBITE", "Lead", S_TLEAD_01 },
    { "DARK HALO", "Lead", S_TLEAD_02 },
    { "GHOST SIGNAL", "Lead", S_TLEAD_03 },
    { "ICE PICK", "Lead", S_TLEAD_04 },
    { "NIGHT RUNNER", "Lead", S_TLEAD_05 },
    { "DIGITAL VENOM", "Lead", S_TLEAD_06 },
    { "COMB VIPER", "Lead", S_TLEAD_07 },
    { "SILVER TONGUE", "Lead", S_TLEAD_08 },
    { "PHANTOM HOOK", "Lead", S_TLEAD_09 },
    { "VOID CALLER", "Lead", S_TLEAD_10 },
    { "BLACK ICE", "Lead", S_TLEAD_11 },
    { "NEON GHOST", "Lead", S_TLEAD_12 },
    { "WRAITH", "Lead", S_TLEAD_13 },
    { "FROZEN FURY", "Lead", S_TLEAD_14 },
    { "AFTER DARK", "Lead", S_TLEAD_15 },
    { "MIDNIGHT GLASS", "Keys", S_TKEY_01 },
    { "DARK ORACLE", "Keys", S_TKEY_02 },
    { "HAUNTED SIGNAL", "Keys", S_TKEY_03 },
    { "IRON BELLS", "Keys", S_TKEY_04 },
    { "FROZEN CHIMES", "Keys", S_TKEY_05 },
    { "GHOST NOTES", "Keys", S_TKEY_06 },
    { "BLACK CRYSTAL", "Keys", S_TKEY_07 },
    { "NIGHTFALL", "Keys", S_TKEY_08 },
    { "SPECTRAL BELLS", "Keys", S_TKEY_09 },
    { "VOID PIANO", "Keys", S_TKEY_10 },
    { "DARK PRISM", "Keys", S_TKEY_11 },
    { "AFTERGLOW", "Keys", S_TKEY_12 },
    { "FROSTED GLASS", "Arp", S_TPLUCK_01 },
    { "ICE CRYSTAL", "Arp", S_TPLUCK_02 },
    { "SILVER DROPS", "Arp", S_TPLUCK_03 },
    { "DARK DIAMOND", "Arp", S_TPLUCK_04 },
    { "NEON RAINDROP", "Arp", S_TPLUCK_05 },
    { "GLASS DAGGER", "Arp", S_TPLUCK_06 },
    { "FROZEN PIXEL", "Arp", S_TPLUCK_07 },
    { "MIDNIGHT PLUCK", "Arp", S_TPLUCK_08 },
    { "CHROME TEARS", "Arp", S_TPLUCK_09 },
    { "VOID SPARK", "Arp", S_TPLUCK_10 },
    { "CRYSTAL FANG", "Arp", S_TPLUCK_11 },
    { "AFTERIMAGE", "Arp", S_TPLUCK_12 },

    { "HAUNTED ATMOSPHERE", "Pad", S_TPAD_01 },
    { "FROZEN VOCALS", "Pad", S_TPAD_02 },
    { "DARK AURORA", "Pad", S_TPAD_03 },
    { "GHOST MACHINE", "Pad", S_TPAD_04 },
    { "MIDNIGHT TIDE", "Pad", S_TPAD_05 },
    { "CRYSTAL VEIL", "Pad", S_TPAD_06 },
    { "VOID BLOOM", "Pad", S_TPAD_07 },
    { "CINEMATIC SHADOW", "Pad", S_TPAD_08 },
    { "AFTER THE STORM", "Pad", S_TPAD_09 },
    { "GLACIER RUN", "Arp", S_TARP_01 },
    { "BLACKOUT SEQUENCE", "Arp", S_TARP_02 },
    { "SILVER CIRCUIT", "Arp", S_TARP_03 },
    { "DOWNFALL", "Arp", S_TARP_04 },
      { "PHANTOM STEPS", "Arp", S_TARP_05 },

    { "SUBSONIC IMPACT", "FX", S_TFX_01 },
    { "DIGITAL COLLAPSE", "FX", S_TFX_02 },
    { "HAUNTED TRANSMISSION", "FX", S_TFX_03 },
    { "METALLIC STRIKE", "FX", S_TFX_04 },
    { "LASER AFTERSHOCK", "FX", S_TFX_05 },

   

};

const int UM_NPRESETS = (int)(sizeof UM_PRESETS / sizeof UM_PRESETS[0]);

void um_preset_values(int i, float *out)
{
    for (int p = 0; p < UM_NPARAM; p++) out[p] = (float)um_param_info(p)->def;
    if (i < 0 || i >= UM_NPRESETS) return;
    for (const um_set_t *s = UM_PRESETS[i].set; s->p >= 0; s++) out[s->p] = s->v;
}
