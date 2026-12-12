/* SPDX-License-Identifier: GPL-3.0-only */
/* SCANLINE: an FM-1 firmware on Dinghy. A wavetable synthesizer in the manner of the early 1980s: a table of 64 waves,
 * and each note scans through it, one wave after the next, in steps you can hear. Then a 4-pole filter, an envelope,
 * a little space. The ninth table is yours: you draw it by sweeping a knob (EDIT, DRAW).
 *
 *   HOME  TABLE (one of the eight, or YOURS), WAVE (where a note starts in it), SCAN (how far it travels, up or down),
 *         CUTOFF
 *   EDIT  three pages (EDIT again, or SELECT):
 *         WAVE    SCAN TIME (how long the travel takes), KEY SCAN (higher notes start further on), MODE (STEPPED,
 *                 SMOOTH, RAW 8-BIT), SUB (a square an octave down)
 *         FILTER  RESO, ENV (how far the filter's own envelope opens it), DECAY (how fast that closes), KEY (the
 *                 cutoff follows the note)
 *         DRAW    PEN (a wave of the FROM table: turn it and a line runs down YOURS in DRAW TIME, writing the wave the
 *                 PEN is on into each row it passes), FROM, DRAW TIME, BLUR (the rows run into each other)
 *   ENV   ATTACK, DECAY, SUSTAIN, RELEASE
 *   FX    SPACE, REVERB, ECHO TIME, ECHO
 *   LFO   TARGET, RATE, DEPTH, SHAPE. LFO again: on / off
 *   ARP   PATTERN, RATE, RANGE, GATE. ARP again: on / off
 *   SEQ   32 steps of notes, and MOTION (4 lanes of recorded knob moves). RATE, GATE, LENGTH, MOTION
 *   GLO   KEY, SCALE, SCALE ON / OFF, GLIDE (GLO again: TEMPO, CONCERT, MIDI CH, SYNC)
 *   SEL   HOLD: the notes you let go keep sounding (with the ARP on: the ARP's LATCH)
 *   PLAY  the transport (the SEQ, the ARP on the beat).  REC  record SEQ notes, or knob moves while PLAY runs
 *   SELECT the EDIT page.  ALGORITHM the TABLE.  PRESETS the sounds.  SAVE into a USER slot
 *
 * The files: scanline.h (the voices, the scan, the filter, the space; the audio interrupt), look.h (the classic
 * series' screen), scale.h (the scales), this file (the sounds, the drawing, the keys, the pages). platform.c and the
 * kit_*.h are Dinghy's. */
#include <stdint.h>
#define APP_NAME "SCANLINE"
static void app_idle(void);
static void clock_rt(uint32_t st);
#define LCD_IDLE app_idle                       /* while the screen's DMA runs: MIDI in */
#define MIDI_RT_HOOK(st) clock_rt(st)           /* clock and transport as they arrive: kit_clock.h */
#define LCD_MIRROR 1                            /* FM-1 Mirror: kit_mirror.h */
#define CV_MAX (240u * 150u)
#define BACKUP_TAG0 'S'
#define BACKUP_TAG1 'L'
#include "platform.c"
#if BOARD_SMK37
#include "smk_wheel.h"
#endif

#include "kit_clock.h"
#include "scanline.h"
#include "scale.h"

static void live_note(uint32_t on, uint32_t note, uint32_t vel);
static void live_panic(void);
static void midi_program(uint32_t p);
static void midi_cc(uint32_t n, uint32_t v);
#define MIDI_NOTE(on, note, vel) live_note(on, note, vel)
#define MIDI_PANIC() live_panic()
#define MIDI_PROGRAM(p) midi_program(p)
#define MIDI_CC(n, v) midi_cc(n, v)
#include "kit_midi.h"

static void app_audio(int32_t *out, uint32_t frames)
{
    clock_audio(frames);
    scanline_block(out, frames);
    int32_t vol = midi_vol_q15();
    for (uint32_t i = 0; i < 2u * frames; i++) out[i] = (out[i] * (vol >> 2)) >> 13;
}

#include "kit_mirror.h"
#define BACKUP_STOP() (live_panic(), clock_stop())
#include "kit_backup.h"

/* ---------------------------------------------------------------------------------------------- settings
 * How you play, not the sound: the key, the scale, the tempo... SAVE keeps them with the MIDI settings. */
#define LONG_MS 700u
#define SET_VER 1u
#define SCALE_DEFAULT 1u                        /* MAJOR (and SCALE OFF: the keys as they are) */
static struct {
    uint8_t ver, ch, sync_int, tempo, key, scale, snap, pad0;
    int8_t octave, concert;                     /* OCT- / OCT+ (the keys); CONCERT: the whole instrument, in cents */
    uint8_t pad[2];
} set = {SET_VER, 0, 0, 120, 0, SCALE_DEFAULT, 0, 0, 0, 0, {0, 0}};

static char *put_num(char *p, int32_t v, int sign)
{
    char tmp[12];
    uint32_t n = 0, u = (uint32_t)(v < 0 ? -v : v);
    if (v < 0) *p++ = '-';
    else if (sign && v > 0) *p++ = '+';
    do { tmp[n++] = (char)('0' + u % 10u); u /= 10u; } while (u);
    while (n) *p++ = tmp[--n];
    *p = 0;
    return p;
}
static char *put_str(char *p, const char *s)
{
    while (*s) *p++ = *s++;
    *p = 0;
    return p;
}
static char *put_2(char *p, uint32_t v)         /* "07" */
{
    *p++ = (char)('0' + v / 10u % 10u);
    *p++ = (char)('0' + v % 10u);
    *p = 0;
    return p;
}

static const char *const pc_names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

static void scale_apply(void)
{
    scale_select(set.scale);
    scale_now.transpose = (int8_t)set.key;
}
/* a played note -> the pitch that sounds: SCALE ON, the nearest note of the scale; SCALE OFF, the key as it is */
static int32_t snap_pitch(int32_t note)
{
    int32_t p = set.snap ? scale_step_pitch(scale_note_step(note)) : note * 256;
    return p + set.concert * 256 / 100;
}
static int8_t xpose;                            /* GLO: the keys moved the key by this (the SEQ and the ARP follow) */
static int32_t seq_pitch_of(uint8_t note) { return snap_pitch(note + xpose); }
static int32_t lowest_note(void) { return 53 + 12 * set.octave; }   /* F3 (the lowest key), by OCT- / OCT+ */

/* ---------------------------------------------------------------------------------------------- the sound
 * Every setting of a sound is one byte in pat.v[]: the pages, SAVE, the motion lanes all work on it by number. YOURS
 * is in the sound too: 64 rows, each a wave of one of the eight tables (pat.line). */
enum {
    PR_TABLE = 0, PR_WAVE, PR_SCAN, PR_CUTOFF,
    PR_SCAN_TIME, PR_KEY_SCAN, PR_MODE, PR_SUB,
    PR_RESO, PR_FENV, PR_FDECAY, PR_FKEY,
    PR_PEN, PR_FROM, PR_DRAW_TIME, PR_BLUR,
    PR_ATK, PR_DEC, PR_SUS, PR_REL,
    PR_SPACE, PR_REVERB, PR_ECHO_TIME, PR_ECHO,
    PR_LFO_TGT, PR_LFO_RATE, PR_LFO_DEPTH, PR_LFO_SHAPE, PR_LFO_ON,
    PR_ARP_PAT, PR_ARP_RATE, PR_ARP_OCT, PR_ARP_GATE, PR_ARP_ON, PR_ARP_LATCH,
    PR_GLIDE,
    NPARAM
};
#define SCAN_ZERO 63u                           /* SCAN: 0..126, 63 = it stays where it starts */
#define KEY_SCAN_ZERO 16u                       /* KEY SCAN: 0..32, 16 = off */
static const char *const echo_time_names[] = {"1/16", "1/8", "1/8 D", "1/4", "1/4 D", "1/2"};
static const uint16_t echo_quarters_q8[] = {64, 128, 192, 256, 384, 512};
#define ECHO_TIMES 6u
typedef struct { uint8_t lo, hi, step; } pdef_t;
static pdef_t pdef[NPARAM];
static void pdef_set(uint32_t id, uint32_t n, uint8_t lo, uint8_t hi, uint8_t step)
{
    for (uint32_t k = 0; k < n; k++) { pdef[id + k].lo = lo; pdef[id + k].hi = hi; pdef[id + k].step = step; }
}
static void pdef_init(void)
{
    pdef_set(0, NPARAM, 0, 100, 2);             /* (a percentage, unless said otherwise) */
    pdef_set(PR_TABLE, 1, 0, TABLES - 1, 1);
    pdef_set(PR_WAVE, 1, 0, WT_WAVES - 1, 1);
    pdef_set(PR_SCAN, 1, 0, 2 * SCAN_ZERO, 1);
    pdef_set(PR_CUTOFF, 1, 0, 100, 1);
    pdef_set(PR_KEY_SCAN, 1, 0, 2 * KEY_SCAN_ZERO, 1);
    pdef_set(PR_MODE, 1, 0, MODES - 1, 1);
    pdef_set(PR_PEN, 1, 0, WT_WAVES - 1, 1);
    pdef_set(PR_FROM, 1, 0, WT_TABLES - 1, 1);
    pdef_set(PR_ECHO_TIME, 1, 0, ECHO_TIMES - 1, 1);
    pdef_set(PR_LFO_TGT, 1, 0, LFO_TARGETS - 1, 1);
    pdef_set(PR_LFO_SHAPE, 1, 0, LFO_SHAPES - 1, 1);
    pdef_set(PR_LFO_ON, 1, 0, 1, 1);
    pdef_set(PR_ARP_PAT, 1, 0, ARP_PATTERNS - 1, 1);
    pdef_set(PR_ARP_RATE, 1, 0, ARP_RATES - 1, 1);
    pdef_set(PR_ARP_OCT, 1, 1, 3, 1);
    pdef_set(PR_ARP_GATE, 1, 5, 100, 5);
    pdef_set(PR_ARP_ON, 2, 0, 1, 1);
}
static uint8_t param_discrete(uint8_t id) { return pdef[id].hi - pdef[id].lo < 25u; }

#define ROWS WT_WAVES
typedef struct { uint8_t v[NPARAM]; uint8_t pad[48 - NPARAM]; uint16_t line[ROWS]; } patch_t;   /* line: FROM << 8 | wave */
static patch_t pat;

#define FACTORY 8u
#define USERS 8u
static const char *const factory_names[FACTORY] = {
    "FIRST SCAN", "DIGITAL BASS", "VOX PAD", "SYNC LEAD", "ORGAN 82", "BELL GRID", "STEPPED SWEEP", "YOUR LINES"
};
/* a factory sound: the defaults, then these settings changed (number, value; 0xFF ends it) */
#define SCAN_BY(n) (uint8_t)(SCAN_ZERO + (n))
static const uint8_t factory_diff[FACTORY][48] = {
    {0xFF},
    {PR_TABLE, 7, PR_WAVE, 6, PR_SCAN, SCAN_BY(20), PR_SCAN_TIME, 34, PR_SUB, 56, PR_CUTOFF, 38, PR_RESO, 44,
     PR_FENV, 56, PR_FDECAY, 30, PR_FKEY, 30, PR_ATK, 0, PR_DEC, 44, PR_SUS, 56, PR_REL, 18, PR_REVERB, 8, PR_ECHO, 0,
     PR_GLIDE, 16, 0xFF},
    {PR_TABLE, 3, PR_WAVE, 0, PR_SCAN, SCAN_BY(63), PR_SCAN_TIME, 86, PR_MODE, M_SMOOTH, PR_CUTOFF, 66, PR_RESO, 10,
     PR_FENV, 10, PR_ATK, 52, PR_DEC, 70, PR_SUS, 80, PR_REL, 72, PR_LFO_ON, 1, PR_LFO_TGT, LT_VIBRATO,
     PR_LFO_RATE, 40, PR_LFO_DEPTH, 18, PR_SPACE, 82, PR_REVERB, 52, PR_ECHO, 10, 0xFF},
    {PR_TABLE, 5, PR_WAVE, 8, PR_SCAN, SCAN_BY(34), PR_SCAN_TIME, 56, PR_KEY_SCAN, KEY_SCAN_ZERO + 3, PR_CUTOFF, 80,
     PR_RESO, 30, PR_FENV, 36, PR_FDECAY, 50, PR_GLIDE, 30, PR_LFO_ON, 1, PR_LFO_TGT, LT_VIBRATO, PR_LFO_RATE, 56,
     PR_LFO_DEPTH, 14, PR_ECHO, 30, PR_ECHO_TIME, 2, PR_REL, 34, 0xFF},
    {PR_TABLE, 4, PR_WAVE, 22, PR_SCAN, SCAN_BY(0), PR_CUTOFF, 92, PR_RESO, 0, PR_FENV, 0, PR_ATK, 2, PR_DEC, 40,
     PR_SUS, 100, PR_REL, 22, PR_LFO_ON, 1, PR_LFO_TGT, LT_WAVE, PR_LFO_SHAPE, LS_TRIANGLE, PR_LFO_RATE, 30,
     PR_LFO_DEPTH, 12, PR_SPACE, 56, PR_REVERB, 26, 0xFF},
    {PR_TABLE, 6, PR_WAVE, 63, PR_SCAN, SCAN_BY(-63), PR_SCAN_TIME, 50, PR_CUTOFF, 100, PR_RESO, 0, PR_FENV, 0,
     PR_ATK, 0, PR_DEC, 72, PR_SUS, 0, PR_REL, 62, PR_SPACE, 72, PR_REVERB, 44, PR_ECHO, 24, PR_ECHO_TIME, 3, 0xFF},
    {PR_TABLE, 1, PR_WAVE, 0, PR_SCAN, SCAN_BY(63), PR_SCAN_TIME, 66, PR_CUTOFF, 62, PR_RESO, 50, PR_FENV, 20,
     PR_ATK, 0, PR_DEC, 50, PR_SUS, 60, PR_REL, 26, PR_ARP_ON, 1, PR_ARP_PAT, AP_UPDOWN, PR_ARP_RATE, 4, PR_ARP_OCT, 2,
     PR_ARP_GATE, 70, PR_ECHO, 24, PR_ECHO_TIME, 2, 0xFF},
    {PR_TABLE, T_YOURS, PR_WAVE, 0, PR_SCAN, SCAN_BY(63), PR_SCAN_TIME, 74, PR_CUTOFF, 76, PR_RESO, 24, PR_FENV, 14,
     PR_BLUR, 20, PR_FROM, 1, PR_PEN, 40, PR_SPACE, 60, PR_REVERB, 34, PR_ECHO, 16, 0xFF},
};

static struct { uint32_t magic; patch_t user[USERS]; } store;
#define PRESET_MAGIC 0x314E4353u                /* "SCN1" */
#define PRESET_BLOB 0u
static uint8_t preset, last_user = FACTORY;

static void preset_name(uint8_t p, char *b)
{
    if (p < FACTORY) { put_str(b, factory_names[p]); return; }
    put_str(b, "USER ");
    b[5] = (char)('1' + p - FACTORY);
    b[6] = 0;
}

static int patch_ok(const patch_t *s)           /* a sound read from flash, checked value by value */
{
    for (uint32_t i = 0; i < NPARAM; i++) if (s->v[i] < pdef[i].lo || s->v[i] > pdef[i].hi) return 0;
    for (uint32_t r = 0; r < ROWS; r++) if ((s->line[r] >> 8) >= WT_TABLES || (s->line[r] & 255u) >= WT_WAVES) return 0;
    return 1;
}

/* YOURS as it starts: HARMONICS, straight down (row r is its wave r) */
static void lines_plain(patch_t *p)
{
    for (uint32_t r = 0; r < ROWS; r++) p->line[r] = (uint16_t)r;
}
/* YOUR LINES (the factory sound): a drawing that wanders through four tables, up and down */
static void lines_factory(patch_t *p)
{
    static const uint8_t from[4] = {0, 1, 3, 7};
    for (uint32_t r = 0; r < ROWS; r++) {
        uint32_t part = r / 16u, k = r % 16u, w = part & 1u ? 60u - k * 4u : k * 4u;
        p->line[r] = (uint16_t)(from[part] << 8 | w);
    }
}

static void defaults_into(patch_t *p)
{
    for (uint32_t k = 0; k < sizeof p->pad; k++) p->pad[k] = 0;
    for (uint32_t k = 0; k < NPARAM; k++) p->v[k] = 0;
    p->v[PR_TABLE] = 0; p->v[PR_WAVE] = 0; p->v[PR_SCAN] = SCAN_BY(40); p->v[PR_CUTOFF] = 70;
    p->v[PR_SCAN_TIME] = 62; p->v[PR_KEY_SCAN] = KEY_SCAN_ZERO; p->v[PR_MODE] = M_STEPPED; p->v[PR_SUB] = 0;
    p->v[PR_RESO] = 20; p->v[PR_FENV] = 30; p->v[PR_FDECAY] = 50; p->v[PR_FKEY] = 50;
    p->v[PR_PEN] = 0; p->v[PR_FROM] = 0; p->v[PR_DRAW_TIME] = 30; p->v[PR_BLUR] = 0;
    p->v[PR_ATK] = 4; p->v[PR_DEC] = 60; p->v[PR_SUS] = 70; p->v[PR_REL] = 40;
    p->v[PR_SPACE] = 50; p->v[PR_REVERB] = 30; p->v[PR_ECHO_TIME] = 2; p->v[PR_ECHO] = 16;
    p->v[PR_LFO_TGT] = LT_VIBRATO; p->v[PR_LFO_RATE] = 50; p->v[PR_LFO_DEPTH] = 12; p->v[PR_LFO_SHAPE] = LS_SINE;
    p->v[PR_ARP_PAT] = AP_UP; p->v[PR_ARP_RATE] = 4; p->v[PR_ARP_OCT] = 1; p->v[PR_ARP_GATE] = 60;
    p->v[PR_GLIDE] = 0;
    lines_plain(p);
}

static void factory_patch(uint8_t i, patch_t *p)
{
    defaults_into(p);
    const uint8_t *d = factory_diff[i % FACTORY];
    for (uint32_t k = 0; k + 1u < sizeof factory_diff[0] && d[k] != 0xFF; k += 2) if (d[k] < NPARAM) p->v[d[k]] = d[k + 1];
    if (i % FACTORY == 7u) lines_factory(p);
}

static void draw_stop(void);
static void preset_load(uint8_t p)
{
    if (p >= FACTORY + USERS) p = 0;
    preset = p;
    patch_t next;
    if (p < FACTORY) factory_patch(p, &next);
    else { next = store.user[p - FACTORY]; if (!patch_ok(&next)) factory_patch(p % FACTORY, &next); }
    draw_stop();
    pat = next;
    if (p >= FACTORY) last_user = p;
}

static void presets_init(void)
{
    if (blob_load(PRESET_BLOB, &store, sizeof store) < 0 || store.magic != PRESET_MAGIC) {
        store.magic = PRESET_MAGIC;
        for (uint32_t i = 0; i < USERS; i++) factory_patch((uint8_t)i, &store.user[i]);
    }
    for (uint32_t i = 0; i < USERS; i++) if (!patch_ok(&store.user[i])) factory_patch((uint8_t)i, &store.user[i]);
}

static void midi_program(uint32_t p) { preset_load((uint8_t)(p % (FACTORY + USERS))); }

static void held_publish(void);
static void glo_key(uint8_t note)               /* a key on the GLO page: the new KEY; the SEQ and the ARP move with it */
{
    int32_t pc = note % 12, d = (pc - (int32_t)set.key + 18) % 12 - 6;
    set.key = (uint8_t)pc;
    xpose = (int8_t)(xpose + d);
    if (xpose > 12) xpose -= 12;
    if (xpose < -12) xpose += 12;
    scale_apply();
    held_publish();
}
static const char *say_glo_key(void)            /* "KEY E  SEQ ARP +4" */
{
    static char m[32];
    char *p = put_str(put_str(m, "KEY "), pc_names[set.key % 12u]);
    if (xpose) put_num(put_str(p, "  SEQ ARP "), xpose, 1);
    return m;
}

/* ------------------------------------------------------------------------------------- the derived settings */
static uint32_t blocks_of(uint32_t ms) { uint32_t b = ms * 2756u / 1000u; return b ? b : 1u; }
static uint32_t lfo_mhz(void)                   /* 0.02 .. 10 Hz, in thousandths */
{
    uint32_t e = pat.v[PR_LFO_RATE] * 9u * 768u / 100u, oct = e / 768u;
    return ((20u * (exp2_q30[e % 768u] >> 14)) >> 16) << oct;
}
static uint32_t bpm_now(void) { uint32_t b = (clock_bpm10() + 5u) / 10u; return b < 30u ? 30u : b > 300u ? 300u : b; }
static const uint8_t seq_div_ix[] = {2, 4, 6};  /* SEQ RATE: 1/8, 1/16, 1/32 (arp_div's) */
static const char *const seq_rate_names[] = {"1/8", "1/16", "1/32"};
enum { MO_OFF, MO_HALF, MO_ONE, MO_DOUBLE, MO_BACK, MOTION_SPEEDS };
static const char *const motion_names[MOTION_SPEEDS] = {"OFF", "HALF", "AS RECORDED", "DOUBLE", "BACKWARDS"};
static struct { uint8_t rate, gate, motion, pad; } seqset = {1, 60, MO_ONE, 0};
static uint32_t echo_samples(void)
{
    uint32_t s = 2646000u / bpm_now() * echo_quarters_q8[pat.v[PR_ECHO_TIME] % ECHO_TIMES] >> 8;
    return s > ECHO_N - 8u ? ECHO_N - 8u : s;
}
static int32_t cutoff_qs(void) { return 96 + pat.v[PR_CUTOFF] * 432 / 100; }   /* quarter semitones: note 24 .. 132 */
static uint32_t scan_time_index(void) { return pat.v[PR_SCAN_TIME] * 86u / 100u; }
static uint32_t fdecay_index(void) { return 10u + pat.v[PR_FDECAY] * 80u / 100u; }
static uint32_t atk_index(void) { return pat.v[PR_ATK] * 80u / 100u; }
static uint32_t dec_index(void) { return 10u + pat.v[PR_DEC] * 85u / 100u; }
static uint32_t rel_index(void) { return 5u + pat.v[PR_REL] * 85u / 100u; }
static uint32_t glide_index(void) { return pat.v[PR_GLIDE] * 60u / 100u; }
static uint32_t draw_ms(void) { return 500u + pat.v[PR_DRAW_TIME] * 75u; }   /* 0.5 .. 8 s */
static int32_t scan_waves(void) { return (int32_t)pat.v[PR_SCAN] - (int32_t)SCAN_ZERO; }
static int32_t key_scan(void) { return (int32_t)pat.v[PR_KEY_SCAN] - (int32_t)KEY_SCAN_ZERO; }   /* waves an octave */

static void sound_publish(void)
{
    uint32_t bpm = bpm_now();
    w_table = pat.v[PR_TABLE];
    w_pos = pat.v[PR_WAVE] * 256;
    w_scan = scan_waves() * 256;
    w_scan_step = (int32_t)((1u << 24) / blocks_of(time_ms[scan_time_index()]));
    w_keyscan = key_scan() * 65536 / 12;
    w_mode = pat.v[PR_MODE];
    w_sub = pat.v[PR_SUB] * 120;
    f_cut = cutoff_qs();
    f_fb = pat.v[PR_RESO] * 172;
    f_env = pat.v[PR_FENV] * 288 / 100;
    f_fall = (int32_t)fall_q24[fdecay_index()];
    f_key = pat.v[PR_FKEY] * 256 / 100;
    a_step = (int32_t)(32767u / blocks_of(time_ms[atk_index()]));
    if (!a_step) a_step = 1;
    a_fall = (int32_t)fall_q24[dec_index()];
    a_sus = pat.v[PR_SUS] * 327;
    a_rel = (int32_t)fall_q24[rel_index()];
    glide_q15 = pat.v[PR_GLIDE] ? (int32_t)(32767u / blocks_of(time_ms[glide_index()])) : Q15;
    lfo_inc = lfo_mhz() * 97392u / 1000u;
    lfo_on_now = pat.v[PR_LFO_ON];
    lfo_depth_q15 = pat.v[PR_LFO_DEPTH] * 327;
    lfo_target = pat.v[PR_LFO_TGT];
    lfo_shape = pat.v[PR_LFO_SHAPE];
    rev_size_q15 = pat.v[PR_SPACE] * 327;
    rev_mix_q15 = pat.v[PR_REVERB] * 327;
    echo_len = (int32_t)echo_samples();
    echo_mix_q15 = pat.v[PR_ECHO] * 327;
    echo_fb_q15 = 6000 + pat.v[PR_ECHO] * 180;
    level_q15 = 26000;
    arp_on = pat.v[PR_ARP_ON];
    arp_pattern = pat.v[PR_ARP_PAT];
    arp_rate = pat.v[PR_ARP_RATE];
    arp_octaves = pat.v[PR_ARP_OCT];
    arp_gate_q8 = pat.v[PR_ARP_GATE] * 256u / 100u;
    seq_rate = seq_div_ix[seqset.rate % 3u];
    seq_gate_q8 = seqset.gate * 256u / 100u;
    fx_bpm = bpm;
}

/* ---------------------------------------------------------------------------------------------- YOURS
 * The table you draw. Its 64 rows are in the sound (pat.line): which table, which wave. Built here, in the main loop,
 * into the copy the audio is not reading (then they swap), whenever the rows or BLUR change. BLUR: each row the
 * average of its neighbours, up to 8 rows either way. */
static uint32_t yours_hash = ~0u, yours_built_at;
static uint32_t lines_hash(void)
{
    uint32_t h = 2166136261u ^ pat.v[PR_BLUR];
    for (uint32_t r = 0; r < ROWS; r++) h = (h ^ pat.line[r]) * 16777619u;
    return h;
}
static void yours_build(void)
{
    int8_t *dst = yours_buf[(yours_ix + 1u) & 1u];
    int32_t rad = pat.v[PR_BLUR] * 8 / 100;
    for (int32_t r = 0; r < (int32_t)ROWS; r++) {
        const int8_t *src[17];
        int32_t n = 0;
        for (int32_t k = r - rad; k <= r + rad; k++) {
            int32_t rr = clampi(k, 0, ROWS - 1);
            uint16_t l = pat.line[rr];
            src[n++] = &wt[((uint32_t)(l >> 8) % WT_TABLES * WT_WAVES + (l & 255u) % WT_WAVES) * WT_LEN];
        }
        for (uint32_t i = 0; i < WT_LEN; i++) {
            int32_t s = 0;
            for (int32_t k = 0; k < n; k++) s += src[k][i];
            dst[(uint32_t)r * WT_LEN + i] = (int8_t)clampi(s / n, -127, 127);
        }
    }
    yours_ix++;
}
static void yours_poll(uint32_t now)
{
    uint32_t h = lines_hash();
    if (h == yours_hash || now - yours_built_at < 30u) return;
    yours_build();
    yours_hash = h;
    yours_built_at = now;
}

/* ---- the drawing: turn PEN on the DRAW page and a line runs down YOURS, from row 0 to row 63 in DRAW TIME, writing
 * into each row it passes the wave the PEN is on, from the FROM table. Turn on as it runs: that is the drawing. */
static struct { uint8_t on; int32_t row; uint32_t t0; } drawing = {0, -1, 0};
static const char *message;
static uint32_t message_at;
static void say(const char *text) { message = text; message_at = fm1_ms; }
static void draw_start(uint32_t now)
{
    drawing.on = 1;
    drawing.row = -1;
    drawing.t0 = now;
    pat.v[PR_TABLE] = T_YOURS;
}
static void draw_stop(void) { drawing.on = 0; drawing.row = -1; }
static void draw_poll(uint32_t now)
{
    if (!drawing.on) return;
    int32_t to = (int32_t)((now - drawing.t0) * ROWS / draw_ms());
    uint16_t l = (uint16_t)(pat.v[PR_FROM] << 8 | pat.v[PR_PEN]);
    for (int32_t r = drawing.row + 1; r <= to && r < (int32_t)ROWS; r++) pat.line[r] = l;
    if (drawing.row < to) drawing.row = to < (int32_t)ROWS ? to : (int32_t)ROWS - 1;
    if (to >= (int32_t)ROWS) { draw_stop(); say("DRAWN: YOURS"); }
}

/* ---------------------------------------------------------------------------------------------- playing
 * The keys and MIDI go to the voices (ARP off) or into the held list the ARP plays from (ARP on). */
static uint8_t held_note[HELD_MAX], held_n;
static uint8_t rec_on;
enum { E_WAVE, E_FILTER, E_DRAW, EDIT_PAGES };
static uint8_t sel = 0;                         /* the EDIT page (SELECT) */
static const char *const sel_names[EDIT_PAGES] = {"WAVE", "FILTER", "DRAW"};

static void held_publish(void)
{
    held_pub.n = 0;
    for (uint8_t i = 0; i < held_n; i++) { held_pub.note[i] = held_note[i]; held_pub.pitch[i] = (int16_t)snap_pitch(held_note[i] + xpose); }
    held_pub.n = held_n;
    held_seq++;
}
static void held_add(uint8_t note)
{
    for (uint8_t i = 0; i < held_n; i++) if (held_note[i] == note) return;
    if (held_n < HELD_MAX) held_note[held_n++] = note;
    held_publish();
}
static void held_remove(uint8_t note)
{
    for (uint8_t i = 0; i < held_n; i++)
        if (held_note[i] == note) { for (uint8_t j = i; j + 1u < held_n; j++) held_note[j] = held_note[j + 1u]; held_n--; break; }
    held_publish();
}

static uint8_t down_map[128 / 8];
static uint32_t down_count(void)
{
    uint32_t n = 0;
    for (uint32_t i = 0; i < sizeof down_map; i++) for (uint8_t b = down_map[i]; b; b &= (uint8_t)(b - 1u)) n++;
    return n;
}
static void arp_take(uint8_t on, uint8_t note)
{
    uint8_t was_down = (down_map[note / 8u] >> (note % 8u)) & 1u;
    if (on && pat.v[PR_ARP_LATCH] && !down_count()) { held_n = 0; held_publish(); }
    if (on) down_map[note / 8u] |= (uint8_t)(1u << (note % 8u));
    else down_map[note / 8u] &= (uint8_t)~(1u << (note % 8u));
    if (on) held_add(note);
    else if (was_down && !pat.v[PR_ARP_LATCH]) held_remove(note);
}
static void arp_unlatch(void)
{
    uint8_t keep[HELD_MAX], n = 0;
    for (uint8_t i = 0; i < held_n; i++) if ((down_map[held_note[i] / 8u] >> (held_note[i] % 8u)) & 1u) keep[n++] = held_note[i];
    for (uint8_t i = 0; i < n; i++) held_note[i] = keep[i];
    held_n = n;
    held_publish();
}

static void seq_record(uint8_t note);
static void play(uint8_t on, uint8_t note)      /* a key or MIDI, through the ARP when it is on */
{
    uint32_t ch_out = midi_out_ch();
    if (on) midi_send(0x90u | ch_out, note, 100u);
    else midi_send(0x80u | ch_out, note, 0);
    if (pat.v[PR_ARP_ON]) arp_take(on, note);
    else note_send(on, note, snap_pitch(note), 0);
    if (on && rec_on) seq_record(note);
}

static void all_off(void)
{
    held_n = 0;
    for (uint32_t i = 0; i < sizeof down_map; i++) down_map[i] = 0;
    held_publish();
    note_send(2, 0, 0, 0);
}

/* SEL: HOLD (with the ARP on: its LATCH) */
static void hold_set(uint8_t on)
{
    if (pat.v[PR_ARP_ON]) {
        pat.v[PR_ARP_LATCH] = on;
        if (!on) arp_unlatch();
        say(on ? "LATCH: LET GO, THE ARP PLAYS ON" : "LATCH OFF");
        return;
    }
    hold_on = on;
    say(on ? "HOLD: LET GO, THE NOTES STAY" : "HOLD OFF");
}
static uint8_t holding(void) { return pat.v[PR_ARP_ON] ? pat.v[PR_ARP_LATCH] : (uint8_t)hold_on; }

/* ---------------------------------------------------------------------------------------------------- SEQ */
static uint8_t rec_fresh;
static void seq_record(uint8_t note)
{
    if (clk_run && seq.n && seq_step_pub >= 0) { seq.note[seq_step_pub % seq.n] = note; return; }
    if (rec_fresh) { seq.n = 0; rec_fresh = 0; }
    if (seq.n < SEQ_MAX) { seq.note[seq.n] = note; seq.n++; }
}

/* ---------------------------------------------------------------------------------------------- MOTION
 * Four lanes, each one setting's moves over the loop (the SEQ's length, or two bars with no SEQ): 64 points, played
 * back in straight lines between them (a setting of a few choices: from choice to choice). A knob turned with REC on
 * and PLAY running is written into a lane (its own, or a free one); turned without REC, the lane lets go of it until
 * the loop comes round again. */
#define LANES 4u
#define PTS 64u
static struct { uint8_t id, suspended, pad[2]; uint8_t pt[PTS]; } lane[LANES] = {{0xFF}, {0xFF}, {0xFF}, {0xFF}};
static uint8_t writing = 0xFF;
static uint32_t writing_at, write_last;
static int32_t motion_pos_prev = -1;

static uint32_t motion_loop_ticks(void) { return seq.n ? seq.n * (uint32_t)arp_div[seq_rate % ARP_RATES] : 192u; }
static int32_t motion_pos(void)
{
    if (!clk_run || seqset.motion == MO_OFF) return -1;
    uint32_t L = motion_loop_ticks(), t = clk_tick;
    if (seqset.motion == MO_HALF) L *= 2u;
    if (seqset.motion == MO_DOUBLE) t *= 2u;
    int32_t p = (int32_t)((t % L) * PTS * 256u / L);
    return seqset.motion == MO_BACK ? (int32_t)(PTS * 256u) - 1 - p : p;
}
static uint32_t lanes_used(void) { uint32_t n = 0; for (uint32_t i = 0; i < LANES; i++) n += lane[i].id != 0xFF; return n; }

static void motion_touch(uint8_t id, uint8_t before)
{
    int32_t pos = motion_pos();
    uint32_t i;
    for (i = 0; i < LANES; i++) if (lane[i].id == id) break;
    if (!(rec_on && pos >= 0)) {
        if (i < LANES && pos >= 0) lane[i].suspended = 1;
        return;
    }
    if (i == LANES) {
        for (i = 0; i < LANES; i++) if (lane[i].id == 0xFF) break;
        if (i == LANES) { say("MOTION: 4 LANES FULL (HOLD REC: CLEAR)"); return; }
        lane[i].id = id;
        for (uint32_t k = 0; k < PTS; k++) lane[i].pt[k] = before;
    }
    if (writing != i) write_last = (uint32_t)pos >> 8;
    writing = (uint8_t)i;
    writing_at = fm1_ms;
    lane[i].suspended = 0;
}

static void motion_clear(void)
{
    for (uint32_t i = 0; i < LANES; i++) { lane[i].id = 0xFF; lane[i].suspended = 0; }
    writing = 0xFF;
}

static void motion_poll(uint32_t now)
{
    int32_t pos = motion_pos();
    if (pos < 0) { writing = 0xFF; motion_pos_prev = -1; return; }
    uint8_t wrapped = motion_pos_prev >= 0 && (seqset.motion == MO_BACK ? pos > motion_pos_prev : pos < motion_pos_prev);
    motion_pos_prev = pos;
    if (wrapped) for (uint32_t i = 0; i < LANES; i++) lane[i].suspended = 0;
    if (writing != 0xFF && (!rec_on || now - writing_at > 500u)) writing = 0xFF;
    uint32_t at = (uint32_t)pos >> 8;
    if (writing != 0xFF) {
        uint8_t v = pat.v[lane[writing].id];
        uint32_t k = write_last;
        for (uint32_t n = 0; n < PTS && k != at; n++) { k = seqset.motion == MO_BACK ? (k + PTS - 1u) % PTS : (k + 1u) % PTS; lane[writing].pt[k] = v; }
        lane[writing].pt[at] = v;
        write_last = at;
    }
    for (uint32_t i = 0; i < LANES; i++) {
        if (lane[i].id == 0xFF || lane[i].suspended || i == writing) continue;
        int32_t a = lane[i].pt[at], b = lane[i].pt[(at + 1u) % PTS], f = pos & 255;
        if (seqset.motion == MO_BACK) b = lane[i].pt[(at + PTS - 1u) % PTS], f = 255 - f;
        int32_t v = a + (((b - a) * f + 128) >> 8);
        if (param_discrete(lane[i].id)) v = f < 128 ? a : b;
        uint8_t id = lane[i].id;
        pat.v[id] = (uint8_t)clampi(v, pdef[id].lo, pdef[id].hi);
    }
}

/* ---------------------------------------------------------------------------------------------- MIDI in */
static uint8_t midi_held[128 / 8];
static void live_note(uint32_t on, uint32_t note, uint32_t vel)
{
    (void)vel;
    note &= 127u;
    if (on) midi_held[note / 8u] |= (uint8_t)(1u << (note % 8u));
    else midi_held[note / 8u] &= (uint8_t)~(1u << (note % 8u));
    if (pat.v[PR_ARP_ON]) arp_take((uint8_t)on, (uint8_t)note);
    else note_send((uint8_t)on, (uint8_t)note, snap_pitch((int32_t)note), 0);
    if (on && rec_on) seq_record((uint8_t)note);
}
static void live_panic(void)
{
    for (uint32_t i = 0; i < sizeof midi_held; i++) midi_held[i] = 0;
    all_off();
}
static void midi_cc(uint32_t n, uint32_t v)
{
    uint8_t pc = (uint8_t)(v * 100u / 127u);
    if (n == 1u) { pat.v[PR_LFO_DEPTH] = pc; if (v) pat.v[PR_LFO_ON] = 1; }   /* the mod wheel */
    if (n == 70u) pat.v[PR_WAVE] = (uint8_t)(v >> 1);
    if (n == 71u) pat.v[PR_RESO] = pc;
    if (n == 72u) pat.v[PR_REL] = pc;
    if (n == 73u) pat.v[PR_ATK] = pc;
    if (n == 74u) pat.v[PR_CUTOFF] = pc;
    if (n == 75u) pat.v[PR_SCAN] = (uint8_t)(v * 126u / 127u);
    if (n == 76u) pat.v[PR_SCAN_TIME] = pc;
}

/* -------------------------------------------------------------------------------------------- the screen
 * The classic look (look.h): black, a grid of dots, small capitals, thin lines, one red. SCANLINE's pictures: the
 * table as a raster of scan lines, one row a wave; the scan as stacked lines; the filter's curve. */
#include "look.h"
#include "scanline_boot_logo.h"
#define BOOT_LOGO_MS 1800u
#define LK_GREY RGB(168, 168, 162)

enum { P_HOME, P_FX, P_EDIT, P_ENV, P_LFO, P_ARP, P_SEQ, P_GLO };
static uint8_t glo_page2;

#if !BOARD_SMK37
static uint8_t read_battery_level(uint32_t now)
{
    static uint32_t last_read;
    static int32_t average;
    static uint8_t level = UINT8_MAX;
    if (now - last_read >= 250u) {
        last_read = now;
        int32_t raw = fm1_adc_read(FM1_ADC_BATT);
        if (raw > 0) {
            average = average ? average + (raw * 16 - average) / 4 : raw * 16;
            level = average >= 591 * 16 ? 3 : average >= 561 * 16 ? 2 : average >= 531 * 16 ? 1 : 0;
        }
    }
    return level;
}
#endif

static void draw_boot_logo(void)
{
    lcd_fill(0, 0, 240, 240, LK_BG);
    uint32_t run = 0, remaining = 0;
    uint16_t color = 0;
    for (uint32_t y = 0; y < BOOT_LOGO_HEIGHT; y += cv_h) {
        cv_begin(BOOT_LOGO_WIDTH, BOOT_LOGO_HEIGHT - y, LK_BG);
        uint16_t *pixel = cv_px;
        uint32_t pixels = cv_w * cv_h;
        while (pixels) {
            if (!remaining) {
                remaining = boot_logo_runs[run++];
                color = swap16(boot_logo_runs[run++]);
            }
            uint32_t count = remaining < pixels ? remaining : pixels;
            remaining -= count;
            pixels -= count;
            while (count--) *pixel++ = color;
        }
        cv_blit(BOOT_LOGO_X, BOOT_LOGO_Y + y);
    }
    lk_footer("V" APP_VER, LK_DIM);
}

static void fmt(char *b, int32_t v, const char *unit) { put_str(put_num(b, v, 0), unit); }
static void fmt_ms(char *b, uint32_t ms)
{
    if (ms < 1000u) { fmt(b, (int32_t)ms, " MS"); return; }
    char *p = put_num(b, (int32_t)(ms / 1000u), 0);
    if (ms < 10000u && ms % 1000u) { *p++ = '.'; *p++ = (char)('0' + ms % 1000u / 100u); }
    put_str(p, " S");
}
static void fmt_mhz(char *b, uint32_t mhz)      /* thousandths of a hertz */
{
    char *p;
    if (mhz < 1000u) { p = put_str(b, "0."); *p++ = (char)('0' + mhz / 100u); *p++ = (char)('0' + mhz / 10u % 10u); put_str(p, " HZ"); return; }
    p = put_num(b, (int32_t)(mhz / 1000u), 0);
    *p++ = '.'; *p++ = (char)('0' + mhz % 1000u / 100u);
    put_str(p, " HZ");
}
static void fmt_hz_q8(char *b, uint32_t hz_q8)  /* "640 HZ", "2.1 KHZ", "12 KHZ" */
{
    uint32_t hz = hz_q8 >> 8;
    if (hz < 1000u) { fmt(b, (int32_t)hz, " HZ"); return; }
    char *p = put_num(b, (int32_t)(hz / 1000u), 0);
    if (hz < 10000u) { *p++ = '.'; *p++ = (char)('0' + hz % 1000u / 100u); }
    put_str(p, " KHZ");
}
static const char *table_name(uint32_t t) { return t < WT_TABLES ? wt_names[t] : "YOURS"; }

/* --- values as words */
static void fmt_param(char *b, uint8_t id)
{
    uint8_t v = pat.v[id];
    switch (id) {
    case PR_TABLE: put_str(b, table_name(v)); return;
    case PR_WAVE: case PR_PEN: put_2(b, v); return;
    case PR_SCAN: {
        int32_t s = scan_waves();
        if (!s) put_str(b, "STILL"); else put_str(put_num(b, s, 1), s == 1 || s == -1 ? " WAVE" : " WAVES");
        return;
    }
    case PR_CUTOFF: if (v >= 100u) put_str(b, "OPEN"); else fmt_hz_q8(b, pitch_hz_q8(cutoff_qs() * 64)); return;
    case PR_SCAN_TIME: fmt_ms(b, time_ms[scan_time_index()]); return;
    case PR_KEY_SCAN: if (!key_scan()) put_str(b, "OFF"); else put_str(put_num(b, key_scan(), 1), " / OCT"); return;
    case PR_MODE: put_str(b, mode_names[v % MODES]); return;
    case PR_SUB: case PR_BLUR: case PR_FKEY: case PR_RESO: case PR_ECHO: case PR_REVERB:
        if (!v) put_str(b, "OFF"); else fmt(b, v, "%");
        return;
    case PR_FENV: {
        if (!v) { put_str(b, "OFF"); return; }
        uint32_t t = v * 60u / 100u;            /* tenths of an octave */
        char *p = put_str(put_num(put_str(b, "+"), (int32_t)(t / 10u), 0), ".");
        *p++ = (char)('0' + t % 10u);
        put_str(p, " OCT");
        return;
    }
    case PR_FDECAY: fmt_ms(b, time_ms[fdecay_index()]); return;
    case PR_FROM: put_str(b, wt_names[v % WT_TABLES]); return;
    case PR_DRAW_TIME: fmt_ms(b, draw_ms()); return;
    case PR_ATK: fmt_ms(b, time_ms[atk_index()]); return;
    case PR_DEC: fmt_ms(b, time_ms[dec_index()]); return;
    case PR_REL: fmt_ms(b, time_ms[rel_index()]); return;
    case PR_ECHO_TIME: put_str(b, echo_time_names[v % ECHO_TIMES]); return;
    case PR_LFO_TGT: put_str(b, lfo_target_names[v % LFO_TARGETS]); return;
    case PR_LFO_RATE: fmt_mhz(b, lfo_mhz()); return;
    case PR_LFO_SHAPE: put_str(b, lfo_shape_names[v % LFO_SHAPES]); return;
    case PR_ARP_PAT: put_str(b, arp_pattern_names[v % ARP_PATTERNS]); return;
    case PR_ARP_RATE: put_str(b, arp_rate_names[v % ARP_RATES]); return;
    case PR_ARP_OCT: fmt(b, v, v == 1u ? " OCTAVE" : " OCTAVES"); return;
    case PR_GLIDE: if (!v) put_str(b, "OFF"); else fmt_ms(b, time_ms[glide_index()]); return;
    default: fmt(b, v, "%"); return;
    }
}
static const char *param_label(uint8_t id)
{
    static const char *const names[NPARAM] = {
        "TABLE", "WAVE", "SCAN", "CUTOFF", "SCAN TIME", "KEY SCAN", "MODE", "SUB", "RESO", "ENV", "DECAY", "KEY",
        "PEN", "FROM", "DRAW TIME", "BLUR", "ATTACK", "DECAY", "SUSTAIN", "RELEASE", "SPACE", "REVERB", "ECHO TIME",
        "ECHO", "TARGET", "RATE", "DEPTH", "SHAPE", "LFO", "PATTERN", "RATE", "RANGE", "GATE", "ARP", "LATCH", "GLIDE"
    };
    return id < NPARAM ? names[id] : "";
}
static uint8_t param_off(uint8_t id)            /* a value that does nothing as it stands (drawn dim) */
{
    uint8_t v = pat.v[id];
    switch (id) {
    case PR_SCAN: return v == SCAN_ZERO;
    case PR_KEY_SCAN: return v == KEY_SCAN_ZERO;
    case PR_SUB: case PR_RESO: case PR_FENV: case PR_FKEY: case PR_BLUR: case PR_ECHO: case PR_REVERB: case PR_GLIDE: return !v;
    case PR_FDECAY: return !pat.v[PR_FENV];
    case PR_SCAN_TIME: return pat.v[PR_SCAN] == SCAN_ZERO;
    case PR_LFO_RATE: case PR_LFO_DEPTH: case PR_LFO_SHAPE: case PR_LFO_TGT: return !pat.v[PR_LFO_ON];
    case PR_ARP_PAT: case PR_ARP_RATE: case PR_ARP_OCT: case PR_ARP_GATE: return !pat.v[PR_ARP_ON];
    default: return 0;
    }
}
static void param_cell(uint32_t k, uint8_t id, uint8_t hot)
{
    char v[24];
    fmt_param(v, id);
    const pdef_t *d = &pdef[id];
    int32_t bar = param_discrete(id) ? -1 : (pat.v[id] - d->lo) * 256 / (d->hi - d->lo);
    lk_cell(k, param_label(id), v, bar, hot, param_off(id));
}

/* --- the table as a raster: each wave one thin scan line (its samples as light and dark), a black line between
 * them. The waves sounding now are red; the index on the right: where the scan starts and where it goes. */
#define RASTER_W 178
static uint16_t ramp_grey[32], ramp_red[32], ramp_ink[32];
static void ramps_init(void)
{
    for (int32_t i = 0; i < 32; i++) {
        int32_t t = i * 256 / 31;
        ramp_grey[i] = lk_blend(LK_BG, LK_GREY, t * t / 256);
        ramp_red[i] = lk_blend(lk_blend(LK_BG, LK_SIGNAL, 70), LK_SIGNAL, t);
        ramp_ink[i] = lk_blend(lk_blend(LK_BG, LK_INK, 50), LK_INK, t);
    }
}
static int32_t voice_row(uint32_t i) { int32_t p = v_pos_pub[i]; return p < 0 ? -1 : w_mode == M_SMOOTH ? p >> 8 : (p + 128) >> 8; }
static void draw_raster(const int8_t *tb, int32_t x0, int32_t w, uint64_t red, int32_t ink_row)
{
    for (int32_t r = 0; r < (int32_t)ROWS; r++) {
        const int8_t *wave = tb + r * (int32_t)WT_LEN;
        const uint16_t *ramp = (red >> r) & 1u ? ramp_red : r == ink_row ? ramp_ink : ramp_grey;
        int32_t y = 2 * r + 1;
        for (int32_t x = 0; x < w; x++) cv_pset(x0 + x, y, ramp[(wave[x * (int32_t)WT_LEN / w] + 128) >> 3]);
    }
}
static uint64_t rows_sounding(void)
{
    uint64_t m = 0;
    for (uint32_t i = 0; i < NV; i++) { int32_t r = voice_row(i); if (r >= 0 && r < (int32_t)ROWS && v_env_pub[i] > 300) m |= (uint64_t)1 << r; }
    return m;
}
static void draw_index(int32_t x0, uint64_t red)   /* the column on the right of the raster */
{
    int32_t a = pat.v[PR_WAVE], b = clampi(a + scan_waves(), 0, ROWS - 1);
    char n[4];
    for (int32_t r = 0; r < (int32_t)ROWS; r += 16) {
        uint64_t near = red >> (r > 5 ? r - 5 : 0) & 0x7FFu;   /* (no number where a red one stands) */
        if (!near) { put_2(n, (uint32_t)r); lk_label(x0 + 12, 2 * r, n, LK_FAINT); }
    }
    int32_t lo = a < b ? a : b, hi = a < b ? b : a;
    if (hi > lo) cv_rect(x0 + 3, 2 * lo + 1, 1, 2 * (hi - lo) + 1, LK_DIM);   /* the scan's way */
    cv_rect(x0, 2 * a + 1, 7, 1, LK_INK);       /* where it starts */
    if (b != a) for (int32_t x = 0; x < 7; x += 2) cv_pset(x0 + x, 2 * b + 1, LK_INK);   /* where it goes */
    for (int32_t r = 0; r < (int32_t)ROWS; r++)
        if ((red >> r) & 1u) {
            cv_rect(x0, 2 * r, 7, 3, LK_SIGNAL);
            put_2(n, (uint32_t)r);
            lk_label(x0 + 12, clampi(2 * r - 3, 0, LK_PIC_H - 10), n, LK_SIGNAL);
        }
}
static void draw_home_pic(void)
{
    lk_pic_begin();
    uint64_t red = rows_sounding();
    draw_raster(table_of(pat.v[PR_TABLE]), 0, RASTER_W, red, -1);
    draw_index(RASTER_W + 4, red);
    lk_pic_end();
}

/* --- EDIT WAVE: the scan as stacked lines, from the wave it starts on (in front) to the one it ends on (at the back),
 * the near ones hiding the far ones; the line a note is on now red. Under it, the scan in time: a staircase */
#define STACK 15
static void wave_line(const int8_t *w, int32_t base, int32_t amp, int32_t width, int32_t *horizon, uint16_t c)
{
    int32_t prev = 0;
    for (int32_t x = 0; x < width; x++) {
        int32_t y = base - w[x * (int32_t)WT_LEN / width] * amp / 127;
        int32_t y0 = x ? prev : y, lo = y0 < y ? y0 : y, hi = y0 < y ? y : y0;
        for (int32_t yy = lo; yy <= hi; yy++) if (yy < horizon[x]) cv_pset(x, yy, c);
        prev = y;
    }
    /* (the horizon after the line: a line hides what is drawn after it, below and behind) */
    for (int32_t x = 0; x < width; x++) {
        int32_t y = base - w[x * (int32_t)WT_LEN / width] * amp / 127;
        if (y < horizon[x]) horizon[x] = y;
    }
}
static void draw_scan_pic(void)
{
    lk_pic_begin();
    const int8_t *tb = table_of(pat.v[PR_TABLE]);
    int32_t a = pat.v[PR_WAVE], s = scan_waves(), W = (int32_t)LK_W, horizon[LK_W];
    for (int32_t x = 0; x < W; x++) horizon[x] = 1000;
    int32_t hit = -1;
    if (newest_pub >= 0 && s) {
        int32_t row = voice_row((uint32_t)newest_pub);
        if (row >= 0) hit = clampi(((row - a) * (STACK - 1) * 2 + s) / (2 * s), 0, STACK - 1);
    }
    /* the first wave in front (low on the page), the last at the back: drawn front to back, each hiding the rest */
    for (int32_t k = 0; k < STACK; k++) {
        int32_t r = clampi(a + s * k / (STACK - 1), 0, ROWS - 1), base = 86 - k * 58 / (STACK - 1);
        uint16_t c = k == hit ? LK_SIGNAL : k == 0 ? LK_INK : lk_blend(LK_GREY, LK_FAINT, k * 200 / STACK);
        wave_line(tb + r * (int32_t)WT_LEN, base, 11, W, horizon, c);
        if (!s) break;
    }
    /* the scan in time: STEPPED climbs in steps, SMOOTH and RAW glide; then it stays */
    int32_t y0 = 104, h = 20, steps = s < 0 ? -s : s, span = W - 64;
    cv_rect(0, y0 + h, W, 1, LK_FAINT);
    int32_t prev = y0 + h;
    for (int32_t x = 0; x < W; x++) {
        int32_t f = x * 256 / span;
        if (f > 256) f = 256;
        int32_t up = steps * f;                 /* Q8 waves */
        if (pat.v[PR_MODE] != M_SMOOTH) up = ((up + 128) >> 8) << 8;
        int32_t y = y0 + h - (steps ? up * h / (steps * 256) : 0);
        if (x) cv_line(x - 1, prev, x, y, LK_INK);
        prev = y;
    }
    char b[24];
    fmt_ms(b, time_ms[scan_time_index()]);
    cv_rect(span, y0 + h - 2, 1, 5, LK_DIM);
    lk_label(span + 6, y0 + 6, b, LK_DIM);
    lk_label(0, 0, s > 0 ? "SCAN UP THE TABLE" : s < 0 ? "SCAN DOWN THE TABLE" : "STILL: ONE WAVE", LK_DIM);
    lk_pic_end();
}

/* --- EDIT FILTER: the curve (a 4-pole low-pass and its resonance), from 20 Hz to 20 kHz; the cutoff a red mark, the
 * filter envelope's reach dotted after it, the cutoff a note has now a red dot */
static int32_t ilog2_q8(uint64_t v)             /* log2, Q8 (v > 0) */
{
    int32_t m = 0;
    while ((v >> m) > 1u) m++;
    uint32_t frac = m >= 8 ? (uint32_t)(v >> (m - 8)) & 255u : (uint32_t)(v << (8 - m)) & 255u;
    return m * 256 + (int32_t)frac;
}
static int32_t filter_db_q8(int32_t note_q8, int32_t cut_q8, int32_t fb)   /* the gain at a note, dB (Q8) */
{
    int32_t d = clampi(note_q8 - cut_q8, -48 * 256, 48 * 256);   /* semitones from the cutoff (Q8) */
    int32_t oct = d >= 0 ? d / 3072 : -((-d + 3071) / 3072), r = d - oct * 3072;
    int64_t w = (int64_t)(exp2_q30[r >> 2] >> 18);                 /* Q12: 2^(r/12) (exp2_q30: 768 steps an octave) */
    w = oct >= 0 ? w << oct : w >> -oct;
    int64_t a = 4096 - ((w * w) >> 12), b = 2 * w;                 /* (1 + jw)^2 */
    int64_t A = ((a * a - b * b) >> 12) + fb, B = (2 * a * b) >> 12;   /* (1 + jw)^4 + k */
    uint64_t m2 = (uint64_t)(A * A) + (uint64_t)(B * B);            /* |D|^2, Q24 */
    int32_t l = ilog2_q8(m2 ? m2 : 1u) - 24 * 256;                  /* log2 |D|^2 */
    int32_t dc = ilog2_q8((uint64_t)((4096 + fb) * (int64_t)(4096 + fb))) - 24 * 256;   /* (the level at DC: 0 dB) */
    return -((l - dc) * 1541 >> 9);                                 /* -10 log10 = -3.01 log2 */
}
#define F_LO (16 * 256)                         /* the curve's left edge: note 16 (21 Hz) */
#define F_SPAN (119 * 256)                      /* to note 135 (20 kHz) */
static void draw_filter_pic(void)
{
    lk_pic_begin();
    int32_t W = (int32_t)LK_W, top = 14, H = 100, fb = pat.v[PR_RESO] * 172;
    int32_t cut = cutoff_qs() * 64, env_to = cut + pat.v[PR_FENV] * 288 / 100 * 64;
    /* +18 dB at the top, -42 at the bottom */
    int32_t prev = 0, zero = top + 18 * H / 60;
    lk_hline_dotted(0, W - 1, zero, LK_FAINT);
    for (int32_t x = 0; x < W; x++) {
        int32_t db = filter_db_q8(F_LO + x * F_SPAN / W, cut, fb);
        int32_t y = clampi(top + (18 * 256 - db) * H / (60 * 256), top - 10, top + H);
        if (x) cv_line(x - 1, prev, x, y, LK_INK);
        prev = y;
    }
    int32_t cx = (cut - F_LO) * W / F_SPAN, ex = (clampi(env_to, 0, 135 * 256) - F_LO) * W / F_SPAN;
    if (pat.v[PR_FENV] && ex > cx) for (int32_t x = cx + 3; x < ex && x < W; x += 3) cv_pset(x, top + H + 6, LK_DIM);
    if (cx >= 0 && cx < W) cv_rect(cx, top + H + 3, 1, 7, LK_SIGNAL);
    if (newest_pub >= 0) {
        int32_t lx = (f_cut_pub * 64 - F_LO) * W / F_SPAN;
        if (lx >= 0 && lx < W) cv_rect(lx - 1, top + H + 5, 3, 3, LK_SIGNAL);
    }
    static const char *const marks[] = {"100", "1K", "10K"};
    static const int16_t mark_note[] = {43, 83, 123};   /* (the notes nearest 100 Hz, 1 kHz, 10 kHz) */
    for (uint32_t i = 0; i < 3u; i++) {
        int32_t x = (mark_note[i] * 256 - F_LO) * W / F_SPAN;
        cv_rect(x, top + H + 1, 1, 2, LK_DIM);
        lk_label(x + 3, 0, marks[i], LK_FAINT);
        cv_rect(x, 0, 1, 7, LK_FAINT);
    }
    lk_pic_end();
}

/* --- EDIT DRAW: YOURS as a raster on the left (the line drawing it red, running down), the PEN on the right: the wave
 * it lays down, from the FROM table */
static void draw_draw_pic(void)
{
    lk_pic_begin();
    int32_t rw = 128;
    draw_raster(table_of(T_YOURS), 0, rw, rows_sounding(), drawing.on ? drawing.row : -1);
    if (drawing.on && drawing.row >= 0) {
        int32_t y = 2 * drawing.row + 1;
        cv_rect(0, y, rw, 1, LK_SIGNAL);
        cv_rect(rw + 2, y - 1, 4, 3, LK_SIGNAL);
    }
    int32_t px = rw + 14, pw = (int32_t)LK_W - px;
    lk_label(px, 0, "PEN", LK_DIM);
    char b[4];
    put_2(b, pat.v[PR_PEN]);
    cv_text(px, 12, &LK_BIG, b, drawing.on ? LK_SIGNAL : LK_INK, LK_BG);
    int32_t base = 72;
    cv_rect(px, base, pw, 1, LK_FAINT);
    const int8_t *w = &wt[(pat.v[PR_FROM] % WT_TABLES * WT_WAVES + pat.v[PR_PEN]) * WT_LEN];
    int32_t prev = 0;
    for (int32_t x = 0; x < pw; x++) {
        int32_t y = base - w[x * (int32_t)WT_LEN / pw] * 22 / 127;
        if (x) cv_line(px + x - 1, prev, px + x, y, drawing.on ? LK_SIGNAL : LK_INK);
        prev = y;
    }
    lk_label(px, 104, "FROM", LK_DIM);
    lk_label(px, 116, wt_names[pat.v[PR_FROM] % WT_TABLES], LK_INK);
    lk_pic_end();
}

/* --- ENV: the loudness of a note held for a while and let go (the line), the filter's envelope (red dots) */
static void draw_env_pic(void)
{
    lk_pic_begin();
    int32_t W = (int32_t)LK_W, base = 112, H = 96;
    uint32_t total = 4000u, atk = time_ms[atk_index()], held_until = 2400u;
    int64_t a = 0, f = (int64_t)1 << 24, sus = (int64_t)pat.v[PR_SUS] * (1 << 24) / 100;
    int32_t prev = base;
    uint8_t peaked = 0;
    uint32_t dfall = fall_q24[dec_index()], rfall = fall_q24[rel_index()], ffall = fall_q24[fdecay_index()];
    uint32_t blocks = total * 2756u / 1000u / (uint32_t)W;   /* (blocks a pixel) */
    cv_rect(0, base, W, 1, LK_FAINT);
    int32_t hx = (int32_t)(held_until * (uint32_t)W / total);
    for (int32_t y = base - H; y < base; y += 3) cv_pset(hx, y, LK_FAINT);
    for (int32_t x = 0; x < W; x++) {
        uint32_t t = (uint32_t)x * total / (uint32_t)W;
        for (uint32_t k = 0; k < blocks; k++) {
            if (t < atk && t < held_until) a = (int64_t)((t * 65536u / (atk ? atk : 1u)) << 8);
            else if (!peaked && t < held_until) { a = (int64_t)1 << 24; peaked = 1; }
            else if (t < held_until) a = sus + (((a - sus) * dfall) >> 24);
            else a = (a * rfall) >> 24;
            f = (f * ffall) >> 24;
        }
        int32_t y = base - (int32_t)((a * H) >> 24);
        if (x) cv_line(x - 1, prev, x, y, LK_INK);
        prev = y;
        if (pat.v[PR_FENV] && !(x & 1)) cv_pset(x, base - (int32_t)((f * H) >> 24) * pat.v[PR_FENV] / 100, LK_SIGNAL);
    }
    lk_label(0, 0, "LOUDNESS", LK_DIM);
    if (pat.v[PR_FENV]) lk_label(72, 0, "FILTER", LK_SIGNAL);
    lk_label(hx + 4, 0, "KEY UP", LK_DIM);
    lk_label_right(W, base + 4, "4 S", LK_FAINT);
    lk_pic_end();
}

/* --- FX: the reverb as a field of hairlines, wider for a bigger SPACE; the echo's repeats as thin lines */
static void draw_fx_pic(void)
{
    lk_pic_begin();
    int32_t base = 112, W = (int32_t)LK_W;
    cv_rect(0, base, W, 1, LK_FAINT);
    int32_t r = 16 + pat.v[PR_SPACE] * 36 / 100, cx = 54, hmax = 16 + pat.v[PR_REVERB] * 74 / 100;
    uint16_t rc = lk_blend(LK_FAINT, LK_GREY, pat.v[PR_REVERB] * 256 / 100);
    for (int32_t dx = -r; dx <= r && pat.v[PR_REVERB]; dx += 2) {
        int32_t h = hmax - hmax * (dx < 0 ? -dx : dx) / (r + 1);
        if (h > 0) cv_rect(cx + dx, base - h, 1, h, rc);
    }
    int32_t step = 10 + pat.v[PR_ECHO_TIME] * 4, x = 124, h = 84;
    cv_rect(x, base - h, 1, h, LK_INK);
    x += step;
    h = 8 + 72 * pat.v[PR_ECHO] / 100;
    int32_t fb = 6000 + pat.v[PR_ECHO] * 180;
    for (uint32_t k = 0; k < 12u && x < W && h > 1 && pat.v[PR_ECHO]; k++) {
        cv_rect(x, base - h, 1, h, LK_SIGNAL);
        x += step;
        h = h * fb >> 15;
    }
    lk_label(0, 0, "REVERB", LK_DIM);
    lk_label(124, 0, "ECHO", LK_DIM);
    lk_pic_end();
}

/* --- LFO: its shape, a dot where it is */
static int32_t lfo_shape_at(uint32_t ph, uint8_t shape)
{
    switch (shape) {
    case LS_TRIANGLE: { int32_t t = (int32_t)(ph >> 16); return t < 32768 ? t * 2 - 32767 : (65535 - t) * 2 - 32767; }
    case LS_SQUARE: return ph < 0x80000000u ? 32767 : -32767;
    case LS_RANDOM: { uint32_t s = ((ph >> 29) + 1u) * 2654435761u; return (int32_t)(s >> 16) - 32768; }
    default: return sinq(ph);
    }
}
static void draw_lfo_pic(void)
{
    lk_pic_begin();
    uint8_t shape = pat.v[PR_LFO_SHAPE];
    int32_t mid = (int32_t)LK_PIC_H / 2, depth = pat.v[PR_LFO_ON] ? pat.v[PR_LFO_DEPTH] : 0, prev = mid;
    int32_t amp = depth ? 8 + depth * 46 / 100 : 30;
    uint16_t c = depth ? LK_INK : LK_DIM;
    lk_hline_dotted(0, LK_W - 1, mid, LK_FAINT);
    for (uint32_t x = 0; x < LK_W; x++) {
        int32_t y = mid - lfo_shape_at(x * (0xFFFFFFFFu / LK_W), shape) * amp / 32768;
        if (x) cv_line((int32_t)x - 1, prev, (int32_t)x, y, c);
        prev = y;
    }
    if (pat.v[PR_LFO_ON]) {
        uint32_t ph = lfo_ph_pub;
        int32_t x = (int32_t)((ph >> 16) * LK_W >> 16);
        cv_rect(x - 2, mid - lfo_shape_at(ph, shape) * amp / 32768 - 2, 5, 5, LK_SIGNAL);
    }
    lk_label(0, 0, lfo_target_names[pat.v[PR_LFO_TGT] % LFO_TARGETS], depth ? LK_INK : LK_DIM);
    lk_pic_end();
}

/* --- ARP: the held notes as steps, the one sounding red */
static void draw_arp_pic(void)
{
    lk_pic_begin();
    uint32_t n = held_n, oct = pat.v[PR_ARP_OCT], len = n * oct;
    if (!pat.v[PR_ARP_ON]) lk_label(0, 56, "ARP AGAIN: START IT, THEN HOLD KEYS", LK_DIM);
    else if (!n) lk_label(0, 56, "HOLD SOME KEYS", LK_DIM);
    else {
        if (len > 24u) len = 24u;
        int32_t cw = (int32_t)LK_W / (int32_t)len;
        if (cw > 24) cw = 24;
        int32_t lo = 999, hi = -999;
        for (uint32_t i = 0; i < n; i++) { if (held_note[i] < lo) lo = held_note[i]; if (held_note[i] > hi) hi = held_note[i]; }
        hi += 12 * ((int32_t)oct - 1);
        uint8_t srt[HELD_MAX];
        for (uint32_t i = 0; i < n; i++) srt[i] = held_note[i];
        if (pat.v[PR_ARP_PAT] != AP_ORDER)
            for (uint32_t i = 1; i < n; i++) { uint8_t t = srt[i]; int32_t j = (int32_t)i - 1; while (j >= 0 && srt[j] > t) { srt[j + 1] = srt[j]; j--; } srt[j + 1] = t; }
        for (uint32_t i = 0; i < len; i++) {
            int32_t note = srt[i % n] + 12 * (int32_t)(i / n);
            int32_t y = (int32_t)LK_PIC_H - 12 - (note - lo) * ((int32_t)LK_PIC_H - 32) / (hi - lo ? hi - lo : 1);
            uint8_t cur = arp_step_pub == (int32_t)i;
            cv_rect((int32_t)i * cw + 2, y, cw - 4, 3, cur ? LK_SIGNAL : LK_INK);
        }
    }
    lk_pic_end();
}

/* --- SEQ: the steps on top, the motion lanes under them */
static void draw_seq_pic(void)
{
    lk_pic_begin();
    int32_t ntop = 4, nh = 52, W = (int32_t)LK_W;
    if (!seq.n) {
        lk_label(0, 4, rec_on ? "PLAY NOTES, ONE BY ONE" : "NOTES: REC, THEN KEYS", rec_on ? LK_SIGNAL : LK_DIM);
        if (!lanes_used()) lk_label(0, 18, "MOTION: PLAY, REC, TURN KNOBS", LK_DIM);
    } else {
        int32_t lo = 127, hi = 0;
        for (uint32_t i = 0; i < seq.n; i++) if (seq.note[i]) { if (seq.note[i] < lo) lo = seq.note[i]; if (seq.note[i] > hi) hi = seq.note[i]; }
        uint32_t shown = (seq.n + 7u) & ~7u;
        int32_t cw = W / (int32_t)shown;
        for (uint32_t i = 0; i < shown; i++) {
            int32_t x = (int32_t)i * cw;
            uint8_t cur = seq_step_pub == (int32_t)i;
            if (i >= seq.n) { cv_rect(x + 1, ntop + nh - 2, cw - 2, 1, LK_FAINT); continue; }
            if (!seq.note[i]) { cv_rect(x + 1, ntop + nh - 2, cw - 2, 1, cur ? LK_SIGNAL : LK_DIM); continue; }
            int32_t y = ntop + nh - 6 - (seq.note[i] - lo) * (nh - 10) / (hi - lo ? hi - lo : 1);
            cv_rect(x + 1, y, cw - 2, 3, cur ? LK_SIGNAL : LK_INK);
        }
    }
    int32_t ly = 70, lh = 54;
    cv_rect(0, ly - 4, W, 1, LK_FAINT);
    for (uint32_t i = 0; i < LANES; i++) {
        if (lane[i].id == 0xFF) continue;
        const pdef_t *d = &pdef[lane[i].id];
        int32_t span = d->hi - d->lo ? d->hi - d->lo : 1, prev = 0;
        uint16_t c = lane[i].suspended ? LK_DIM : i == writing ? LK_SIGNAL : LK_INK;
        for (int32_t x = 0; x < W; x++) {
            uint32_t k = (uint32_t)x * PTS / (uint32_t)W;
            int32_t y = ly + lh - 1 - (lane[i].pt[k] - d->lo) * (lh - 2) / span;
            if (x) cv_line(x - 1, prev, x, y, c);
            prev = y;
        }
        lk_label(0, ly + (int32_t)i * 11, param_label(lane[i].id), LK_DIM);
    }
    int32_t pos = motion_pos();
    if (pos >= 0 && lanes_used()) cv_rect(pos * W / (int32_t)(PTS * 256u), ly, 1, lh, LK_SIGNAL);
    lk_pic_end();
}

static void draw_seq_cells(void)
{
    char v[16];
    lk_cell(0, "RATE", seq_rate_names[seqset.rate % 3u], -1, 0, 0);
    fmt(v, seqset.gate, "%");
    lk_cell(1, "GATE", v, seqset.gate * 256 / 100, 0, 0);
    fmt(v, seq.n, seq.n == 1u ? " STEP" : " STEPS");
    lk_cell(2, "LENGTH", seq.n ? v : "NONE", seq.n ? (int32_t)(seq.n * 256u / SEQ_MAX) : -1, 0, !seq.n);
    lk_cell(3, "MOTION", motion_names[seqset.motion % MOTION_SPEEDS], -1, 0, !lanes_used());
}

/* --- GLO: the twelve notes in a row from the key, the key red, the scale's notes white (outlines with the scale off) */
static void draw_glo_pic(void)
{
    lk_pic_begin();
    cv_text(0, 6, &LK_BIG, pc_names[set.key % 12u], LK_SIGNAL, LK_BG);
    lk_label(48, 10, set.snap ? scales[scale_now.scale].name : "SCALE OFF", set.snap ? LK_INK : LK_DIM);
    lk_label(48, 22, set.snap ? "THE KEYS SNAP TO IT" : "THE KEYS AS THEY ARE", LK_DIM);
    int32_t cw = (int32_t)LK_W / 12, y = 64, h = 40;
    for (uint32_t i = 0; i < 12u; i++) {
        uint32_t pc = (set.key + i) % 12u;
        int32_t x = (int32_t)i * cw;
        uint8_t in = set.snap && scale_contains((uint8_t)pc), root = i == 0;
        uint16_t c = root ? LK_SIGNAL : in ? LK_INK : LK_FAINT;
        if (in || root) cv_rect(x + 2, y, cw - 4, h, c);
        else { cv_rect(x + 2, y, cw - 4, 1, c); cv_rect(x + 2, y + h - 1, cw - 4, 1, c); cv_rect(x + 2, y, 1, h, c); cv_rect(x + cw - 3, y, 1, h, c); }
        lk_label(x + 2, y + h + 4, pc_names[pc], root ? LK_SIGNAL : in ? LK_INK : LK_DIM);
    }
    lk_pic_end();
}

static void draw_glo_cells(void)
{
    char v[24];
    if (glo_page2) {
        fmt(v, (int32_t)bpm_now(), clk_ext() ? " MIDI" : " BPM");
        lk_cell(0, "TEMPO", v, (int32_t)(set.tempo - 40u) * 256 / 200, 0, 0);
        put_str(put_num(v, set.concert, 1), " CENTS");
        lk_cell(1, "CONCERT", set.concert ? v : "A = 440", (set.concert + 50) * 256 / 100, set.concert != 0, 0);
        if (set.ch) fmt(v, set.ch, "");
        lk_cell(2, "MIDI CH", set.ch ? v : "OMNI", -1, 0, 0);
        lk_cell(3, "SYNC", set.sync_int ? "INTERNAL" : "AUTO", -1, 0, 0);
        return;
    }
    lk_cell(0, "KEY", pc_names[set.key % 12u], -1, 0, 0);
    lk_cell(1, "SCALE", scales[scale_now.scale].name, -1, 0, !set.snap);
    lk_cell(2, "SCALE", set.snap ? "ON" : "OFF", -1, 0, !set.snap);
    param_cell(3, PR_GLIDE, 0);
}

/* ------------------------------------------------------------------------------------- knobs and keys */
static int32_t step_clamp(int32_t v, int32_t d, int32_t lo, int32_t hi)
{
    v += d;
    return v < lo ? lo : v > hi ? hi : v;
}

static void param_turn(uint8_t id, int32_t d)   /* a knob on a setting of the sound: the motion lanes hear it */
{
    if (!d || id >= NPARAM) return;
    uint8_t before = pat.v[id];
    pat.v[id] = (uint8_t)step_clamp(before, d * pdef[id].step, pdef[id].lo, pdef[id].hi);
    if (id == PR_LFO_DEPTH && d > 0) pat.v[PR_LFO_ON] = 1;
    if (id == PR_PEN && !drawing.on) { draw_start(fm1_ms); say("DRAWING: KEEP TURNING PEN"); }
    motion_touch(id, before);
}

static int8_t knob_param(uint8_t page, uint32_t k)   /* the setting a knob turns on a page (-1: not a sound's) */
{
    switch (page) {
    case P_HOME: return (int8_t)(PR_TABLE + k);
    case P_FX: return (int8_t)(PR_SPACE + k);
    case P_EDIT: return (int8_t)(PR_SCAN_TIME + 4u * sel + k);
    case P_ENV: return (int8_t)(PR_ATK + k);
    case P_LFO: return (int8_t)(PR_LFO_TGT + k);
    case P_ARP: return (int8_t)(PR_ARP_PAT + k);
    case P_GLO: return !glo_page2 && k == 3u ? (int8_t)PR_GLIDE : -1;
    default: return -1;
    }
}

static void edit_page(uint8_t page, const int32_t s[4])
{
    for (uint32_t k = 0; k < 4u; k++) {
        if (!s[k]) continue;
        int8_t id = knob_param(page, k);
        if (id >= 0) { param_turn((uint8_t)id, s[k]); continue; }
        if (page == P_SEQ) {
            if (k == 0) seqset.rate = (uint8_t)step_clamp(seqset.rate, s[k], 0, 2);
            if (k == 1) seqset.gate = (uint8_t)step_clamp(seqset.gate, s[k] * 5, 5, 100);
            if (k == 2 && seq.n) seq.n = (uint8_t)step_clamp(seq.n, s[k], 1, SEQ_MAX);
            if (k == 3) seqset.motion = (uint8_t)step_clamp(seqset.motion, s[k], 0, MOTION_SPEEDS - 1);
        } else if (page == P_GLO && glo_page2) {
            if (k == 0) { set.tempo = (uint8_t)step_clamp(set.tempo, s[k], 40, 240); clk_tempo = set.tempo; }
            if (k == 1) { set.concert = (int8_t)step_clamp(set.concert, s[k], -50, 50); held_publish(); }
            if (k == 2) { set.ch = (uint8_t)step_clamp(set.ch, s[k], 0, 16); midi_ch = set.ch; }
            if (k == 3) { set.sync_int = s[k] > 0; clock_set_sync(set.sync_int); }
        } else if (page == P_GLO) {
            if (k == 0) set.key = (uint8_t)((set.key + 120 + s[k]) % 12);
            if (k == 1) set.scale = (uint8_t)(((int32_t)set.scale + (int32_t)SCALE_COUNT * 4 + s[k]) % (int32_t)SCALE_COUNT);
            if (k == 2) set.snap = s[k] > 0;
            scale_apply();
            held_publish();
        }
    }
}

static uint8_t button_page(uint32_t button)
{
    switch (button) {
    case BTN_HOME: return P_HOME;
    case BTN_FX: return P_FX;
    case BTN_EDIT: return P_EDIT;
    case BTN_ENV: return P_ENV;
    case BTN_LFO: return P_LFO;
    case BTN_ARP: return P_ARP;
    case BTN_SEQ: return P_SEQ;
    case BTN_GLO: return P_GLO;
    default: return 0xFF;
    }
}

/* the header: each page its number (the EDIT pages 02, 03, 04), its name; red while something is being made */
static uint32_t page_number(uint8_t page)
{
    switch (page) {
    case P_HOME: return 1;
    case P_EDIT: return 2u + sel;
    case P_ENV: return 5;
    case P_FX: return 6;
    case P_LFO: return 7;
    case P_ARP: return 8;
    case P_SEQ: return 9;
    default: return glo_page2 ? 11u : 10u;
    }
}
static const char *page_name(uint8_t page)
{
    switch (page) {
    case P_HOME: return "HOME";
    case P_EDIT: return sel_names[sel % EDIT_PAGES];
    case P_ENV: return "ENV";
    case P_FX: return "SPACE";
    case P_LFO: return pat.v[PR_LFO_ON] ? "LFO ON" : "LFO OFF";
    case P_ARP: return !pat.v[PR_ARP_ON] ? "ARP OFF" : pat.v[PR_ARP_LATCH] ? "ARP LATCH" : "ARP ON";
    case P_SEQ: return rec_on ? "SEQ REC" : clk_run ? "SEQ PLAY" : "SEQ";
    default: return glo_page2 ? "GLOBAL 2" : "GLOBAL";
    }
}
static uint8_t page_hot(uint8_t page)
{
    return (page == P_SEQ && rec_on) || (page == P_EDIT && sel == E_DRAW && drawing.on);
}

static void draw_hint(uint8_t page)
{
    static char b[40];
    switch (page) {
    case P_HOME:
        if (holding()) { lk_footer(pat.v[PR_ARP_ON] ? "LATCH  SEL: LET GO" : "HOLD  SEL: LET GO", LK_SIGNAL); return; }
        preset_name(preset, b);
        lk_footer(b, LK_DIM);
        return;
    case P_EDIT:
        if (sel == E_DRAW && drawing.on) {
            char *p = put_str(b, "DRAWING  ROW ");
            put_str(put_2(p, (uint32_t)(drawing.row < 0 ? 0 : drawing.row)), " / 64");
            lk_footer(b, LK_SIGNAL);
            return;
        }
        lk_footer(sel == E_WAVE ? "EDIT: FILTER" : sel == E_FILTER ? "EDIT: DRAW" : "TURN PEN: A LINE RUNS DOWN YOURS", LK_DIM);
        return;
    case P_ENV: lk_footer("A NOTE, HELD AND LET GO", LK_DIM); return;
    case P_FX: lk_footer("FROM A ROOM TO A HALL", LK_DIM); return;
    case P_LFO: lk_footer("LFO AGAIN: ON / OFF", LK_DIM); return;
    case P_ARP: lk_footer(pat.v[PR_ARP_LATCH] ? "SEL: LATCH OFF" : "ARP AGAIN: ON / OFF   SEL: LATCH", LK_DIM); return;
    case P_SEQ:
        lk_footer(rec_on ? (clk_run ? "TURN KNOBS: MOTION" : "REC: DONE   SEL: A REST") :
                  seq.n || lanes_used() ? "PLAY, THEN REC: KNOBS" : "REC: RECORD NOTES", rec_on ? LK_SIGNAL : LK_DIM);
        return;
    default: lk_footer(glo_page2 ? "GLO: KEY AND SCALE" : "KEYS: THE KEY   GLO: PAGE 2", LK_DIM); return;
    }
}

#define MIX(v) (h = (h ^ (uint32_t)(v)) * 16777619u)
static uint32_t page_state(uint8_t page)
{
    uint32_t h = 2166136261u;
    MIX(sel); MIX(set.key); MIX(set.scale); MIX(set.snap); MIX(set.concert); MIX(set.octave);
    for (uint32_t i = 0; i < NPARAM; i++) MIX(pat.v[i]);
    switch (page) {
    case P_HOME: case P_EDIT: {
        uint64_t m = rows_sounding();
        MIX((uint32_t)m); MIX((uint32_t)(m >> 32));
        MIX(newest_pub);
        if (page == P_EDIT && sel == E_WAVE && newest_pub >= 0) MIX(voice_row((uint32_t)newest_pub));
        if (page == P_EDIT && sel == E_FILTER && newest_pub >= 0) MIX(f_cut_pub >> 1);
        if (pat.v[PR_TABLE] == T_YOURS || (page == P_EDIT && sel == E_DRAW)) { MIX(yours_ix); MIX(drawing.row); MIX(drawing.on); }
        break;
    }
    case P_LFO: MIX(lfo_ph_pub >> 25); break;
    case P_ARP: MIX(held_seq); MIX(arp_step_pub); break;
    case P_SEQ:
        MIX(seq.n); MIX(seq_step_pub); MIX(rec_on); MIX(writing); for (uint32_t i = 0; i < seq.n; i++) MIX(seq.note[i]);
        MIX(motion_pos() >> 8);
        for (uint32_t i = 0; i < LANES; i++) { MIX(lane[i].id); MIX(lane[i].suspended); if (lane[i].id != 0xFF) for (uint32_t k = 0; k < PTS; k++) MIX(lane[i].pt[k]); }
        break;
    default: break;
    }
    return h;
}

static uint32_t row_state(uint8_t page)
{
    uint32_t h = 2166136261u;
    MIX(glo_page2); MIX(sel); MIX(set.key); MIX(set.concert); MIX(set.scale); MIX(set.snap);
    for (uint32_t i = 0; i < NPARAM; i++) MIX(pat.v[i]);
    if (page == P_SEQ) { MIX(seqset.rate); MIX(seqset.gate); MIX(seq.n); MIX(seqset.motion); MIX(lanes_used()); }
    if (page == P_GLO) { MIX(set.tempo); MIX(set.ch); MIX(set.sync_int); MIX(bpm_now()); MIX(clk_ext()); }
    if (page == P_EDIT) MIX(drawing.on);
    return h;
}
#undef MIX

static void draw_page(uint8_t page, uint8_t whole)
{
    switch (page) {
    case P_HOME: draw_home_pic(); break;
    case P_FX: draw_fx_pic(); break;
    case P_EDIT: if (sel == E_WAVE) draw_scan_pic(); else if (sel == E_FILTER) draw_filter_pic(); else draw_draw_pic(); break;
    case P_ENV: draw_env_pic(); break;
    case P_LFO: draw_lfo_pic(); break;
    case P_ARP: draw_arp_pic(); break;
    case P_SEQ: draw_seq_pic(); break;
    default: draw_glo_pic(); break;
    }
    if (!whole) return;
    if (page == P_SEQ) { draw_seq_cells(); return; }
    if (page == P_GLO) { draw_glo_cells(); return; }
    for (uint32_t k = 0; k < 4u; k++) {
        int8_t id = knob_param(page, k);
        if (id >= 0) param_cell(k, (uint8_t)id, page == P_EDIT && sel == E_DRAW && k == 0 && drawing.on);
    }
}

static uint32_t idle_ok;
static void app_idle(void) { if (idle_ok) midi_poll(1); }

/* ----------------------------------------------------------------------------------------------- the loop */
#define NBTN 18u
static void app_main(void)
{
    uint32_t held_since[NBTN] = {0};
    uint32_t long_done = 0, was_on_page = 0;
    uint8_t page = P_HOME, drawn_page = 0xFF;
    uint32_t prev_keys = 0, drawn_state = 0, drawn_rows = 0, drawn_footer = ~0u, title_state = ~0u;
    static char msg[48];
#if !BOARD_SMK37
    uint8_t battery_drawn = UINT8_MAX;
#endif

    pdef_init();
    ramps_init();
    if (settings_load(&set, sizeof set) || set.ver != SET_VER) {
        set.ver = SET_VER; set.ch = 0; set.sync_int = 0; set.tempo = 120; set.key = 0; set.scale = SCALE_DEFAULT;
        set.snap = 0; set.octave = 0; set.concert = 0;
    }
    if (set.ch > 16u) set.ch = 0;
    if (set.tempo < 40u || set.tempo > 240u) set.tempo = 120;
    if (set.key > 11u) set.key = 0;
    if (set.scale >= SCALE_COUNT) set.scale = SCALE_DEFAULT;
    if (set.octave < -2 || set.octave > 2) set.octave = 0;
    if (set.concert < -50 || set.concert > 50) set.concert = 0;
    set.sync_int &= 1u;
    set.snap &= 1u;
    midi_ch = set.ch;
    clk_tempo = set.tempo;
    clock_set_sync(set.sync_int);
    scale_apply();
    presets_init();
    preset_load(0);
    yours_poll(0);
    sound_publish();

    draw_boot_logo();
    uint32_t boot_started = fm1_ms;
    for (;;) {
        if (mirror_poll()) drawn_page = 0xFF;
        if (backup_poll()) { platform_poll(); continue; }
        platform_poll();
        clock_poll();
        uint32_t now = fm1_ms, rel;
        uint32_t b = fm1_input_edges(&rel);
        uint32_t held_b = fm1_in.buttons;

        /* ---- buttons: pages on press; holds; taps on release */
        for (uint32_t i = 0; i < NBTN; i++) {
            uint32_t bit = 1u << i;
            if (b & bit) {
                held_since[i] = now;
                long_done &= ~bit;
                uint8_t to = button_page(i);
                if (to != 0xFF) {
                    if (page == to) was_on_page |= bit; else was_on_page &= ~bit;
                    page = to;
                }
                if (i == BTN_OCT_DOWN || i == BTN_OCT_UP) {
                    set.octave = (int8_t)step_clamp(set.octave, i == BTN_OCT_UP ? 1 : -1, -2, 2);
                    char *p = put_str(msg, "KEYS: OCTAVE ");
                    if (set.octave) put_num(p, set.octave, 1); else put_str(p, "0");
                    say(msg);
                }
            }
            if ((held_b & bit) && !(long_done & bit) && now - held_since[i] >= LONG_MS && !(b & bit)) {
                if (i == BTN_SEQ && page == P_SEQ) { long_done |= bit; seq.n = 0; say("SEQ NOTES CLEARED"); }
                if (i == BTN_REC) { long_done |= bit; motion_clear(); say("MOTION CLEARED"); }
                if (i == BTN_ARP) {
                    long_done |= bit;
                    if (!pat.v[PR_ARP_ON]) { all_off(); pat.v[PR_ARP_ON] = 1; }
                    hold_set(!pat.v[PR_ARP_LATCH]);
                }
            }
            if ((rel & bit) && !(long_done & bit)) {
                if (i == BTN_EDIT && (was_on_page & bit)) sel = (uint8_t)((sel + 1u) % EDIT_PAGES);
                if (i == BTN_GLO && (was_on_page & bit)) glo_page2 = !glo_page2;
                if (i == BTN_LFO && (was_on_page & bit)) { pat.v[PR_LFO_ON] = !pat.v[PR_LFO_ON]; say(pat.v[PR_LFO_ON] ? "LFO ON" : "LFO OFF"); }
                if (i == BTN_ARP && (was_on_page & bit)) {
                    all_off();
                    pat.v[PR_ARP_ON] = !pat.v[PR_ARP_ON];
                    if (!pat.v[PR_ARP_ON]) pat.v[PR_ARP_LATCH] = 0;
                    say(pat.v[PR_ARP_ON] ? "ARP ON" : "ARP OFF");
                }
                if (i == BTN_PLAY) clock_toggle();
                if (i == BTN_REC) {
                    rec_on = !rec_on;
                    rec_fresh = rec_on && !clk_run;
                    if (rec_on) page = P_SEQ;
                    say(rec_on ? (clk_run ? "REC: TURN KNOBS, PLAY KEYS" : "REC: PLAY THE NOTES") : "RECORDED");
                }
                if (i == BTN_SEL) {
                    if (rec_on && !clk_run) { seq_record(0); say("A REST"); }
                    else hold_set(!holding());
                }
            }
        }
        if (b & (1u << BTN_SAVE)) {             /* SAVE: the sound into a USER slot, and the settings */
            uint8_t slot = preset >= FACTORY ? preset : last_user;
            draw_stop();
            store.user[slot - FACTORY] = pat;
            store.magic = PRESET_MAGIC;
            note_send(2, 0, 0, 0);
            int ok = blob_save(PRESET_BLOB, &store, sizeof store) >= 0;
            settings_save(&set, sizeof set);
            preset = last_user = slot;
            char *p = put_str(msg, ok ? "SAVED TO " : "COULD NOT SAVE ");
            preset_name(slot, p);
            say(msg);
        }

        /* ---- encoders: SELECT the EDIT page; ALGORITHM the TABLE; PRESETS a sound */
        int32_t e = fm1_enc_take(ENC_SELECT);
        if (e) {
            sel = (uint8_t)step_clamp(sel, e, 0, EDIT_PAGES - 1);
            page = P_EDIT;
        }
        e = fm1_enc_take(ENC_ALGORITHM);
        if (e) {
            param_turn(PR_TABLE, e);
            put_str(put_str(msg, "TABLE: "), table_name(pat.v[PR_TABLE]));
            say(msg);
        }
        e = fm1_enc_take(ENC_PRESETS);
        if (e) {
            all_off();
            preset_load((uint8_t)step_clamp(preset, e, 0, FACTORY + USERS - 1));
            preset_name(preset, msg);
            say(msg);
        }
        int32_t steps[4];
        for (uint32_t k = 0; k < 4; k++) steps[k] = fm1_enc_take(ENC_KNOB1 + k);
        if (steps[0] || steps[1] || steps[2] || steps[3]) edit_page(page, steps);

        /* ---- the keys (GLO: the key) */
        uint32_t keys = fm1_in.notes, down = keys & ~prev_keys, up = prev_keys & ~keys;
        prev_keys = keys;
        for (uint32_t k = 0; k < 27u; k++) {
            int32_t note = lowest_note() + (int32_t)k;
            if (up >> k & 1u) play(0, (uint8_t)note);
            if (down >> k & 1u) {
                if (page == P_GLO) { glo_key((uint8_t)note); say(say_glo_key()); }
                else play(1, (uint8_t)note);
            }
        }

        midi_poll(0);
        motion_poll(now);
        draw_poll(now);
        yours_poll(now);
        sound_publish();
        if (message && now - message_at > 1500u) message = 0;

        /* ---- LEDs: the keys held lit; with SCALE ON the scale's notes glow. SEL: lit while HOLD is on */
        for (uint32_t k = 0; k < 27u; k++) {
            int32_t n = lowest_note() + (int32_t)k, pc = (n + 1200) % 12;
            fm1_led_key(KEY_LED(k), keys >> k & 1u);
            fm1_led_key_glow(KEY_LED(k), set.snap ? scale_contains((uint8_t)pc) : pc == set.key % 12u);
        }
        static uint32_t beat_seen, beat_t;
        if (clk_ui_beat != beat_seen) { beat_seen = clk_ui_beat; beat_t = now; }
        fm1_led_key(BTN_FX, page == P_FX);
        fm1_led_key_glow(BTN_FX, pat.v[PR_REVERB] || pat.v[PR_ECHO]);
        fm1_led_key(BTN_SEL, holding());
        fm1_led_key(BTN_OCT_UP, set.octave > 0);
        fm1_led_key(BTN_OCT_DOWN, set.octave < 0);
        fm1_led_key(BTN_PLAY, clk_run && now - beat_t > 90u);
        fm1_led_key(BTN_REC, rec_on && (now / 300u) % 2u == 0);
        fm1_led_key_glow(BTN_REC, lanes_used() != 0);
        fm1_led_key(BTN_HOME, page == P_HOME || lim_pub < 26000);
        fm1_led_key(BTN_SEQ, page == P_SEQ);
        fm1_led_key_glow(BTN_SEQ, seq.n != 0);
        fm1_led_key(BTN_EDIT, page == P_EDIT || (drawing.on && (now / 150u) % 2u == 0));
        fm1_led_key(BTN_ENV, page == P_ENV);
        fm1_led_key(BTN_LFO, page == P_LFO);
        fm1_led_key_glow(BTN_LFO, pat.v[PR_LFO_ON] && pat.v[PR_LFO_DEPTH]);
        fm1_led_key(BTN_ARP, page == P_ARP);
        fm1_led_key_glow(BTN_ARP, pat.v[PR_ARP_ON]);
        fm1_led_key(BTN_GLO, page == P_GLO);
        fm1_led_key(BTN_SAVE, message && message == msg && now - message_at < 1500u && preset >= FACTORY);

        /* ---- the screen */
        if (drawn_page == 0xFF && now - boot_started < BOOT_LOGO_MS && !b && !keys) continue;
        idle_ok = 1;
        uint8_t whole = page != drawn_page;
        if (whole) {
            lk_frame();
            drawn_page = page;
            drawn_footer = title_state = ~0u;
#if !BOARD_SMK37
            battery_drawn = UINT8_MAX - 1u;
#endif
        }
        uint32_t ts = page_number(page) * 2654435761u ^ (uint32_t)page_hot(page) << 30;
        for (const char *c = page_name(page); *c; c++) ts = (ts ^ (uint8_t)*c) * 16777619u;
        if (ts != title_state) {
            lk_header(page_number(page), page_name(page), page_hot(page));
            title_state = ts;
        }
        uint32_t ps = page_state(page), rs = row_state(page);
        if (whole || ps != drawn_state || rs != drawn_rows) {
            draw_page(page, whole || rs != drawn_rows);
            drawn_state = ps;
            drawn_rows = rs;
        }
        uint32_t fs = (uint32_t)(uintptr_t)message ^ message_at * 31u ^ (uint32_t)page << 3 ^ (uint32_t)pat.v[PR_ARP_ON] << 9 ^
                      (uint32_t)rec_on << 10 ^ (uint32_t)sel << 11 ^ (uint32_t)glo_page2 << 14 ^ (uint32_t)holding() << 15 ^
                      (uint32_t)clk_run << 16 ^ (uint32_t)(seq.n != 0) << 17 ^ lanes_used() << 18 ^ (uint32_t)pat.v[PR_ARP_LATCH] << 21 ^
                      (uint32_t)preset << 22 ^ (uint32_t)drawing.on << 27 ^ (uint32_t)drawing.row * 97u;
        if (fs != drawn_footer) {
            if (message) lk_footer(message, LK_INK); else draw_hint(page);
            drawn_footer = fs;
        }
#if !BOARD_SMK37
        uint8_t battery_level = read_battery_level(now);
        if (battery_drawn != battery_level) { lk_battery(battery_level); battery_drawn = battery_level; }
#endif
        idle_ok = 0;
    }
}
