/* SPDX-License-Identifier: GPL-3.0-only */
/* SCANLINE's sound. Everything here runs in the audio interrupt (or is set up for it by the main loop).
 *
 *   THE TABLE     a wavetable: 64 waves in a row, each one cycle of 128 samples, 8 bits. Eight are made in
 *                 tools/gen_tables.py (HARMONICS, RESONANT, PULSE, VOICES, ORGAN, SYNC, BELLS, DIGITAL); the ninth,
 *                 YOURS, is the one you draw (dinghy.c: EDIT, DRAW).
 *   THE SCAN      where a voice reads in the table: WAVE (where it starts), then the SCAN envelope carries it SCAN
 *                 waves further (or back) in SCAN TIME, KEY SCAN moves it with the note, the LFO can rock it. The
 *                 wave changes in steps, one wave to the next, as the early wavetable synths did it: that stepping is
 *                 the sound (MODE: STEPPED; SMOOTH fades from wave to wave; RAW reads the 8 bits as they are).
 *   A VOICE       six of them: a wavetable oscillator (and a SUB, a square an octave down), then a 4-pole low-pass
 *                 filter with resonance and a soft drive (CUTOFF, RESO, ENV: its own decaying envelope, KEY), then
 *                 the loudness envelope (ATTACK, DECAY, SUSTAIN, RELEASE). GLIDE: from the last note to the new one.
 *   HOLD          SEL: the notes you let go keep sounding until HOLD is off again.
 *   THE SPACE     a reverb and a tempo echo, in parallel after the voices. The voices stand a little apart, left and
 *                 right.
 *   THE LIMITER   last: a DC blocker, a peak limiter, a soft ceiling.
 *
 * Every number is an integer (no FPU): pitches in 1/256 semitone (Q8), levels Q15 (32768 = 1.0), a place in the table
 * in 1/256 of a wave. The control rate is a block of 16 frames; the voices run at the full 44.1 kHz. */
#include "scanline_tables.h"

static int32_t bend_q12(void);                  /* (MIDI pitch bend: kit_midi.h) */
#define SUB 16u
#define Q15 32767
#define NV 6u                                   /* voices */
#define ECHO_N 65536u                           /* 1.49 s */
#define QUARTER_TURN 0x40000000u
#define TABLES (WT_TABLES + 1u)                 /* (the eight, and YOURS) */
#define T_YOURS WT_TABLES
#define WAVE_TOP ((int32_t)(WT_WAVES - 1u) * 256)

#ifdef DINGHY_HOST
#define POOL
#else
#define POOL __attribute__((section(".pool")))
#endif

static inline int32_t sinq(uint32_t ph)         /* 2^32 a cycle -> -32767..32767 */
{
    uint32_t i = ph >> 22, f = (ph >> 6) & 0xFFFFu;
    int32_t a = sine1k[i], b = sine1k[i + 1u];
    return a + (((b - a) * (int32_t)f) >> 16);
}
static inline int32_t cosq(uint32_t ph) { return sinq(ph + QUARTER_TURN); }
static inline int32_t clampi(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline int32_t mul15(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 15); }
static inline int32_t softq(int32_t v)          /* tanh-like, Q15 in (+-4.0 = +-131072) -> Q15 out (+-32767) */
{
    v = clampi(v, -131072, 131071) + 131072;
    uint32_t i = (uint32_t)v >> 8, f = (uint32_t)v & 255u;
    int32_t a = soft_tab[i], b = soft_tab[i + 1u];
    return a + (((b - a) * (int32_t)f) >> 8);
}
static uint32_t rnd_next(uint32_t *s) { *s = *s * 1664525u + 1013904223u; return *s >> 16; }   /* 0..65535 */

static uint32_t pitch_inc(int32_t p)            /* a pitch (Q8 semitones) -> the phase step a 44.1 kHz frame */
{
    p = clampi(p, 0, 135 * 256);
    uint32_t oct = (uint32_t)p / 3072u, r = (uint32_t)p - oct * 3072u, i = r >> 2, f = r & 3u;
    uint32_t a = exp2_q30[i], ratio = a + (((exp2_q30[i + 1u] - a) * f) >> 2);
    return (uint32_t)(((uint64_t)INC_NOTE0 * ratio) >> 30) << oct;
}
static uint32_t pitch_hz_q8(int32_t p)          /* a pitch -> Hz (Q8) */
{
    p = clampi(p, 0, 127 * 256 + 255);
    uint32_t n = (uint32_t)p >> 8, f = (uint32_t)p & 255u;
    return (uint32_t)(((uint64_t)hz_q8[n] * exp2_q30[f >> 2]) >> 30);
}

/* ============================================================================================ YOURS: the table drawn
 * Two copies: the audio reads one while the main loop builds the other, then they swap. */
static int8_t yours_buf[2][WT_WAVES * WT_LEN] POOL;
static volatile uint32_t yours_ix;
static const int8_t *table_of(uint32_t t)
{
    return t < WT_TABLES ? &wt[t * WT_WAVES * WT_LEN] : yours_buf[yours_ix & 1u];
}

/* ============================================================================ the main loop's settings (published) */
enum { M_STEPPED, M_SMOOTH, M_RAW, MODES };
static const char *const mode_names[MODES] = {"STEPPED", "SMOOTH", "RAW 8-BIT"};
enum { LT_VIBRATO, LT_WAVE, LT_CUTOFF, LT_VOLUME, LFO_TARGETS };
static const char *const lfo_target_names[LFO_TARGETS] = {"VIBRATO", "WAVE", "CUTOFF", "VOLUME"};
enum { LS_SINE, LS_TRIANGLE, LS_SQUARE, LS_RANDOM, LFO_SHAPES };
static const char *const lfo_shape_names[LFO_SHAPES] = {"SINE", "TRIANGLE", "SQUARE", "RANDOM"};

/* the oscillator and the scan */
static volatile uint32_t w_table;               /* TABLE: 0..7, 8 = YOURS */
static volatile int32_t w_pos = 0;              /* WAVE: where the scan starts (Q8 waves) */
static volatile int32_t w_scan = 32 * 256;      /* SCAN: how far the scan goes (Q8 waves, + up the table, - down) */
static volatile int32_t w_scan_step = 1 << 16;  /* SCAN TIME: the scan envelope's rise a block (Q24 of the way) */
static volatile int32_t w_keyscan = 0;          /* KEY SCAN: waves a semitone from C4 (Q16 of a wave) */
static volatile uint32_t w_mode = M_STEPPED;
static volatile int32_t w_sub = 0;              /* SUB: the square an octave down (Q15) */
/* the filter */
static volatile int32_t f_cut = 400;            /* CUTOFF: quarter semitones from MIDI note 0 */
static volatile int32_t f_fb = 0;               /* RESO: the feedback, Q12 (4.0 rings by itself) */
static volatile int32_t f_env = 0;              /* ENV: the filter envelope's reach, quarter semitones */
static volatile int32_t f_fall = 16000000;      /* DECAY: the filter envelope's fall a block (Q24) */
static volatile int32_t f_key = 128;            /* KEY: the cutoff follows the note, Q8 (256 = all the way) */
/* the loudness */
static volatile int32_t a_step = 8000;          /* ATTACK: the rise a block, Q15 */
static volatile int32_t a_fall = 16000000;      /* DECAY: the fall to SUSTAIN a block (Q24) */
static volatile int32_t a_sus = 24000;          /* SUSTAIN, Q15 */
static volatile int32_t a_rel = 16000000;       /* RELEASE: the fall a block after the key (Q24) */
static volatile int32_t glide_q15 = Q15;        /* GLIDE: the move a block toward the new note (Q15; Q15 = at once) */
static volatile uint32_t hold_on;               /* SEL: the notes let go keep sounding */
/* LFO, FX, level */
static volatile uint32_t lfo_inc, lfo_on_now;
static volatile int32_t lfo_depth_q15, lfo_target, lfo_shape;
static volatile int32_t rev_size_q15 = 16000, rev_mix_q15 = 9000;
static volatile int32_t echo_len = 22050, echo_fb_q15, echo_mix_q15;
static volatile int32_t level_q15 = 26000;
static volatile uint32_t fx_bpm = 120;

/* for the screen */
static volatile int32_t v_pos_pub[NV];          /* where each voice reads in the table (Q8 waves; -1: silent) */
static volatile int32_t v_env_pub[NV];          /* how loud it is now */
static volatile int32_t v_pitch_pub[NV];
static volatile int32_t f_cut_pub;              /* the newest voice's cutoff now (quarter semitones) */
static volatile int32_t newest_pub = -1;        /* the newest voice sounding */
static volatile int32_t out_lev_pub, lim_pub = Q15;
static volatile uint32_t lfo_ph_pub;

/* ======================================================================================= the notes (queue) */
enum { EV_OFF, EV_ON, EV_ALL_OFF };
typedef struct { uint8_t type, note; int16_t pitch; } nev_t;   /* pitch Q8 (the scale already in it) */
#define NQ 64u
static nev_t nq[NQ];
static volatile uint32_t nq_w, nq_r;
static void ev_send(uint8_t type, uint8_t note, int32_t pitch)   /* (the main loop) */
{
    if (nq_w - nq_r >= NQ) return;
    nev_t e = {type, note, (int16_t)pitch};
    nq[nq_w % NQ] = e;
    nq_w++;
}
static void note_send(uint8_t on, uint8_t note, int32_t pitch, int32_t vel)   /* (on 2 = all off) */
{
    (void)vel;
    ev_send(on == 2u ? EV_ALL_OFF : on ? EV_ON : EV_OFF, note, pitch);
}

/* ============================================================================================== the voices */
enum { ST_IDLE, ST_ATTACK, ST_DECAY, ST_RELEASE };
typedef struct {
    uint32_t ph, phs;                           /* the wave's phase, the SUB's */
    int32_t pitch, target;                      /* Q8 */
    int32_t env, fenv, senv;                    /* loudness (Q15), the filter's envelope (Q15), the scan's (Q24) */
    int32_t y[4];                               /* the filter's four poles */
    int32_t amp;                                /* Q15, as last block left it */
    uint32_t age;
    uint8_t stage, note, gate, held;            /* held: let go while HOLD was on */
} voice_t;
static voice_t vo[NV];
static uint32_t v_age;
static int32_t last_pitch = 60 * 256;

static void voice_on(uint8_t note, int32_t pitch, int32_t vel)
{
    (void)vel;
    uint32_t pick = NV, oldest = 0xFFFFFFFFu;
    for (uint32_t i = 0; i < NV; i++)          /* the same note again: that voice */
        if (vo[i].stage != ST_IDLE && vo[i].note == note) { pick = i; break; }
    if (pick == NV)
        for (uint32_t i = 0; i < NV; i++) if (vo[i].stage == ST_IDLE) { pick = i; break; }
    if (pick == NV)                             /* none free: the oldest let go, else the oldest */
        for (uint32_t pass = 0; pass < 2u && pick == NV; pass++)
            for (uint32_t i = 0; i < NV; i++)
                if ((pass || !vo[i].gate) && vo[i].age < oldest) { oldest = vo[i].age; pick = i; }
    voice_t *v = &vo[pick];
    v->target = clampi(pitch, 12 * 256, 120 * 256);
    v->pitch = glide_q15 >= Q15 ? v->target : last_pitch;
    last_pitch = v->target;
    v->note = note;
    v->gate = 1;
    v->held = 0;
    v->stage = ST_ATTACK;
    v->fenv = Q15;
    v->senv = 0;
    v->age = ++v_age;
}
static void voice_off(uint8_t note, uint32_t keep)   /* keep: HOLD keeps it sounding (the keys; not the ARP, the SEQ) */
{
    for (uint32_t i = 0; i < NV; i++) {
        voice_t *v = &vo[i];
        if (!v->gate || v->note != note) continue;
        v->gate = 0;
        if (keep) v->held = 1; else v->stage = ST_RELEASE;
    }
}
static void voices_all_off(void)
{
    for (uint32_t i = 0; i < NV; i++) { vo[i].gate = 0; vo[i].held = 0; if (vo[i].stage != ST_IDLE) vo[i].stage = ST_RELEASE; }
}

/* ---- the ARP (in the ISR: on the clock's ticks while it runs, else on its own grid at the tempo) */
enum { AP_UP, AP_DOWN, AP_UPDOWN, AP_RANDOM, AP_ORDER, ARP_PATTERNS };
static const char *const arp_pattern_names[ARP_PATTERNS] = {"UP", "DOWN", "UP DOWN", "RANDOM", "AS PLAYED"};
static const uint8_t arp_div[] = {24, 16, 12, 8, 6, 4, 3};      /* ticks of 24 a quarter */
static const char *const arp_rate_names[] = {"1/4", "1/4 T", "1/8", "1/8 T", "1/16", "1/16 T", "1/32"};
#define ARP_RATES (sizeof arp_div)
#define HELD_MAX 16u
static struct { uint8_t note[HELD_MAX]; int16_t pitch[HELD_MAX]; uint8_t n; } held_pub;   /* as played (main loop) */
static volatile uint32_t held_seq;
static volatile uint32_t arp_on, arp_pattern, arp_rate = 4, arp_octaves = 1, arp_gate_q8 = 128;
static uint32_t arp_pos, arp_rnd = 0x2545F491u, arp_grid, arp_last_clk = ~0u, arp_gate_left;
static uint8_t arp_note_on, arp_sounding;
static volatile int32_t arp_step_pub = -1;

static void arp_fire(void)
{
    uint8_t n = held_pub.n;
    if (arp_note_on) { voice_off(arp_sounding, 0); arp_note_on = 0; }
    if (!n) return;
    uint8_t idx[HELD_MAX];                      /* the held notes, low to high (or as played) */
    for (uint8_t i = 0; i < n; i++) idx[i] = i;
    if (arp_pattern != AP_ORDER)
        for (uint8_t i = 1; i < n; i++) { uint8_t t = idx[i]; int8_t j = (int8_t)i - 1;
            while (j >= 0 && held_pub.pitch[idx[j]] > held_pub.pitch[t]) { idx[j + 1] = idx[j]; j--; } idx[j + 1] = t; }
    uint32_t oct = arp_octaves ? arp_octaves : 1u, len = n * oct, i;
    switch (arp_pattern) {
    case AP_DOWN: i = len - 1u - arp_pos % len; break;
    case AP_UPDOWN: { uint32_t per = len > 1u ? 2u * len - 2u : 1u, p = arp_pos % per; i = p < len ? p : per - p; break; }
    case AP_RANDOM: i = rnd_next(&arp_rnd) % len; break;
    default: i = arp_pos % len; break;
    }
    arp_pos++;
    uint8_t k = idx[i % n];
    int32_t pitch = held_pub.pitch[k] + (int32_t)(i / n) * 3072;
    arp_sounding = (uint8_t)clampi(held_pub.note[k] + (int32_t)(i / n) * 12, 0, 127);
    voice_on(arp_sounding, pitch, 0);
    arp_note_on = 1;
    arp_step_pub = (int32_t)i;
}

/* ---- the SEQ: 32 steps, a note each (0 = a rest), played while the transport runs */
#define SEQ_MAX 32u
static struct { uint8_t note[SEQ_MAX]; uint8_t n; } seq;   /* (the main loop writes; the ISR reads) */
static volatile uint32_t seq_rate = 4, seq_gate_q8 = 160;
static volatile int32_t seq_step_pub = -1;
static uint8_t seq_note_on, seq_sounding;
static uint32_t seq_gate_left, seq_last_step = ~0u;
static int32_t seq_pitch_of(uint8_t note);      /* (the scale: dinghy.c) */

static void seq_arp_block(uint32_t n)
{
    uint32_t bpm = fx_bpm ? fx_bpm : 120u;
    uint32_t step_frames = 110250u * arp_div[arp_rate % ARP_RATES] / bpm;   /* 44100 x 60 / 24 / bpm x ticks */
    uint8_t tick = 0;
    if (clk_run) {
        uint32_t t = clk_tick / arp_div[arp_rate % ARP_RATES];
        if (t != arp_last_clk) { arp_last_clk = t; tick = 1; arp_grid = 0; } else arp_grid += n;
    } else {
        arp_last_clk = ~0u;
        arp_grid += n;
        if (arp_grid >= step_frames) { arp_grid -= step_frames; if (arp_grid >= step_frames) arp_grid = 0; tick = 1; }
    }
    static uint8_t had_notes;
    uint8_t notes = held_pub.n != 0 && arp_on;
    if (notes && !had_notes) { arp_pos = 0; arp_fire(); arp_gate_left = step_frames * arp_gate_q8 >> 8; tick = 0; }
    if (!notes && had_notes && arp_note_on) { voice_off(arp_sounding, 0); arp_note_on = 0; arp_step_pub = -1; }
    had_notes = notes;
    if (notes && tick) { arp_fire(); arp_gate_left = step_frames * arp_gate_q8 >> 8; }
    if (arp_note_on) { if (arp_gate_left > n) arp_gate_left -= n; else { voice_off(arp_sounding, 0); arp_note_on = 0; } }

    /* the SEQ */
    if (clk_run && seq.n) {
        uint32_t per = arp_div[seq_rate % ARP_RATES], abs = clk_tick / per, s = abs % seq.n;
        if (abs != seq_last_step) {
            seq_last_step = abs;
            if (seq_note_on) { voice_off(seq_sounding, 0); seq_note_on = 0; }
            seq_step_pub = (int32_t)s;
            if (seq.note[s]) {
                seq_sounding = seq.note[s];
                voice_on(seq_sounding, seq_pitch_of(seq_sounding), 0);
                seq_note_on = 1;
                seq_gate_left = 110250u * per / bpm * seq_gate_q8 >> 8;
            }
        }
        if (seq_note_on) { if (seq_gate_left > n) seq_gate_left -= n; else { voice_off(seq_sounding, 0); seq_note_on = 0; } }
    } else {
        if (seq_note_on) { voice_off(seq_sounding, 0); seq_note_on = 0; }
        seq_step_pub = -1;
        seq_last_step = ~0u;
    }
}

/* ============================================================================================== the LFO */
static uint32_t lfo_ph, lfo_rnd = 0x1234567u;
static int32_t lfo_hold, lfo_prev_half;
static int32_t lfo_value(uint32_t ph)           /* -32767 .. 32767 */
{
    switch (lfo_shape) {
    case LS_TRIANGLE: { int32_t t = (int32_t)(ph >> 16); return t < 32768 ? t * 2 - 32767 : (65535 - t) * 2 - 32767; }
    case LS_SQUARE: return ph < 0x80000000u ? 32767 : -32767;
    case LS_RANDOM:
        if ((int32_t)(ph >> 31) != lfo_prev_half) { lfo_prev_half = (int32_t)(ph >> 31); lfo_hold = (int32_t)rnd_next(&lfo_rnd) - 32768; }
        return lfo_hold;
    default: return sinq(ph);
    }
}

/* ============================================================================================== the space */
#define RV_C 4u
#define RV_A 4u
static const uint16_t rv_comb_len[RV_C] = {3203, 3407, 2957, 3613};
static const uint16_t rv_ap_len[RV_A] = {556, 441, 579, 337};
static int16_t rv_comb[RV_C][4096] POOL;
static int16_t rv_ap[RV_A][1024] POOL;
static uint32_t rv_w;
static int32_t rv_lp[RV_C];
static int16_t echo_buf[ECHO_N] POOL;
static uint32_t echo_w;
static int32_t echo_lp;

static inline int32_t allpass(uint32_t i, int32_t x)
{
    uint32_t L = rv_ap_len[i];
    int32_t d = rv_ap[i][(rv_w - L) & 1023u];
    int32_t v = x + (d >> 1);
    rv_ap[i][rv_w & 1023u] = (int16_t)clampi(v, -32767, 32767);
    return d - (v >> 1);
}

/* ==================================================================================== a voice's numbers for a block */
typedef struct {
    const int8_t *wa, *wb;                      /* the wave it reads, the next one (SMOOTH) */
    uint32_t inc;
    int32_t xf;                                 /* SMOOTH: how far toward wb (0..256) */
    int32_t k, fb;                              /* the filter: the poles' coefficient (Q14), the feedback (Q12) */
    int32_t amp0, amp_step, sub;
    int32_t gl, gr;
    uint8_t raw, pad[3];
} vblock_t;
static const int16_t pan_l[NV] = {26000, 20000, 23170, 18000, 24500, 21500};
static const int16_t pan_r[NV] = {20000, 26000, 23170, 28000, 21500, 24500};

/* one sample of a wave (Q15): the 128 samples read with the phase's top 7 bits, the next 8 bits between them */
static inline int32_t wave_at(const int8_t *w, uint32_t ph, uint8_t raw)
{
    uint32_t i = ph >> 25;
    int32_t a = w[i];
    if (raw) return a << 8;
    int32_t b = w[(i + 1u) & (WT_LEN - 1u)], f = (int32_t)(ph >> 17) & 255;
    return (a << 8) + (b - a) * f;
}

/* ================================================================================================ the block */
static int32_t out_dc[2], lim_env;

static void scanline_block(int32_t *out, uint32_t frames)
{
    /* ---- the events from the main loop */
    while (nq_r != nq_w) {
        nev_t e = nq[nq_r % NQ];
        nq_r++;
        switch (e.type) {
        case EV_ON: voice_on(e.note, e.pitch, 0); break;
        case EV_OFF: voice_off(e.note, hold_on); break;
        default: voices_all_off(); break;
        }
    }
    if (!hold_on)                               /* HOLD let go: the notes it kept go too */
        for (uint32_t i = 0; i < NV; i++) if (vo[i].held) { vo[i].held = 0; vo[i].stage = ST_RELEASE; }
    int32_t bend = bend_q12() >> 4;             /* (MIDI pitch bend, Q8) */

    for (uint32_t b = 0; b < frames; b += SUB) {
        uint32_t n = frames - b < SUB ? frames - b : SUB;
        seq_arp_block(n);

        /* ---- the LFO */
        lfo_ph += lfo_inc * n;
        lfo_ph_pub = lfo_ph;
        int32_t lfo = lfo_on_now ? mul15(lfo_value(lfo_ph), lfo_depth_q15) : 0;
        int32_t l_vib = 0, l_wave = 0, l_cut = 0, l_vol = 0;
        switch (lfo_target) {
        case LT_VIBRATO: l_vib = (lfo * 64) >> 15; break;            /* (a quarter of a semitone either way) */
        case LT_WAVE: l_wave = (lfo * 32) >> 7; break;               /* (32 waves either way) */
        case LT_CUTOFF: l_cut = (lfo * 144) >> 15; break;            /* (three octaves either way) */
        default: l_vol = (lfo_depth_q15 - lfo) >> 1; break;           /* (down from full, never up) */
        }

        /* ---- each voice: its envelopes, where it reads, its filter */
        const int8_t *tb = table_of(w_table);
        uint32_t mode = w_mode;
        vblock_t vb[NV];
        uint8_t live[NV];
        int32_t newest = -1;
        uint32_t newest_age = 0;
        for (uint32_t i = 0; i < NV; i++) {
            voice_t *v = &vo[i];
            switch (v->stage) {
            case ST_ATTACK: v->env += a_step; if (v->env >= Q15) { v->env = Q15; v->stage = ST_DECAY; } break;
            case ST_DECAY: v->env = a_sus + (int32_t)(((int64_t)(v->env - a_sus) * (a_fall >> 9)) >> 15); break;
            case ST_RELEASE:
                v->env = (int32_t)(((int64_t)v->env * (a_rel >> 9)) >> 15);
                if (v->env < 16) { v->env = 0; v->stage = ST_IDLE; }
                break;
            default: v->env = 0; break;
            }
            v->fenv = (int32_t)(((int64_t)v->fenv * (f_fall >> 9)) >> 15);
            v->senv += w_scan_step;
            if (v->senv > (1 << 24)) v->senv = 1 << 24;
            v->pitch += mul15(v->target - v->pitch, glide_q15);
            if (v->target - v->pitch < 2 && v->pitch - v->target < 2) v->pitch = v->target;

            int32_t p = v->pitch + l_vib + bend;
            int32_t pos = w_pos + (int32_t)(((int64_t)w_scan * (v->senv >> 9)) >> 15)
                        + ((w_keyscan * (v->pitch - 60 * 256)) >> 16) + l_wave;
            pos = clampi(pos, 0, WAVE_TOP);
            vblock_t *q = &vb[i];
            uint32_t wi = mode == M_SMOOTH ? (uint32_t)pos >> 8 : (uint32_t)(pos + 128) >> 8;
            if (wi > WT_WAVES - 1u) wi = WT_WAVES - 1u;
            q->wa = tb + wi * WT_LEN;
            q->wb = tb + (wi < WT_WAVES - 1u ? wi + 1u : wi) * WT_LEN;
            q->xf = mode == M_SMOOTH ? pos & 255 : 0;
            q->raw = mode == M_RAW;
            q->inc = pitch_inc(p);
            int32_t c = f_cut + mul15(v->fenv, f_env) + ((f_key * (v->pitch - 60 * 256)) >> 14) + l_cut;
            c = clampi(c, 0, 4 * 136);
            q->k = (int32_t)(lp_k[c] >> 2);
            if (q->k > 15000) q->k = 15000;      /* (the poles stay stable at the top) */
            q->fb = f_fb;
            q->sub = w_sub;
            int32_t amp = l_vol ? mul15(v->env, Q15 - l_vol) : v->env;
            q->amp0 = v->amp;
            q->amp_step = (amp - v->amp) / (int32_t)SUB;
            v->amp = amp;
            q->gl = pan_l[i];
            q->gr = pan_r[i];
            live[i] = v->stage != ST_IDLE || q->amp0 != 0;
            v_pos_pub[i] = v->stage != ST_IDLE ? pos : -1;
            v_env_pub[i] = v->env;
            v_pitch_pub[i] = v->pitch;
            if (v->stage != ST_IDLE && v->age >= newest_age) { newest_age = v->age; newest = (int32_t)i; f_cut_pub = c; }
        }
        newest_pub = newest;

        int32_t rsize = rev_size_q15, rmix = rev_mix_q15;
        int32_t rfb = 22938 + (int32_t)(((int64_t)rsize * 8520) >> 15);
        int32_t rdamp = 9000 + (int32_t)(((int64_t)(Q15 - rsize) * 12000) >> 15);
        uint32_t rlen[RV_C];
        for (uint32_t c = 0; c < RV_C; c++) rlen[c] = 900u + (uint32_t)(((uint64_t)(rv_comb_len[c] - 900u) * (uint32_t)rsize) >> 15);
        uint32_t elen = (uint32_t)clampi(echo_len, 64, (int32_t)ECHO_N - 4);
        int32_t efb = echo_fb_q15, emix = echo_mix_q15, lvl = level_q15;

        for (uint32_t s = 0; s < n; s++) {
            int32_t sl = 0, sr = 0;
            for (uint32_t i = 0; i < NV; i++) {
                if (!live[i]) continue;
                vblock_t *q = &vb[i];
                voice_t *v = &vo[i];
                v->ph += q->inc;
                int32_t x = wave_at(q->wa, v->ph, q->raw);
                if (q->xf) x += ((wave_at(q->wb, v->ph, 0) - x) * q->xf) >> 8;
                if (q->sub) { v->phs += q->inc >> 1; x += v->phs < 0x80000000u ? q->sub : -q->sub; }
                /* the filter: four one-pole low-passes, the last one fed back (RESO), driven softly */
                int32_t *y = v->y;
                int32_t in = softq(x - ((q->fb * y[3]) >> 12));
                y[0] += ((in - y[0]) * q->k) >> 14;
                y[1] += ((y[0] - y[1]) * q->k) >> 14;
                y[2] += ((y[1] - y[2]) * q->k) >> 14;
                y[3] += ((y[2] - y[3]) * q->k) >> 14;
                int32_t a = q->amp0 + q->amp_step * (int32_t)s;
                int32_t o = mul15(y[3] + mul15(y[3], q->fb << 1), a) >> 1;   /* (RESO takes some level: given back) */
                sl += mul15(o, q->gl);
                sr += mul15(o, q->gr);
            }
            int32_t dl = sl, dr = sr;
            int32_t dry = (dl + dr) >> 1;
            /* the reverb */
            int32_t rin = dry >> 2, racc = 0;
            for (uint32_t c = 0; c < RV_C; c++) {
                int32_t d = rv_comb[c][(rv_w - rlen[c]) & 4095u];
                rv_lp[c] += (int32_t)(((int64_t)(d - rv_lp[c]) * (Q15 - rdamp)) >> 15);
                rv_comb[c][rv_w & 4095u] = (int16_t)clampi(rin + mul15(rv_lp[c], rfb), -32767, 32767);
                racc += d;
            }
            racc >>= 1;
            int32_t rl = allpass(1, allpass(0, racc)), rr = allpass(3, allpass(2, racc));
            rv_w++;
            /* the echo */
            int32_t e = echo_buf[(echo_w - elen) & (ECHO_N - 1u)] * 2;
            echo_lp += (e - echo_lp) >> 2;
            e = echo_lp;
            echo_buf[echo_w & (ECHO_N - 1u)] = (int16_t)(softq(dry + mul15(e, efb)) >> 1);
            echo_w++;
            int32_t o[2];
            int32_t wet_e = mul15(e, emix);
            o[0] = dl + mul15(rl, rmix) * 2 + wet_e;
            o[1] = dr + mul15(rr, rmix) * 2 + wet_e;
            int32_t pk = 0;
            for (uint32_t c = 0; c < 2u; c++) {
                o[c] = mul15(o[c], lvl);
                out_dc[c] += o[c] - (out_dc[c] >> 9);
                o[c] -= out_dc[c] >> 9;
                int32_t a = o[c] < 0 ? -o[c] : o[c];
                if (a > pk) pk = a;
            }
            if (pk > lim_env) lim_env += (pk - lim_env) >> 1; else lim_env -= lim_env >> 12;
            int32_t lg = lim_env > 12000 ? (int32_t)(393216000u / (uint32_t)lim_env) : Q15;
            for (uint32_t c = 0; c < 2u; c++) {
                int32_t v = mul15(o[c], lg);
                out[2u * (b + s) + c] += mul15(softq(v * 2), 16000);
            }
        }
        /* ---- once in a while: the levels */
        static uint32_t win;
        win += n;
        if (win >= 2048u) {
            win = 0;
            out_lev_pub = lim_env;
            lim_pub = lim_env > 12000 ? (int32_t)(393216000u / (uint32_t)lim_env) : Q15;
        }
    }
}
