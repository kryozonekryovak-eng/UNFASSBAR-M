
/* ---------------------------------------------------------- KRYOZONE EXPANSION 01 --- */

/* Additional classic digital pads and textures */
static const um_set_t S_KZ_MW_GLASS[] = {
    W1(72, 12, 32), W2(73, 20, 24),
    { O2(DETUNE), 5 }, { P_MIX_O1, 82 }, { P_MIX_O2, 58 },
    { P_CUTOFF, 68 }, { P_RES, 22 },
    FENV(50, 70, 80, 70), AENV(60, 70, 118, 80), E
};

static const um_set_t S_KZ_VOX_MIST[] = {
    MODERN, W1(24, 8, 42), W2(28, 18, 36),
    { O2(DETUNE), 7 }, { P_MIX_O1, 78 }, { P_MIX_O2, 62 },
    { P_CUTOFF, 72 }, { P_L1_RATE, 22 },
    { O1(WM_SRC), MS_LFO1 }, { O1(WM_AMT), 12 },
    AENV(70, 80, 116, 82), E
};

static const um_set_t S_KZ_RESONANT_AIR[] = {
    W1(4, 18, 0), W2(6, 34, 0),
    { O2(DETUNE), 12 }, { P_MIX_O1, 76 }, { P_MIX_O2, 60 },
    { P_CUTOFF, 78 }, { P_RES, 42 },
    { P_F_MSRC, MS_LFO1 }, { P_F_MAMT, 18 },
    { P_L1_RATE, 18 }, AENV(80, 70, 110, 90), E
};

/* Additional keys and plucked digital tones */
static const um_set_t S_KZ_DIGITAL_KEYS[] = {
    W1(74, 8, 36), W2(75, 12, 24),
    { O2(DETUNE), 4 }, { P_MIX_O1, 84 }, { P_MIX_O2, 40 },
    WENV4(0, 90, 50, 12, 40, 0, 0, 0),
    { P_WE_KEYOFF, 2 }, { P_CUTOFF, 76 },
    AENV(0, 72, 0, 58), E
};

static const um_set_t S_KZ_METAL_KEYS[] = {
    MODERN, W1(40, 12, 24), W2(42, 28, 12),
    { O2(OCT), 1 }, { O2(DETUNE), 8 },
    { P_MIX_O1, 78 }, { P_MIX_O2, 46 },
    WENV4(0, 110, 64, 0, 0, 0, 0, 0),
    { P_WE_KEYOFF, 1 }, { P_CUTOFF, 84 },
    AENV(0, 90, 0, 76), E
};

static const um_set_t S_KZ_PULSE_PLUCK[] = {
    W1(10, 14, 30), W2(12, 4, 18),
    { O2(OCT), 1 }, { O2(DETUNE), 3 },
    { P_MIX_O1, 82 }, { P_MIX_O2, 42 },
    WENV4(0, 127, 38, 0, 0, 0, 0, 0),
    { P_WE_KEYOFF, 1 }, { P_CUTOFF, 58 },
    { P_F_ENVAMT, 24 }, FENV(0, 52, 0, 44),
    AENV(0, 62, 0, 52), E
};

/* Additional resonant and digital basses */
static const um_set_t S_KZ_RESO_DEEP[] = {
    W1(2, 6, 34), W2(1, 10, 24),
    { O1(OCT), -1 }, { O2(OCT), -1 },
    { O2(DETUNE), 3 }, { P_MIX_O1, 88 }, { P_MIX_O2, 54 },
    { P_CUTOFF, 22 }, { P_RES, 54 }, { P_F_ENVAMT, 28 },
    FENV(0, 58, 12, 42), AENV(0, 62, 112, 32), E
};

static const um_set_t S_KZ_PWM_BASS[] = {
    W1(8, 18, 20), W2(9, 34, 18),
    { O1(OCT), -1 }, { O2(OCT), -1 },
    { P_MIX_O1, 82 }, { P_MIX_O2, 56 },
    { O1(WM_SRC), MS_LFO1 }, { O1(WM_AMT), 14 },
    { P_L1_RATE, 54 }, { P_CUTOFF, 34 }, { P_RES, 30 },
    AENV(0, 58, 116, 34), E
};

static const um_set_t S_KZ_FM_SUB[] = {
    MODERN, W1(48, 4, 32), W2(50, 0, 20),
    { O1(OCT), -1 }, { O2(OCT), -2 },
    { P_MIX_O1, 86 }, { P_MIX_O2, 42 },
    { P_CUTOFF, 38 }, { P_F_ENVAMT, 22 },
    FENV(0, 48, 20, 38), AENV(0, 60, 120, 30), E
};

/* Additional Microwave-style leads */
static const um_set_t S_KZ_SYNC_EDGE[] = {
    MODERN, { P_SYNC, 1 },
    W1(16, 63, 0), W2(18, 63, 0),
    { O2(SEMI), 7 }, { O2(DETUNE), 5 },
    { O2(PM_SRC), MS_VCFENV }, { O2(PM_CTRL), MC_MAX }, { O2(PM_AMT), 28 },
    { P_MIX_O1, 56 }, { P_MIX_O2, 86 },
    { P_CUTOFF, 68 }, { P_RES, 26 },
    FENV(0, 62, 48, 48), AENV(4, 66, 116, 44),
    { P_PLAYMODE, PM_LEGATO }, E
};

static const um_set_t S_KZ_PULSE_LEAD[] = {
    W1(11, 24, 18), W2(14, 38, 12),
    { O2(SEMI), 12 }, { O2(DETUNE), 4 },
    { P_MIX_O1, 78 }, { P_MIX_O2, 62 },
    { P_CUTOFF, 66 }, { P_RES, 24 },
    { P_F_ENVAMT, 12 }, FENV(0, 68, 58, 48),
    AENV(4, 64, 116, 42), VIB,
    { P_PLAYMODE, PM_LEGATO }, E
};

static const um_set_t S_KZ_FM_BITE[] = {
    MODERN, W1(52, 12, 42), W2(49, 20, 30),
    { O2(SEMI), 7 }, { O2(DETUNE), 6 },
    { P_MIX_O1, 82 }, { P_MIX_O2, 48 },
    { P_CUTOFF, 76 }, { P_RES, 18 },
    WENV4(0, 90, 42, 16, 30, 0, 0, 0),
    { P_WE_KEYOFF, 2 }, AENV(0, 76, 108, 46), VIB, E
};

/* Additional arpeggiated and sequenced sounds */
static const um_set_t S_KZ_RESO_ARP[] = {
    W1(3, 14, 34), W2(5, 22, 24),
    { O2(DETUNE), 5 }, { P_MIX_O1, 82 }, { P_MIX_O2, 48 },
    { P_CUTOFF, 42 }, { P_RES, 38 }, { P_F_ENVAMT, 24 },
    FENV(0, 48, 0, 38), AENV(0, 54, 0, 42),
    ARP(AM_NORMAL, 12, 4, AD_UP, 2), E
};

static const um_set_t S_KZ_METAL_ARP[] = {
    MODERN, W1(44, 20, 24), W2(46, 32, 16),
    { O2(OCT), 1 }, { O2(DETUNE), 8 },
    { P_MIX_O1, 76 }, { P_MIX_O2, 48 },
    { P_CUTOFF, 78 }, { P_RES, 24 },
    AENV(0, 68, 0, 56),
    ARP(AM_NORMAL, 11, 5, AD_ALTUP, 2), E
};

static const um_set_t S_KZ_DIGITAL_SEQ[] = {
    W1(77, 0, 48), W2(78, 12, 24),
    { O2(DETUNE), 6 }, { P_MIX_O1, 84 }, { P_MIX_O2, 46 },
    { P_CUTOFF, 62 }, { P_RES, 28 },
    { O1(WM_SRC), MS_LFO2 }, { O1(WM_AMT), 16 },
    { P_L2_RATE, 46 }, { P_L2_SHAPE, LS_TRI },
    AENV(0, 52, 0, 40),
    ARP(AM_NORMAL, 12, 7, AD_DOWN, 2), E
};

/* Additional digital effects */
static const um_set_t S_KZ_SYNC_FX[] = {
    MODERN, { P_SYNC, 1 },
    W1(20, 60, -48), W2(17, 48, -24),
    { O1(OCT), 1 }, { O2(SEMI), 7 },
    { O2(PM_SRC), MS_VCFENV }, { O2(PM_CTRL), MC_MAX }, { O2(PM_AMT), 44 },
    { P_MIX_O1, 82 }, { P_MIX_O2, 68 },
    { P_CUTOFF, 82 }, { P_RES, 32 },
    FENV(0, 60, 0, 56), AENV(0, 72, 0, 62), E
};

static const um_set_t S_KZ_FOLD_HIT[] = {
    MODERN, W1(64, 38, 40), W2(66, 20, 24),
    { O2(OCT), -1 }, { O2(DETUNE), 18 },
    { P_MIX_O1, 90 }, { P_MIX_O2, 54 },
    { P_CUTOFF, 70 }, { P_RES, 38 },
    WENV4(0, 127, 42, 0, 0, 0, 0, 0),
    { P_WE_KEYOFF, 1 }, AENV(0, 78, 0, 64), E
};
