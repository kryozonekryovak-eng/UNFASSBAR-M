/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (UNFASSBAR M) */
/* UNFASSBAR M's engine (see um.h). Up to sixteen voices, each: two wavetable oscillators, the mixer (osc 1, osc 2,
 * pink noise, ring modulation) driving the analogue ladder low-pass, the VCA with its pan; four envelopes; the two
 * LFOs and the arpeggiator are the instrument's. The oscillators and the filters run oversampled; the voices are
 * summed there and brought down to the host's rate once per channel. Modulation runs at a control rate (every 16
 * samples), ramped across the block so nothing steps. */
#include "um.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define PI_F 3.14159265f
#define CB 16                            /* the control block */
#define MAXOS 8
#define NHELD 16
#define NLEV 7

const float *um__mip(int t, int w, int level);
const int8_t *um__cls(int t, int w);

/* ------------------------------------------------------------------ helpers --- */
static inline float clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
static inline float tanh_f(float x)      /* a cheap tanh (to +-1 by |x| = 3) */
{
    x = clampf(x, -3.0f, 3.0f);
    return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
}
static inline uint32_t rnd(uint32_t *s) { *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5; return *s; }
static inline float rndf(uint32_t *s) { return (float)(rnd(s) >> 8) * (2.0f / 16777216.0f) - 1.0f; }   /* -1..1 */
static inline float mtof(float n) { return 440.0f * exp2f((n - 69.0f) / 12.0f); }
/* an envelope phase's time: 0 about 1.5 ms, 127 about a minute */
static inline float etime(float v) { return 0.0015f * expf(clampf(v, 0, 127) * 0.0835f); }
static inline float lfo_hz(float r) { return 0.02f * powf(2500.0f, clampf(r, 0, 127) / 127.0f); }
/* a velocity amount (-64..+63) as a factor: + louder the harder, - the softer */
static inline float velf(float amt, float vel)
{
    float a = amt / 64.0f;
    return a >= 0 ? 1.0f - a * (1.0f - vel) : 1.0f + a * vel;
}
/* a pitch modulation's amount in semitones for a full source: fine at the bottom (vibrato), two octaves at the top */
static inline float pitch_semis(float amt) { float a = amt / 64.0f; return (a < 0 ? -a * a : a * a) * 24.0f; }

/* the half-band decimators (polyphase IIR, Laurent de Soras' design) */
static const float HB_2[10] = { 0.035572986325f, 0.132792135946f, 0.268223042129f, 0.415490782908f, 0.554392021337f,
                                0.674172987728f, 0.772192382352f, 0.850958174092f, 0.915586680728f, 0.972370292771f };
static const float HB_4[5] = { 0.043751628948f, 0.165966743828f, 0.346406252508f, 0.569034401011f, 0.837719989175f };
static const float HB_8[5] = { 0.034100817257f, 0.133628508836f, 0.293150164894f, 0.512380466010f, 0.808321839639f };
static const float *const HB_C[3] = { HB_2, HB_4, HB_8 };
static const int HB_N[3] = { 10, 5, 5 };
typedef struct { float x[10], y[10]; } hb_t;
static inline float hb_down(hb_t *h, const float *c, int nc, float in0, float in1)
{
    float a = in1, b = in0;
    int i = 0;
    for (; i + 1 < nc; i += 2) {
        float t = (a - h->y[i]) * c[i] + h->x[i]; h->x[i] = a; h->y[i] = t; a = t;
        t = (b - h->y[i + 1]) * c[i + 1] + h->x[i + 1]; h->x[i + 1] = b; h->y[i + 1] = t; b = t;
    }
    if (i < nc) { float t = (a - h->y[i]) * c[i] + h->x[i]; h->x[i] = a; h->y[i] = t; a = t; }
    return 0.5f * (a + b);
}

/* the clock's values in quarter notes */
static const float ACLKQ[UM_NACLK] = { 4, 6, 8.0f / 3, 2, 3, 4.0f / 3, 1, 1.5f, 2.0f / 3, 0.5f, 0.75f, 1.0f / 3,
                                       0.25f, 0.375f, 1.0f / 6, 0.125f, 0.1875f, 1.0f / 12 };
static const float LCLKQ[UM_NLCLK] = { 0, 16, 8, 4, 2, 1, 2.0f / 3, 0.75f, 0.5f, 1.0f / 3, 0.25f, 1.0f / 6, 0.125f };
/* the 16 patterns: which of 16 steps play (bit 0 the first) */
static const uint16_t PATTERNS[UM_NPATTERN] = {
    0xFFFF, 0x5555, 0xDDDD, 0x6DB6, 0xB6DB, 0x7777, 0x9249, 0xAAAB, 0x3333, 0xEEEE, 0xF5F5, 0x8989, 0xB5AD, 0x5B5B,
    0x1111, 0xFDBF, 0x6969,
};

/* ---------------------------------------------------------------- the parts --- */
enum { ST_IDLE, ST_ATTACK, ST_DECAY, ST_SUSTAIN, ST_RELEASE };
typedef struct { int stage; float lvl; } adsr_t;
typedef struct { int seg, done; float from, lvl, pos; } pts_t;   /* the WAVE and FREE envelopes: heading to point seg+1 */

typedef struct {
    int on;                              /* sounding (until the VCA envelope ends) */
    int gate, note;
    float vel;
    long age;
    float pitch, target;                 /* glide: where it is, where it goes */
    float uni;                           /* (unison: its detune, semitones; its pan) */
    float unipan;
    float ph[2];
    adsr_t fe, ae;
    pts_t we, fr;
    float fade[UM_NLFO], fadeT[UM_NLFO];
    float y[4], fbz;
    /* control-rate state, ramped over a block */
    float dt[2], dt0[2];
    float gc, gc0, kres;
    float gain, gain0, pan, pan0;
    float wpos[2];
    const float *mw[2][4];               /* MODERN: two waves x two levels */
    float mwk[2][3];                     /* their weights: wave blend, level blend */
    const int8_t *cw[2];                 /* CLASSIC: the wave */
    int fresh;                           /* (started inside a block: its control values made at once) */
} voice_t;

struct um {
    float sr, osr;
    int os, offline;
    float p[UM_NPARAM], ps[UM_NPARAM];
    int held[NHELD], nheld;
    int sus, sustained[128];
    float bendv, wheel, breath, atouch, bright;
    voice_t v[UM_MAXVOICES];
    long age;
    float last_pitch;
    int last_voice;
    uint32_t seed;
    float pk[7];
    hb_t hb[2][3];
    float dcx[2], dcy[2];
    float lfo_ph[UM_NLFO], lfo_v[UM_NLFO], lfo_sh[UM_NLFO], lfo_r0[UM_NLFO], lfo_r1[UM_NLFO];
    int ctl;                             /* samples left in the control block */
    double host_bpm, host_ppq, ppq;
    int host_playing;
    /* the arpeggiator */
    int latched[NHELD], nlatched, latch_fresh, arp_running;
    long arp_step;
    int arp_idx, arp_dir, arp_playing[NHELD], narp_playing, arp_done, arp_count;
    float arp_vel;
    double arp_off_at;
    float level;
    int mono_note;
};

/* ------------------------------------------------------------------ parameters --- */
static void set_os(um_t *u)
{
    int q = (int)u->p[P_QUALITY];
    int os = q == Q_ECO ? 2 : q == Q_HIGH ? 4 : 8;
    if (u->offline) os = 8;
    if (os != u->os) { u->os = os; u->osr = u->sr * (float)os; memset(u->hb, 0, sizeof u->hb); }
}
void um_param(um_t *u, int p, float v)
{
    if (p < 0 || p >= UM_NPARAM) return;
    v = clampf(roundf(v), um_param_min(p), um_param_max(p));
    u->p[p] = v;
    if (um_param_info(p)->kind == PK_CHOICE) u->ps[p] = v;
    if (p == P_QUALITY) set_os(u);
}
float um_get(const um_t *u, int p) { return p >= 0 && p < UM_NPARAM ? u->p[p] : 0.0f; }
void um_defaults(um_t *u)
{
    for (int i = 0; i < UM_NPARAM; i++) { u->p[i] = um_param_info(i)->def; u->ps[i] = u->p[i]; }
    set_os(u);
}

um_t *um_new(float sr)
{
    um_tables_init();
    um_t *u = (um_t *)calloc(1, sizeof(um_t));
    if (!u) return 0;
    u->seed = 0x4D1C0DEu;
    u->bright = 0.5f;
    u->last_pitch = 60.0f;
    u->mono_note = -1;
    for (int i = 0; i < UM_MAXVOICES; i++) { u->v[i].note = 60; u->v[i].pitch = u->v[i].target = 60.0f; }
    um_set_rate(u, sr);
    um_defaults(u);
    return u;
}
void um_free(um_t *u) { free(u); }
void um_set_rate(um_t *u, float sr)
{
    u->sr = sr > 1000.0f ? sr : 44100.0f;
    u->os = 0;
    set_os(u);
    um_all_off(u);
}

/* ---------------------------------------------------------------------- voices --- */
static int nvoices(const um_t *u) { return (int)u->p[P_VOICES] == V_16 ? 16 : 8; }

static void pts_start(pts_t *e) { e->seg = 0; e->done = 0; e->from = 0; e->lvl = 0; e->pos = 0; }

static void voice_start(um_t *u, voice_t *v, int note, float vel, int retrig, float uni, float unipan)
{
    int glide = u->p[P_GLIDE] > 0.5f;
    v->note = note;
    v->vel = vel;
    v->gate = 1;
    v->age = ++u->age;
    v->uni = uni;
    v->unipan = unipan;
    v->target = (float)note;
    /* GLIDE: from the note played before (a voice still sounding: from where it is) */
    if (!glide) v->pitch = (float)note;
    else if (!v->on) v->pitch = u->last_pitch;
    if (retrig || !v->on) {
        for (int o = 0; o < 2; o++) {
            int ph = (int)u->p[P_OSC(o, OP_PHASE)];
            if (ph > 0) v->ph[o] = (float)(ph - 1) / 127.0f;
            else if (!v->on) v->ph[o] = 0.5f + 0.5f * rndf(&u->seed);
        }
        v->fe.stage = ST_ATTACK;
        v->ae.stage = ST_ATTACK;
        if (!v->on) { v->fe.lvl = 0; v->ae.lvl = 0; memset(v->y, 0, sizeof v->y); v->fbz = 0; v->gain0 = v->gain = 0; v->gc = 0; v->pan = 0; }
        pts_start(&v->we);
        pts_start(&v->fr);
        for (int l = 0; l < UM_NLFO; l++) v->fade[l] = 0;
    }
    if (!v->on) {   /* (a voice from silence: its first block straight where it should be) */
        v->dt0[0] = v->dt0[1] = -1.0f;
    }
    v->on = 1;
    v->fresh = 1;
}

static void voice_release(voice_t *v) { v->gate = 0; }

static voice_t *voice_pick(um_t *u)
{
    int n = nvoices(u), pick = -1;
    long oldest = 0x7fffffffL;
    for (int i = 0; i < n; i++) if (!u->v[i].on) return &u->v[i];
    for (int i = 0; i < n; i++) if (!u->v[i].gate && u->v[i].age < oldest) { oldest = u->v[i].age; pick = i; }
    if (pick < 0) for (int i = 0; i < n; i++) if (u->v[i].age < oldest) { oldest = u->v[i].age; pick = i; }
    return &u->v[pick < 0 ? 0 : pick];
}

/* a note to the voices (from the keys, or the arpeggiator) */
static void play_on(um_t *u, int note, float vel, int fresh)
{
    int mode = (int)u->p[P_PLAYMODE];
    if (mode == PM_POLY) {
        voice_t *v = 0;
        for (int i = 0; i < nvoices(u); i++) if (u->v[i].on && u->v[i].note == note) { v = &u->v[i]; break; }
        if (!v) v = voice_pick(u);
        voice_start(u, v, note, vel, 1, 0, 0);
        u->last_voice = (int)(v - u->v);
    } else {
        int n = mode == PM_MONO ? 1 : nvoices(u);
        float d = u->p[P_UNI_DETUNE] / 127.0f * 0.6f;
        int legato = !fresh && u->mono_note >= 0;
        for (int i = 0; i < n; i++) {
            float s = n > 1 ? (float)i / (float)(n - 1) * 2.0f - 1.0f : 0.0f;
            voice_start(u, &u->v[i], note, vel, !legato, s * d, s * 0.7f);
        }
        for (int i = n; i < UM_MAXVOICES; i++) voice_release(&u->v[i]);
        u->last_voice = 0;
    }
    u->mono_note = note;
    u->last_pitch = (float)note;
}

static void play_off(um_t *u, int note)
{
    int mode = (int)u->p[P_PLAYMODE];
    if (mode == PM_POLY) {
        for (int i = 0; i < UM_MAXVOICES; i++) if (u->v[i].on && u->v[i].gate && u->v[i].note == note) voice_release(&u->v[i]);
        return;
    }
    if (note != u->mono_note) return;
    for (int i = 0; i < UM_MAXVOICES; i++) voice_release(&u->v[i]);
    u->mono_note = -1;
}

/* ---------------------------------------------------------------------- the keys --- */
static int arp_on(const um_t *u) { return (int)u->p[P_AR_MODE] != AM_OFF; }

static void held_remove(um_t *u, int note)
{
    for (int i = 0; i < u->nheld; i++)
        if (u->held[i] == note) { memmove(&u->held[i], &u->held[i + 1], sizeof(int) * (size_t)(u->nheld - i - 1)); u->nheld--; return; }
}

void um_note_on(um_t *u, int note, float vel)
{
    if (note < 0 || note > 127) return;
    u->sustained[note] = 0;
    held_remove(u, note);
    if (u->nheld >= NHELD) { memmove(&u->held[0], &u->held[1], sizeof(int) * (NHELD - 1)); u->nheld--; }
    u->held[u->nheld++] = note;
    if (arp_on(u)) {
        int hold = (int)u->p[P_AR_MODE] == AM_HOLD;
        if (u->latch_fresh || (!hold && u->nheld == 1)) { u->nlatched = 0; u->latch_fresh = 0; }
        int dup = 0;
        for (int i = 0; i < u->nlatched; i++) if (u->latched[i] == note) dup = 1;
        if (!dup && u->nlatched < NHELD) u->latched[u->nlatched++] = note;
        if (!u->arp_running) {
            u->arp_running = 1;
            u->arp_done = 0; u->arp_count = 0;
            if (!((int)u->p[P_AR_SYNC] == AS_HOST && u->host_playing)) u->ppq = 0;
            u->arp_step = -1000000;  /* (the first key plays at once) */
            u->arp_idx = -1; u->arp_dir = 1;
        }
        u->arp_done = 0;
        u->arp_vel = vel;                /* (the arp plays its steps at the last key's velocity) */
        return;
    }
    int mode = (int)u->p[P_PLAYMODE];
    play_on(u, note, vel, mode == PM_POLY || u->nheld == 1);
}

void um_note_off(um_t *u, int note)
{
    if (note < 0 || note > 127) return;
    if (u->sus) { u->sustained[note] = 1; return; }
    held_remove(u, note);
    if (arp_on(u)) {
        if (u->nheld == 0) {
            if ((int)u->p[P_AR_MODE] == AM_HOLD) u->latch_fresh = 1;
            else { u->nlatched = 0; }
        } else if ((int)u->p[P_AR_MODE] != AM_HOLD) {
            for (int i = 0; i < u->nlatched; i++)
                if (u->latched[i] == note) { memmove(&u->latched[i], &u->latched[i + 1], sizeof(int) * (size_t)(u->nlatched - i - 1)); u->nlatched--; break; }
        }
        return;
    }
    int mode = (int)u->p[P_PLAYMODE];
    if (mode == PM_POLY) { play_off(u, note); return; }
    /* mono, unison: back to the key still held (legato, gliding when GLIDE is on) */
    if (note == u->mono_note) {
        if (u->nheld > 0) play_on(u, u->held[u->nheld - 1], u->v[0].vel, 0);
        else play_off(u, note);
    }
}

void um_sustain(um_t *u, int on)
{
    u->sus = on;
    if (!on) for (int n = 0; n < 128; n++) if (u->sustained[n]) { u->sustained[n] = 0; um_note_off(u, n); }
}
void um_bend(um_t *u, float v) { u->bendv = clampf(v, -1, 1); }
void um_modwheel(um_t *u, float v) { u->wheel = clampf(v, 0, 1); }
void um_breath(um_t *u, float v) { u->breath = clampf(v, 0, 1); }
void um_pressure(um_t *u, float v) { u->atouch = clampf(v, 0, 1); }
void um_brightness(um_t *u, float v) { u->bright = clampf(v, 0, 1); }
void um_transport(um_t *u, double bpm, double ppq, int playing) { u->host_bpm = bpm; u->host_ppq = ppq; u->host_playing = playing; }
void um_offline(um_t *u, int on) { if (u->offline != on) { u->offline = on; set_os(u); } }

void um_all_off(um_t *u)
{
    u->nheld = 0; u->nlatched = 0; u->arp_running = 0; u->narp_playing = 0; u->mono_note = -1;
    memset(u->sustained, 0, sizeof u->sustained);
    for (int i = 0; i < UM_MAXVOICES; i++) {
        voice_t *v = &u->v[i];
        v->on = v->gate = 0;
        v->fe.stage = v->ae.stage = ST_IDLE;
        v->fe.lvl = v->ae.lvl = 0;
        memset(v->y, 0, sizeof v->y);
        v->fbz = 0;
        v->gain = v->gain0 = 0;
    }
    memset(u->hb, 0, sizeof u->hb);
    u->dcx[0] = u->dcx[1] = u->dcy[0] = u->dcy[1] = 0;
}

/* ---------------------------------------------------------------- the arpeggiator --- */
static void arp_release(um_t *u)
{
    for (int i = 0; i < u->narp_playing; i++) play_off(u, u->arp_playing[i]);
    u->narp_playing = 0;
}

static int arp_next(um_t *u, int *out)
{
    int n = u->nlatched;
    if (n == 0) return 0;
    int notes[NHELD];
    memcpy(notes, u->latched, sizeof(int) * (size_t)n);
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && notes[j] < notes[j - 1]; j--) { int t = notes[j]; notes[j] = notes[j - 1]; notes[j - 1] = t; }
    int dir = (int)u->p[P_AR_DIR], octs = (int)u->p[P_AR_RANGE], total = n * octs;
    if (dir == AD_CHORD) {   /* every note at once, an octave up each step through the range */
        u->arp_idx = u->arp_idx < 0 ? 0 : (u->arp_idx + 1) % octs;
        for (int i = 0; i < n; i++) out[i] = (int)clampf((float)(notes[i] + 12 * u->arp_idx), 0, 127);
        if (u->arp_idx == 0) u->arp_count++;
        return n;
    }
    if (dir == AD_RANDOM) {
        int i = (int)(rnd(&u->seed) % (uint32_t)total);
        out[0] = (int)clampf((float)(notes[i % n] + 12 * (i / n)), 0, 127);
        u->arp_idx = u->arp_idx < 0 ? 0 : (u->arp_idx + 1) % total;   /* (a pass: as many steps as notes) */
        if (u->arp_idx == 0) u->arp_count++;
        return 1;
    }
    int alt = dir == AD_ALTUP || dir == AD_ALTDOWN;
    if (u->arp_idx < 0) { u->arp_idx = 0; u->arp_dir = 1; }
    else if (alt) {
        if (total < 2) u->arp_idx = 0;
        else {
            int nx = u->arp_idx + u->arp_dir;
            if (nx >= total || nx < 0) { u->arp_dir = -u->arp_dir; nx = u->arp_idx + u->arp_dir; }
            u->arp_idx = nx;
        }
    } else u->arp_idx = (u->arp_idx + 1) % total;
    if (u->arp_idx == 0) u->arp_count++;
    int i = u->arp_idx;
    if (dir == AD_DOWN || dir == AD_ALTDOWN) i = total - 1 - i;
    out[0] = (int)clampf((float)(notes[i % n] + 12 * (i / n)), 0, 127);
    return 1;
}

static double arp_bpm(const um_t *u)
{
    if ((int)u->p[P_AR_SYNC] == AS_HOST && u->host_bpm > 1.0) return u->host_bpm;
    return u->p[P_AR_BPM];
}

static void arp_tick(um_t *u)
{
    if (!arp_on(u) || u->nlatched == 0) {
        if (u->narp_playing) arp_release(u);
        if (!arp_on(u) && u->arp_running) {
            u->arp_running = 0;
            /* (the arp switched off: the keys still held sound as played) */
            for (int i = 0; i < u->nheld; i++) play_on(u, u->held[i], 0.8f, 1);
        }
        if (u->nlatched == 0) u->arp_running = 0;
        return;
    }
    double L = ACLKQ[(int)u->p[P_AR_CLOCK]];
    long step = (long)floor(u->ppq / L);
    if (step != u->arp_step) {
        u->arp_step = step;
        arp_release(u);
        if (u->arp_done) return;
        uint16_t pat = PATTERNS[(int)u->p[P_AR_PATTERN]];
        int pos = (int)(((step % 16) + 16) % 16);
        if (!((pat >> pos) & 1)) return;
        int notes[NHELD];
        int n = arp_next(u, notes);
        /* ONE SHOT: once through, then quiet until new keys */
        if ((int)u->p[P_AR_MODE] == AM_ONESHOT && u->arp_count >= 2) { u->arp_done = 1; return; }
        float vel = u->arp_vel > 0 ? u->arp_vel : 0.8f;
        for (int i = 0; i < n; i++) { play_on(u, notes[i], vel, 1); u->arp_playing[u->narp_playing++] = notes[i]; }
        u->arp_off_at = ((double)step + 0.5) * L;
    }
    if (u->narp_playing && u->ppq >= u->arp_off_at) arp_release(u);
}

/* ------------------------------------------------------------------------ envelopes --- */
static float adsr_tick(adsr_t *e, float a, float d, float s, float r, float dt, int gate)
{
    if (!gate && e->stage != ST_IDLE && e->stage != ST_RELEASE) e->stage = ST_RELEASE;
    s /= 127.0f;
    switch (e->stage) {
    case ST_IDLE: break;
    case ST_ATTACK:
        e->lvl += (1.3f - e->lvl) * (1.0f - expf(-dt / (etime(a) * 0.6f)));
        if (e->lvl >= 1.0f) { e->lvl = 1.0f; e->stage = ST_DECAY; }
        break;
    case ST_DECAY:
        e->lvl = s + (e->lvl - s) * expf(-dt / (etime(d) * 0.3f));
        if (fabsf(e->lvl - s) < 0.0005f) e->stage = ST_SUSTAIN;
        break;
    case ST_SUSTAIN: e->lvl += (s - e->lvl) * 0.2f; break;
    case ST_RELEASE:
        e->lvl *= expf(-dt / (etime(r) * 0.3f));
        if (e->lvl < 0.0002f) { e->lvl = 0; e->stage = ST_IDLE; }
        break;
    }
    return e->lvl;
}

/* the WAVE envelope: 8 points; after the KEY OFF point it holds (or loops back to LOOP START), the rest after the key
   is let go */
static float wenv_tick(um_t *u, pts_t *e, float dt, int gate)
{
    const float *P = u->p;
    int keyoff = (int)P[P_WE_KEYOFF] + 1, ls = (int)P[P_WE_LOOPSTART] + 1, loop = P[P_WE_LOOP] > 0.5f;
    if (!gate && e->seg < keyoff && !e->done) { e->seg = keyoff; e->from = e->lvl; e->pos = 0; }
    if (e->done) return e->lvl;
    if (gate && e->seg >= keyoff && e->pos == 0.0f && e->seg == keyoff) {
        /* at the KEY OFF point: hold, or the loop */
        if (!(loop && ls < keyoff)) return e->lvl;
        e->seg = ls; e->from = e->lvl;
    }
    if (e->seg >= UM_NWENV) { e->done = 1; return e->lvl; }
    float target = P[P_WE_L1 + e->seg] / 127.0f;
    float dur = P[P_WE_T1 + e->seg] <= 0 ? 0.0005f : etime(P[P_WE_T1 + e->seg]) * 0.5f;
    e->pos += dt / dur;
    if (e->pos >= 1.0f) {
        e->lvl = target;
        e->from = target;
        e->pos = 0;
        e->seg++;
        if (gate && e->seg == keyoff) return e->lvl;   /* (held there next time) */
        if (e->seg >= UM_NWENV) e->done = 1;
    } else e->lvl = e->from + (target - e->from) * e->pos;
    return e->lvl;
}

/* the FREE envelope: 4 points, bipolar; it holds at the third while the key is down (or loops 1..3); RELEASE LOOP
   runs all four round and round as long as the voice sounds */
static float fenv_tick(um_t *u, pts_t *e, float dt, int gate)
{
    const float *P = u->p;
    int loop = (int)P[P_FR_LOOP];
    if (!gate && e->seg < 3 && loop != FL_RELLOOP && !e->done) { e->seg = 3; e->from = e->lvl; e->pos = 0; }
    if (e->done) return e->lvl;
    if (gate && e->seg == 3 && loop != FL_RELLOOP) {
        if (loop == FL_LOOP) { e->seg = 0; e->from = e->lvl; e->pos = 0; }
        else return e->lvl;
    }
    float target = P[P_FR_L1 + e->seg] / 64.0f;
    float dur = P[P_FR_T1 + e->seg] <= 0 ? 0.0005f : etime(P[P_FR_T1 + e->seg]) * 0.5f;
    e->pos += dt / dur;
    if (e->pos >= 1.0f) {
        e->lvl = target; e->from = target; e->pos = 0;
        e->seg++;
        if (e->seg >= UM_NFENV) { if (loop == FL_RELLOOP) e->seg = 0; else e->done = 1; }
    } else e->lvl = e->from + (target - e->from) * e->pos;
    return e->lvl;
}

/* ---------------------------------------------------------------------------- LFOs --- */
static void lfo_tick(um_t *u, float dt)
{
    double bpm = (int)u->p[P_AR_SYNC] == AS_HOST && u->host_bpm > 1.0 ? u->host_bpm : u->p[P_AR_BPM];
    for (int l = 0; l < UM_NLFO; l++) {
        int clk = (int)u->p[P_LFO(l, 2)], sh = (int)u->p[P_LFO(l, 1)];
        float before = u->lfo_ph[l];
        if (clk > 0) {
            double ph = u->ppq / LCLKQ[clk];
            u->lfo_ph[l] = (float)(ph - floor(ph));
            (void)bpm;
        } else {
            u->lfo_ph[l] += lfo_hz(u->ps[P_LFO(l, 0)]) * dt;
            u->lfo_ph[l] -= floorf(u->lfo_ph[l]);
        }
        if (u->lfo_ph[l] < before) {   /* a new cycle */
            u->lfo_r0[l] = u->lfo_r1[l];
            u->lfo_r1[l] = rndf(&u->seed);
            /* S&H samples the other LFO (both S&H: noise) */
            int other = 1 - l;
            u->lfo_sh[l] = (int)u->p[P_LFO(other, 1)] == LS_SH ? rndf(&u->seed) : u->lfo_v[other];
        }
        float p = u->lfo_ph[l], y;
        switch (sh) {
        case LS_SINE: y = sinf(2.0f * PI_F * p); break;
        case LS_TRI: y = 1.0f - 4.0f * fabsf(p - 0.5f); y = -y; break;
        case LS_PULSE: y = p < 0.5f ? 1.0f : -1.0f; break;
        case LS_SAW: y = 1.0f - 2.0f * p; break;
        case LS_RANDOM: { float k = p * p * (3.0f - 2.0f * p); y = u->lfo_r0[l] + (u->lfo_r1[l] - u->lfo_r0[l]) * k; break; }
        default: y = u->lfo_sh[l]; break;
        }
        u->lfo_v[l] = y;
    }
}

/* ------------------------------------------------------------------------- one voice --- */
/* the control block: envelopes, modulations, where the oscillators read, the filter's coefficients */
static void voice_control(um_t *u, voice_t *v, float dtb)
{
    const float *P = u->ps;
    float fe = adsr_tick(&v->fe, P[P_FE_A], P[P_FE_D], P[P_FE_S], P[P_FE_R], dtb, v->gate);
    float ae = adsr_tick(&v->ae, P[P_AE_A], P[P_AE_D], P[P_AE_S], P[P_AE_R], dtb, v->gate);
    float we = wenv_tick(u, &v->we, dtb, v->gate);
    float fr = fenv_tick(u, &v->fr, dtb, v->gate);
    for (int l = 0; l < UM_NLFO; l++) {
        float d = u->p[P_LFO(l, 3)];
        v->fade[l] = d < 0.5f ? 1.0f : clampf(v->fade[l] + dtb / (0.02f * powf(300.0f, d / 127.0f)), 0, 1);
    }
    if (v->ae.stage == ST_IDLE && !v->gate) { v->on = 0; v->gain = v->gain0 = 0; return; }

    /* glide */
    if (u->p[P_GLIDE] > 0.5f) {
        float tc = 0.002f * powf(2500.0f, P[P_GLIDE_RATE] / 127.0f);
        v->pitch += (v->target - v->pitch) * (1.0f - expf(-dtb / tc));
    } else v->pitch = v->target;

    float src[NMS], ctl[NMC];
    src[MS_OFF] = 0; src[MS_LFO1] = u->lfo_v[0] * v->fade[0]; src[MS_LFO2] = u->lfo_v[1] * v->fade[1];
    src[MS_VCFENV] = fe; src[MS_VCAENV] = ae; src[MS_WAVEENV] = we; src[MS_FREEENV] = fr; src[MS_VELO] = v->vel;
    src[MS_KEY] = ((float)v->note - 60.0f) / 64.0f; src[MS_WHEEL] = u->wheel; src[MS_ATOUCH] = u->atouch;
    src[MS_BEND] = u->bendv; src[MS_BREATH] = u->breath;
    ctl[MC_MAX] = 1; ctl[MC_WHEEL] = u->wheel; ctl[MC_ATOUCH] = u->atouch; ctl[MC_VELO] = v->vel; ctl[MC_BREATH] = u->breath;
    ctl[MC_FREEENV] = fr; ctl[MC_LFO2] = src[MS_LFO2];

    int modern = (int)u->p[P_OSCMODE] == MODE_MODERN;
    for (int o = 0; o < 2; o++) {
        int B = P_OSC(o, 0);
        float semis = v->pitch + v->uni + P[B + OP_OCT] * 12.0f + P[B + OP_SEMI] + P[B + OP_DETUNE] / 64.0f +
                      u->bendv * P[B + OP_BEND] + pitch_semis(P[B + OP_PM_AMT]) * src[(int)u->p[B + OP_PM_SRC]] * ctl[(int)u->p[B + OP_PM_CTRL]];
        float hz = clampf(mtof(semis), 1.0f, 0.45f * u->osr);
        float ndt = hz / u->osr;
        v->dt0[o] = v->dt0[o] < 0 ? ndt : v->dt[o];
        v->dt[o] = ndt;
        /* the wave: the start wave, moved by the WAVE envelope (its depth by velocity), the key, the modulation */
        int t = (int)u->p[B + OP_WT], w = (int)u->p[B + OP_WAVE];
        float pos;
        if (w >= 61) pos = (float)w;
        else {
            pos = P[B + OP_WAVE] + P[B + OP_ENVAMT] / 64.0f * 60.0f * we * velf(P[B + OP_ENVVELO], v->vel) +
                  P[B + OP_KTRACK] / 63.0f * ((float)v->note - 60.0f) * 0.5f +
                  P[B + OP_WM_AMT] / 64.0f * 60.0f * src[(int)u->p[B + OP_WM_SRC]] * ctl[(int)u->p[B + OP_WM_CTRL]];
            pos = clampf(pos, 0.0f, 60.0f);
        }
        v->wpos[o] = pos;
        if (!modern) {
            int wi = pos >= 61.0f ? (int)pos : (int)floorf(pos);   /* CLASSIC: wave by wave */
            v->cw[o] = um__cls(t, wi);
        } else {
            int w0 = (int)floorf(pos), w1 = pos >= 61.0f ? w0 : (w0 < 60 ? w0 + 1 : 60);
            float kw = pos >= 61.0f ? 0.0f : pos - (float)w0;
            /* the band: as many harmonics as fit under the host's Nyquist */
            float maxh = 0.48f * u->sr / hz;
            float lv = clampf(log2f(64.0f / clampf(maxh, 1.0f, 64.0f)), 0.0f, (float)(NLEV - 1));
            /* (two levels blended: the darker one that fits, the brighter one above it fading out as the pitch
               rises - no step where one gives way to the other) */
            int L = (int)ceilf(lv), l0, l1;
            float kl;
            if (L <= 0) { l0 = l1 = 0; kl = 0; }
            else { l0 = L - 1; l1 = L; kl = lv - (float)(L - 1); }
            v->mw[o][0] = um__mip(t, w0, l0); v->mw[o][1] = um__mip(t, w0, l1);
            v->mw[o][2] = um__mip(t, w1, l0); v->mw[o][3] = um__mip(t, w1, l1);
            v->mwk[o][0] = kw; v->mwk[o][1] = kl;
        }
    }
    /* the filter: cutoff in semitones (0: about 16 Hz, 127 past hearing), its envelope by velocity, keytrack about
       C3, the modulation, CC 74 around the knob */
    float semis = P[P_CUTOFF] + 12.0f + P[P_F_ENVAMT] / 64.0f * 96.0f * fe * velf(P[P_F_VELO], v->vel) +
                  P[P_F_KEY] / 63.0f * ((float)v->note - 60.0f) + P[P_F_MAMT] / 64.0f * 72.0f * src[(int)u->p[P_F_MSRC]] * ctl[(int)u->p[P_F_MCTRL]] +
                  (u->bright - 0.5f) * 72.0f;
    float fhz = clampf(mtof(clampf(semis, 0.0f, 140.0f)), 10.0f, 0.42f * u->osr);
    v->gc0 = v->gc > 0 ? v->gc : 1.0f - expf(-2.0f * PI_F * fhz / u->osr);
    v->gc = 1.0f - expf(-2.0f * PI_F * fhz / u->osr);
    v->kres = 1.55f * clampf(P[P_RES] / 127.0f, 0, 1);
    /* the VCA */
    v->gain0 = v->gain;
    v->gain = ae * P[P_A_ENVAMT] / 127.0f * velf(P[P_A_VELO], v->vel);
    v->pan0 = v->pan;
    v->pan = clampf((P[P_PAN] + P[P_PAN_MAMT] * src[(int)u->p[P_PAN_MSRC]]) / 64.0f + v->unipan, -1, 1);
}

/* ------------------------------------------------------------------------- render --- */
static inline float read_modern(const voice_t *v, int o, float ph)
{
    float x = ph * UM_WAVELEN;
    int i0 = (int)x;
    float f = x - (float)i0;
    i0 &= UM_WAVELEN - 1;
    int i1 = (i0 + 1) & (UM_WAVELEN - 1);
    const float *const *w = v->mw[o];
    float a = w[0][i0] + (w[0][i1] - w[0][i0]) * f, b = w[1][i0] + (w[1][i1] - w[1][i0]) * f;
    float c = w[2][i0] + (w[2][i1] - w[2][i0]) * f, d = w[3][i0] + (w[3][i1] - w[3][i0]) * f;
    float kl = v->mwk[o][1];
    float lo = a + (b - a) * kl, hi = c + (d - c) * kl;
    return lo + (hi - lo) * v->mwk[o][0];
}

void um_render(um_t *u, float *L, float *R, int n)
{
    const float dt = 1.0f / u->sr;
    const int os = u->os;
    const int modern = (int)u->p[P_OSCMODE] == MODE_MODERN;
    const int bug = !modern && u->p[P_ASICBUG] > 0.5f;
    const int sync = modern && u->p[P_SYNC] > 0.5f;
    float accL[MAXOS], accR[MAXOS];
    for (int i = 0; i < n; i++) {
        if (u->ctl <= 0) {
            u->ctl = CB;
            float dtb = dt * CB;
            const float sm = 1.0f - expf(-dtb / 0.008f);
            for (int p = 0; p < UM_NPARAM; p++) u->ps[p] += (u->p[p] - u->ps[p]) * sm;
            lfo_tick(u, dtb);
            for (int k = 0; k < UM_MAXVOICES; k++) if (u->v[k].on) voice_control(u, &u->v[k], dtb);
        }
        /* the clock (the arp, the synced LFOs): the host's while it plays and the arp follows it, else its own */
        if ((int)u->p[P_AR_SYNC] == AS_HOST && u->host_playing && u->host_bpm > 1.0)
            u->ppq = u->host_ppq + (double)i * u->host_bpm / 60.0 * (double)dt;
        else u->ppq += arp_bpm(u) / 60.0 * (double)dt;
        arp_tick(u);

        const float ramp = (float)(CB - u->ctl) / (float)CB;   /* where in the block: 0 .. 15/16 */
        u->ctl--;
        const float gmix1 = u->ps[P_MIX_O1] / 64.0f, gmix2 = u->ps[P_MIX_O2] / 64.0f;
        const float gnoise = u->ps[P_MIX_NOISE] / 64.0f, gring = modern ? u->ps[P_MIX_RING] / 64.0f : 0.0f;
        for (int s = 0; s < os; s++) { accL[s] = 0; accR[s] = 0; }
        /* pink noise, one source for all (Paul Kellet's filter on white), at the oversampled rate */
        float noise[MAXOS];
        for (int s = 0; s < os; s++) {
            float w = rndf(&u->seed), *b = u->pk;
            b[0] = 0.99886f * b[0] + w * 0.0555179f; b[1] = 0.99332f * b[1] + w * 0.0750759f;
            b[2] = 0.96900f * b[2] + w * 0.1538520f; b[3] = 0.86650f * b[3] + w * 0.3104856f;
            b[4] = 0.55000f * b[4] + w * 0.5329522f; b[5] = -0.7616f * b[5] - w * 0.0168980f;
            noise[s] = (b[0] + b[1] + b[2] + b[3] + b[4] + b[5] + b[6] + w * 0.5362f) * 0.18f;
            b[6] = w * 0.115926f;
        }
        for (int k = 0; k < UM_MAXVOICES; k++) {
            voice_t *v = &u->v[k];
            if (!v->on) continue;
            if (v->fresh || (modern ? !v->mw[0][0] : !v->cw[0])) { v->fresh = 0; voice_control(u, v, 0.0f); if (!v->on) continue; }
            float d1 = v->dt0[0] + (v->dt[0] - v->dt0[0]) * ramp, d2 = v->dt0[1] + (v->dt[1] - v->dt0[1]) * ramp;
            float gc = v->gc0 + (v->gc - v->gc0) * ramp;
            float g = v->gain0 + (v->gain - v->gain0) * ramp;
            float pan = v->pan0 + (v->pan - v->pan0) * ramp;
            float kres = v->kres;
            float a = (pan + 1.0f) * 0.25f * PI_F;
            float gl = cosf(a) * 1.4142f * g, gr = sinf(a) * 1.4142f * g;
            for (int s = 0; s < os; s++) {
                float o1, o2;
                if (modern) {
                    o1 = read_modern(v, 0, v->ph[0]);
                    o2 = read_modern(v, 1, v->ph[1]);
                } else {
                    o1 = (float)v->cw[0][(int)(v->ph[0] * UM_WAVELEN) & (UM_WAVELEN - 1)] * (1.0f / 127.0f);
                    o2 = (float)v->cw[1][(int)(v->ph[1] * UM_WAVELEN) & (UM_WAVELEN - 1)] * (1.0f / 127.0f);
                }
                v->ph[0] += d1;
                int wrap = 0; float frac = 0;
                if (v->ph[0] >= 1.0f) { v->ph[0] -= 1.0f; wrap = 1; frac = v->ph[0] / d1; }
                v->ph[1] += d2;
                if (sync && wrap) v->ph[1] = frac * d2;
                if (v->ph[1] >= 1.0f) v->ph[1] -= floorf(v->ph[1]);
                float mx = o1 * gmix1 + o2 * gmix2;
                if (bug) mx = mx - 2.0f * floorf((mx + 1.0f) * 0.5f);   /* the old chip: the sum overflows and wraps */
                mx += noise[s] * gnoise + o1 * o2 * gring;
                /* into the filter: clean to about 75 on one oscillator, then into saturation */
                float x = tanh_f(mx * 0.82f);
                float fb = 0.5f * (v->y[3] + v->fbz);
                v->fbz = v->y[3];
                float xin = x * 0.8f;
                float uu = tanh_f(xin * (1.0f + 1.1f * kres) - 4.0f * kres * (fb - 0.2f * xin));
                v->y[0] += gc * (uu - v->y[0]); float t0 = tanh_f(v->y[0]);
                v->y[1] += gc * (t0 - v->y[1]); float t1 = tanh_f(v->y[1]);
                v->y[2] += gc * (t1 - v->y[2]);
                v->y[3] += gc * (tanh_f(v->y[2]) - v->y[3]);
                float y = v->y[3] * (1.0f + 0.55f * kres) * 1.25f;
                accL[s] += y * gl;
                accR[s] += y * gr;
            }
        }
        float out[2];
        for (int c = 0; c < 2; c++) {
            float *acc = c ? accR : accL;
            float o;
            if (os == 1) o = acc[0];
            else {
                int m = os;
                float buf[MAXOS];
                memcpy(buf, acc, sizeof(float) * (size_t)os);
                int st = os == 8 ? 2 : os == 4 ? 1 : 0;
                while (m > 1) {
                    for (int j = 0; j < m / 2; j++) buf[j] = hb_down(&u->hb[c][st], HB_C[st], HB_N[st], buf[2 * j], buf[2 * j + 1]);
                    m /= 2; st--;
                }
                o = buf[0];
            }
            float dc = o - u->dcx[c] + 0.9995f * u->dcy[c];
            u->dcx[c] = o; u->dcy[c] = dc;
            float vol = u->ps[P_VOLUME] / 127.0f;
            out[c] = tanh_f(dc * 0.6f * 1.3f) / 1.3f * vol * vol * 1.6f;
        }
        L[i] = out[0];
        R[i] = out[1];
        float pk = fabsf(out[0]) > fabsf(out[1]) ? fabsf(out[0]) : fabsf(out[1]);
        u->level = pk > u->level ? pk : u->level * 0.99995f;
    }
    if (u->host_playing) u->host_ppq += (double)n * u->host_bpm / 60.0 * (double)dt;
}

/* ----------------------------------------------------------------------- the panel --- */
int um_active(const um_t *u) { int c = 0; for (int i = 0; i < UM_MAXVOICES; i++) if (u->v[i].on) c++; return c; }
float um_level(const um_t *u) { return u->level; }
static const voice_t *newest(const um_t *u)
{
    const voice_t *b = 0;
    for (int i = 0; i < UM_MAXVOICES; i++) if (u->v[i].on && (!b || u->v[i].age > b->age)) b = &u->v[i];
    return b;
}
float um_wave_now(const um_t *u, int osc)
{
    const voice_t *v = newest(u);
    if (v) return v->wpos[osc & 1];
    return u->p[P_OSC(osc & 1, OP_WAVE)];
}
float um_env_now(const um_t *u, int env)
{
    const voice_t *v = newest(u);
    if (!v) return 0;
    switch (env) { case 0: return v->fe.lvl; case 1: return v->ae.lvl; case 2: return v->we.lvl; default: return v->fr.lvl; }
}
float um_lfo_now(const um_t *u, int l) { return u->lfo_v[l & 1]; }
int um_arp_step(const um_t *u) { return arp_on(u) && u->nlatched ? (int)(((u->arp_step % 16) + 16) % 16) : -1; }
