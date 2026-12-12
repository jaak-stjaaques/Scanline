/* SPDX-License-Identifier: GPL-3.0-only */
/* THE CLASSIC LOOK: the screen of the classic series (SCANLINE is the first). One file, so another firmware can take it
 * as it is: include it after platform.c, set LK_APP (the name on top) and, if it likes, LK_SIGNAL (its one colour).
 *
 *   black, a fine grid of dots, thin lines; small capitals (Inter SemiBold, spaced apart) for the names, Inter Medium
 *   for the values; white for what is there, grey for what is not, one colour for what moves
 *
 *     +--------------------------------------------+
 *     | SCANLINE  01 HOME               |||| bat   |   the header: the firmware, the page's number and name
 *     |--------------------------------------------|
 *     |                                            |   the picture: 216 x 128, the page draws it (lk_pic_*)
 *     |  .   .   .   .   .   .   .   .   .   .     |
 *     |                                            |
 *     |--------------------------------------------|
 *     | 1 TABLE            | 2 WAVE                |   the four knobs, two by two: a number, a name, the value,
 *     | HARMONICS          | 37                    |   a hairline under it (how far it is turned)
 *     | 3 SCAN             | 4 CUTOFF              |
 *     | +32                | 2.1 KHZ               |
 *     | > the line at the bottom: a hint, or what just happened
 *     +--------------------------------------------+
 *
 * Nothing in it imitates a panel: no knobs drawn, no wood, no screws. */
#include "look_font.h"

#ifndef LK_APP
#define LK_APP APP_NAME
#endif
#ifndef LK_SIGNAL
#define LK_SIGNAL RGB(255, 59, 31)              /* the one colour: SCANLINE's, a hot red */
#endif
#define LK_BG RGB(0, 0, 0)
#define LK_INK RGB(242, 242, 238)
#define LK_DIM RGB(118, 118, 114)
#define LK_FAINT RGB(46, 46, 44)
#define LK_DOT RGB(34, 34, 33)

#define LK_X 12u                                /* the margins: 12 each side */
#define LK_W 216u
#define LK_HEAD_Y 8u
#define LK_RULE1_Y 21u
#define LK_PIC_Y 27u
#define LK_PIC_H 128u
#define LK_RULE2_Y 160u
#define LK_CELL_Y 165u
#define LK_CELL_H 28u
#define LK_CELL_W 106u
#define LK_FOOT_Y 225u
#define LK_DOT_STEP 8

static uint16_t lk_blend(uint16_t a, uint16_t b, int32_t t)   /* RGB565: a .. b, t 0 .. 256 */
{
    t = t < 0 ? 0 : t > 256 ? 256 : t;
    int32_t ra = a >> 11, ga = (a >> 5) & 63, ba = a & 31, rb = b >> 11, gb = (b >> 5) & 63, bb = b & 31;
    return (uint16_t)(((ra + (rb - ra) * t / 256) << 11) | ((ga + (gb - ga) * t / 256) << 5) | (ba + (bb - ba) * t / 256));
}

/* the whole frame: black, the two rules (once, when a page is drawn whole) */
static void lk_frame(void)
{
    lcd_fill(0, 0, 240, 240, LK_BG);
    lcd_fill(LK_X, LK_RULE1_Y, LK_W, 1, LK_FAINT);
    lcd_fill(LK_X, LK_RULE2_Y, LK_W, 1, LK_FAINT);
}

/* the header: "SCANLINE  01 HOME" (the number dim, the name in the signal colour when hot) */
static void lk_header(uint32_t number, const char *name, uint8_t hot)
{
    char n[4] = {(char)('0' + number / 10u % 10u), (char)('0' + number % 10u), 0, 0};
    cv_begin(LK_W - 30u, LK_TINY.h, LK_BG);
    int32_t x = cv_text(0, 0, &LK_TINY, LK_APP, LK_INK, LK_BG) + 10;
    x = cv_text(x, 0, &LK_TINY, n, LK_DIM, LK_BG) + 5;
    cv_text(x, 0, &LK_TINY, name, hot ? LK_SIGNAL : LK_INK, LK_BG);
    cv_blit(LK_X, LK_HEAD_Y);
}

/* the battery: four short bars (level 0..3: how many lit; 255: not known) */
static void lk_battery(uint8_t level)
{
    cv_begin(22, 8, LK_BG);
    for (uint32_t i = 0; i < 4u; i++) {
        uint16_t c = level == 255u ? LK_FAINT : i <= level ? (level == 0u ? LK_SIGNAL : LK_INK) : LK_FAINT;
        cv_rect((int32_t)i * 5, 0, 3, 8, c);
    }
    cv_blit(LK_X + LK_W - 20u, LK_HEAD_Y);
}

/* a knob's cell (k 0..3, two by two): its number and name small, its value, a hairline as long as it is turned
 * (bar 0..256; -1: no line, a setting of a few choices). hot: the value in the signal colour */
static void lk_cell(uint32_t k, const char *name, const char *value, int32_t bar, uint8_t hot, uint8_t off)
{
    uint32_t w = LK_CELL_W - 6u;
    char n[2] = {(char)('1' + k), 0};
    cv_begin(w, LK_CELL_H, LK_BG);
    int32_t x = cv_text(0, 0, &LK_TINY, n, LK_DIM, LK_BG) + 5;
    cv_text(x, 0, &LK_TINY, name, off ? LK_DIM : LK_INK, LK_BG);
    const felucca_font_t *f = text_w(&LK_BODY, value) <= (int32_t)w ? &LK_BODY : &LK_TINY;
    cv_text(0, f == &LK_BODY ? 9 : 12, f, value, hot ? LK_SIGNAL : off ? LK_DIM : LK_INK, LK_BG);
    if (bar >= 0) {
        int32_t len = bar * (int32_t)w / 256;
        cv_rect(0, LK_CELL_H - 2, (int32_t)w, 1, LK_FAINT);
        cv_rect(0, LK_CELL_H - 2, len, 1, hot ? LK_SIGNAL : LK_DIM);
        cv_rect(len > 0 ? len - 1 : 0, LK_CELL_H - 4, 1, 3, hot ? LK_SIGNAL : LK_INK);
    }
    cv_blit(LK_X + (k & 1u) * LK_CELL_W, LK_CELL_Y + (k >> 1) * (LK_CELL_H + 2u));
}

/* the line at the bottom: a hint (dim) or what just happened (white, or the signal colour) */
static void lk_footer(const char *text, uint16_t colour)
{
    cv_begin(LK_W, LK_TINY.h, LK_BG);
    cv_rect(0, (int32_t)LK_TINY.h / 2 - 1, 3, 3, colour == LK_DIM ? LK_FAINT : colour);
    cv_text(8, 0, &LK_TINY, text, colour, LK_BG);
    cv_blit(LK_X, LK_FOOT_Y);
}

/* the picture: a canvas the size of the middle, the dot grid on it (lk_pic_begin), then onto the screen */
static void lk_pic_begin(void)
{
    cv_begin(LK_W, LK_PIC_H, LK_BG);
    for (int32_t y = LK_DOT_STEP / 2; y < (int32_t)LK_PIC_H; y += LK_DOT_STEP)
        for (int32_t x = 0; x < (int32_t)LK_W; x += LK_DOT_STEP) cv_pset(x, y, LK_DOT);
}
static void lk_pic_end(void) { cv_blit(LK_X, LK_PIC_Y); }

/* small things to draw with */
static void lk_mark(int32_t x, int32_t y, uint16_t c)   /* a register mark: a small cross */
{
    cv_rect(x - 3, y, 7, 1, c);
    cv_rect(x, y - 3, 1, 7, c);
}
static void lk_label(int32_t x, int32_t y, const char *text, uint16_t c) { cv_text(x, y, &LK_TINY, text, c, LK_BG); }
static void lk_label_right(int32_t x, int32_t y, const char *text, uint16_t c)
{
    cv_text(x - text_w(&LK_TINY, text), y, &LK_TINY, text, c, LK_BG);
}
static void lk_hline_dotted(int32_t x0, int32_t x1, int32_t y, uint16_t c)
{
    for (int32_t x = x0; x <= x1; x += 2) cv_pset(x, y, c);
}
