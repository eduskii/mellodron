/* SPDX-License-Identifier: GPL-3.0-only */
/* Shared 240x240 RGB565 layout. The moving strip reuses the stage canvas. */
static const uint16_t UI_PALETTE[][7] = {
    {RGB(22,22,22), RGB(65,43,29), RGB(238,233,218), RGB(207,187,164),
     RGB(229,109,58), RGB(146,96,57), RGB(39,39,37)},
    {RGB(242,239,228), RGB(179,170,151), RGB(41,41,37), RGB(86,75,65),
     RGB(148,59,50), RGB(148,59,50), RGB(39,39,37)},

};
#define C_BODY UI_PALETTE[PV(P_THEME)][0]
#define C_BODY2 UI_PALETTE[PV(P_THEME)][1]
#define C_INK UI_PALETTE[PV(P_THEME)][2]
#define C_INK2 UI_PALETTE[PV(P_THEME)][3]
#define C_LAMP UI_PALETTE[PV(P_THEME)][4]
#define C_OXIDE2 UI_PALETTE[PV(P_THEME)][5]
#define C_FRAME UI_PALETTE[PV(P_THEME)][6]
#define C_LAMPT C_LAMP
#define C_ALU RGB(186,188,190)
#define C_KNOB RGB(26,26,28)
#define C_SKIRT RGB(150,152,156)
#define C_OXIDE RGB(146,96,57)
#define C_RED C_LAMP
#define C_GREEN RGB(81,166,102)
#define STAGE_Y 24
#define STAGE_H 124                             /* (the pages are drawn for 108, centred in it) */
#define TAPES_Y 148
#define PLATE_Y 180
#if BOARD_SMK37
#define UI_NKEY 37u                             /* the keyboard strip: the SMK's 37 keys (C3 .. C6 at OCTAVE 0) */
#define UI_K0 5u                                /* (keybed 5 is the FM-1's first key, F3) */
#define UI_NWHITE 22
#define UI_BX 3                                 /* a black key: its offset and width */
#define UI_BW 7
#else
#define UI_NKEY 27u
#define UI_K0 0u
#define UI_NWHITE 16
#define UI_BX 5
#define UI_BW 10
#endif

/* ---- drawing on the canvas, with the background known (text blended onto it, not onto black) */
static int32_t tx(int32_t x, int32_t y, const mel_font_t *f, const char *s, uint16_t fg)   /* (mel_fonts.h) */
{
    uint32_t bpr = (f->w + 7u) / 8u, gx, gy;
    for (; *s; s++, x += f->w) {
        uint32_t ch = (uint8_t)*s;
        const uint8_t *gd;
        if (ch >= 'a' && ch <= 'z' && f->last < 'a') ch -= 32u;   /* (the big ones have no lower case) */
        if (ch < f->first || ch > f->last) ch = '?';
        gd = f->data + (ch - f->first) * bpr * f->h;
        for (gy = 0; gy < f->h; gy++)
            for (gx = 0; gx < f->w; gx++)
                if (gd[gy * bpr + gx / 8u] >> (7u - gx % 8u) & 1u)
                    cv_pset(x + (int32_t)gx, y + (int32_t)gy, fg);
    }
    return x;
}
static int32_t tw(const mel_font_t *f, const char *s)
{
    int32_t n = 0;
    while (s[n]) n++;
    return n * f->w;
}
static void tx_c(int32_t cx, int32_t y, const mel_font_t *f, const char *s, uint16_t fg)
{
    tx(cx - tw(f, s) / 2, y, f, s, fg);
}
static uint32_t isqrt(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; }
        else r >>= 1;
        b >>= 2;
    }
    return r;
}
static void ellipse(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint16_t c)
{
    int32_t dy;
    if (rx <= 0 || ry <= 0) return;
    for (dy = -ry; dy <= ry; dy++) {
        int32_t dx = rx * (int32_t)isqrt((uint32_t)(ry * ry - dy * dy)) / ry;
        cv_rect(cx - dx, cy + dy, 2 * dx + 1, 1, c);
    }
}
static void disc(int32_t cx, int32_t cy, int32_t r, uint16_t c) { ellipse(cx, cy, r, r, c); }
static void rrect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    int32_t i;
    if (2 * r > h) r = h / 2;
    if (2 * r > w) r = w / 2;
    cv_rect(x, y + r, w, h - 2 * r, c);
    for (i = 0; i < r; i++) {
        int32_t d = r - (int32_t)isqrt((uint32_t)(r * r - (r - i) * (r - i)));
        cv_rect(x + d, y + i, w - 2 * d, 1, c);
        cv_rect(x + d, y + h - 1 - i, w - 2 * d, 1, c);
    }
}
static void thick(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, uint16_t c)
{
    int32_t i, j;
    for (i = 0; i < w; i++)
        for (j = 0; j < w; j++)
            cv_line(x0 + i - w / 2, y0 + j - w / 2, x1 + i - w / 2, y1 + j - w / 2, c);
}
static int32_t sn(uint32_t ph, int32_t amp) { return (sine(ph) * amp) >> 15; }   /* sine(ph) scaled */
static int32_t cs(uint32_t ph, int32_t amp) { return (sine(ph + 0x40000000u) * amp) >> 15; }
#define MS_PH(ms, hz10) ((uint32_t)(ms) * (uint32_t)((hz10) * 429497u))   /* ms -> phase of hz10 / 10 Hz */
static int32_t pos256(uint32_t pid) { return (PV(pid) - param_info(pid)[0]) * 256 / (param_info(pid)[1] - param_info(pid)[0]); }

/* ---- the instruments, OP-1 style: flat shapes, a few colours, moving with the sound.
 * cx, cy the centre, s the size in 1/256, t milliseconds, lv how much it sounds (0..256) */
#define S(v) ((int32_t)(v) * s >> 8)

static int32_t ui_lv;

static void lamp(int32_t *x, int32_t lim, const char *s, uint16_t c, int on)   /* (only the lamps that are on, and
                                                 * that fit right of lim: the section's name and page stay whole) */
{
    int32_t w = tw(&F16, s) + 6;
    if (!on || *x - w < lim) return;
    *x -= w;
    rrect(*x, 4, w, 16, 4, c);
    tx(*x + 3, 4, &F16, s, RGB(255, 252, 244));
    *x -= 3;
}
static int32_t battery(void)                    /* at the right end (bat_lvl): its left edge */
{
    int32_t x = 217, k;
    if (bat_lvl < 0) return 240;
    cv_rect(x, 7, 16, 10, C_INK);               /* the cell, its tip */
    cv_rect(x + 1, 8, 14, 8, C_BODY);
    cv_rect(x + 16, 10, 2, 4, C_INK);
    if (bat_lvl == 4) {                         /* a USB host powers it: a bolt */
        thick(x + 9, 8, x + 6, 12, 2, C_LAMP);
        thick(x + 6, 12, x + 10, 12, 2, C_LAMP);
        thick(x + 10, 12, x + 7, 16, 2, C_LAMP);
    } else if (bat_lvl > 0 || (fm1_ms >> 9) & 1u)   /* the last bar blinks */
        for (k = 0; k <= bat_lvl; k++)
            cv_rect(x + 2 + k * 3, 9, 2, 6, bat_lvl ? C_INK : C_RED);
    return x;
}
static int transport_panel(void)
{
    return page == PG_PLAY || page == PG_ARP || PG_GROUP[page] == G_LOFI;
}

static int wide_panel(void)
{
    return !preset_menu && (transport_panel() || page == PG_LAYER || (PG_GROUP[page] == G_FX && page != PG_PROFILE) ||
                            PG_GROUP[page] == G_REVERB);
}

static void draw_header(int sounding)
{
    uint32_t g = PG_GROUP[page], k;
    int32_t x, xe;
    static uint32_t a, t0;                      /* the reel: turning while tapes run, and with the hand on it */
    if (sounding && PV(P_ANIMATION)) a += reel_speed * (fm1_ms - t0) * 0x4000u;
    t0 = fm1_ms;
    cv_begin(240, 24, C_BODY);
    if (wide_panel()) {
        char label[20];
        if (preset_active == 255) put(label, "LIVE");
        else put_int(put(label, preset_active < 16 ? "F" : "U"), preset_active % 16 + 1, 0);
        tx(10, 3, &F16, pend_what ? pend_what : t_msg ? msg : label, C_INK);
        if (!pend_what && !t_msg) {
            tx(64, 3, &F16, stop_pressed ? "TAPE STOP" : stop_speed < STOP_UNITY ? "RESTART" :
               set.half ? "HALF SPEED" : "FULL SPEED", C_INK2);
            if (hold) tx(164, 3, &F16, "HOLD", C_LAMP);
        }
        battery();
        cv_rect(10, 22, 220, 1, C_OXIDE2);
        cv_blit(0, 0);
        return;
    }
    disc(12, 12, 9, C_SKIRT);                   /* the reel */
    disc(12, 12, 3, C_BODY);
    for (k = 0; k < 3u; k++) {
        uint32_t ph = a + k * 0x55555555u;
        disc(12 + sn(ph, 5), 12 + cs(ph, 5), 2, C_INK);
    }
    x = battery() - 4;
    if (pend_what) {                            /* a button held: what holding it does, and a bar till it does */
        uint32_t e = fm1_ms - pend_t0;
        int32_t w = x - 26;
        if (26 + tw(&F16, pend_what) <= x) tx(26, 1, &F16, pend_what, C_INK2);
        else tx(26, 3, &F16, pend_what, C_INK2);
        cv_rect(26, 19, w, 2, C_BODY2);
        cv_rect(26, 19, (int32_t)(e > pend_len ? pend_len : e) * w / (int32_t)pend_len, 2, C_LAMP);
    } else if (t_msg) {                                /* beside the section's name; too long: in its place */
        int32_t w = tw(&F16, msg);
        if (26 + tw(&F16, G_NAME[g]) + 8 + w <= x)
            tx(tx(26, 2, &F16, G_NAME[g], C_INK) + 8, 2, &F16, msg, C_RED);
        else if (26 + w <= x)
            tx(26, 2, &F16, msg, C_RED);
        else
            tx(26, 4, &F16, msg, C_RED);
    } else {
        xe = tx(26, 2, &F16, G_NAME[g], C_INK);
        if (G_COUNT[g] > 1u) {                  /* the page, and where it is among the section's */
            xe = tx(xe + 8, 5, &F16, PG_NAME[page], C_INK2) + 5;
            for (k = 0; k < G_COUNT[g]; k++)
                disc(xe + (int32_t)k * 7, 12, 2, G_FIRST[g] + k == page ? C_LAMP : C_BODY2);
            xe += (int32_t)G_COUNT[g] * 7;
        }
        xe += 4;
        lamp(&x, xe, "REC", C_RED, seq_rec);
        lamp(&x, xe, "SEQ", C_GREEN, seq_play);
        lamp(&x, xe, "ARP", C_LAMP, arp_on);
        lamp(&x, xe, "HOLD", C_LAMP, hold);
        lamp(&x, xe, "HALF", C_LAMP, set.half);
        lamp(&x, xe, "LOFI", C_INK, !by_lofi);
    }
    cv_rect(0, 23, 240, 1, C_BODY2);
    cv_blit(0, 0);
}

/* ---- the stages */
static uint32_t motion_phase;
static void transport_reel(int32_t x, int32_t y, uint32_t phase)
{
    disc(x, y, 39, RGB(146,142,132));
    disc(x, y, 35, RGB(203,197,180));
    for (uint32_t k = 0; k < 3u; k++) {
        uint32_t p = phase + k * 0x55555555u;
        disc(x + sn(p, 23), y + cs(p, 23), 9, C_FRAME);
    }
    disc(x, y, 10, RGB(87,83,75));
    disc(x, y, 4, C_ALU);
}

#include "mel_logo.h"

static void wordmark(int32_t x, int32_t y, uint16_t ink)
{
    enum { stride = (MEL_LOGO_W + 7) / 8 };
    for (uint32_t row = 0; row < MEL_LOGO_H; row++)
        for (uint32_t col = 0; col < MEL_LOGO_W; col++)
            if (MEL_LOGO[row * stride + col / 8u] & (128u >> (col % 8u)))
                cv_pset(x + (int32_t)col, y + (int32_t)row, ink);
}

static uint32_t welcome_start, welcome_last, welcome_phase;
static uint8_t welcome_done, welcome_drawn;

static void welcome_reels(int32_t x, int32_t y)
{
    cv_rect(x, y, 216, 92, C_FRAME);
    cv_rect(x + 53, y + 76, 110, 2, RGB(146,96,57));
    transport_reel(x + 53, y + 46, welcome_phase);
    transport_reel(x + 163, y + 46, welcome_phase + 0x36000000u);
}

static void welcome_screws(int32_t y)
{
    disc(9, y, 3, RGB(179,170,151));
    disc(230, y, 3, RGB(179,170,151));
    cv_rect(7, y, 4, 1, RGB(41,41,37));
    cv_rect(228, y, 4, 1, RGB(41,41,37));
}

static int welcome_tick(void)
{
    if (welcome_done) return 0;
    uint32_t age = fm1_ms - welcome_start;
    if (age >= 1200u || ui_lv || fm1_in.notes || fm1_in.buttons ||
        page != PG_PLAY || preset_menu) {
        welcome_done = 1;
        redraw |= 15u;
        return 0;
    }
    if (!welcome_drawn) {
        uint16_t ivory = RGB(242,239,228), ink = RGB(41,41,37);
        welcome_drawn = 1;
        welcome_last = fm1_ms;
        cv_begin(240, 120, ivory);
        welcome_screws(9);
        welcome_reels(12, 19);
        cv_blit(0, 0);
        cv_begin(240, 120, ivory);
        wordmark((240 - MEL_LOGO_W) / 2, 8, ink);
        cv_rect(53, 42, 134, 1, RGB(179,170,151));
        tx_c(120, 47, &F16, "TAPE & GRANULAR", ink);
        tx_c(120, 63, &F16, "INSTRUMENT", ink);
        disc(120, 93, 5, RGB(148,59,50));
        tx_c(120, 102, &F16, "v" APP_VER, ink);
        welcome_screws(110);
        cv_blit(0, 120);
    } else if (PV(P_ANIMATION) && fm1_ms - welcome_last >= 100u) {
        welcome_phase += (fm1_ms - welcome_last) * (age + 80u) * 2048u;
        welcome_last = fm1_ms;
        cv_begin(216, 92, C_FRAME);
        welcome_reels(0, 0);
        cv_blit(12, 19);
    }
    return 1;
}

static void motion_strip(int32_t x, int32_t y)
{
    cv_rect(x, y, 220, 90, C_FRAME);
    cv_rect(x + 55, y + 73, 110, 2, RGB(146,96,57));
    transport_reel(x + 55, y + 45, 0u - motion_phase);
    transport_reel(x + 165, y + 45, 0x36000000u - motion_phase);
    cv_rect(x + 104, y + 71, 12, 5, C_SKIRT);
}

static void draw_motion_tick(void)
{
    static uint32_t last;
    uint32_t elapsed = fm1_ms - last;
    if (elapsed < 100u) return;
    last = fm1_ms;
    if (!PV(P_ANIMATION) || !transport_panel() || preset_menu || !reel_speed) return;
    motion_phase += reel_speed * (elapsed > 100u ? 100u : elapsed) * 0x4000u;
    if (redraw & 2u) return;
    cv_prepare(220, 90); /* motion_strip fills this entire canvas */
    motion_strip(0, 0);
    cv_blit(10, 84);
}

#include "mel_effect_art.h"

static uint32_t effect_art_key;

static uint32_t effect_art_id(int delay, uint32_t mode)
{
    static const uint8_t delay_ids[] = {0, 1, 4, 2, 3};
    return delay ? delay_ids[mode] : mode ? mode + 4u : 0u;
}

/* Reuse the unused end of the synchronized stage canvas for decompression. */
static const uint8_t *effect_decode(const uint8_t *src, uint32_t bytes)
{
    _Static_assert(CV_MAX * sizeof(uint16_t) >= 240u * 90u * sizeof(uint16_t) + 96u * 64u / 4u,
                   "effect scratch exceeds canvas");
    uint8_t *data = (uint8_t *)(cv_px + 240u * 90u);
    uint32_t n = 0;
    while (n < bytes) {
        uint32_t token = *src++, len = (token & 127u) + 1u;
        if (token & 128u) {
            uint32_t distance = 1u + *src++;
            for (len += 2u; len; len--, n++)
                data[n] = data[n - distance];
        } else {
            while (len--) data[n++] = *src++;
        }
    }
    return data;
}

static void effect_title(uint32_t id, const char *name)
{
    if (!PV(P_THEME) || !id) {
        tx(10, 3, &F20, name, C_INK);
        return;
    }
    uint32_t w = FX_ART[id - 1u].title_width, stride = (w + 7u) / 8u;
    const uint8_t *glyphs = effect_decode(FX_ART[id - 1u].title, stride * FX_TITLE_H);
    for (uint32_t y = 0; y < FX_TITLE_H; y++)
        for (uint32_t x = 0; x < w; x++)
            if (glyphs[y * stride + (x >> 3)] & (128u >> (x & 7u)))
                cv_pset(10 + (int32_t)x, 3 + (int32_t)y, C_INK);
}

static void effect_art(uint32_t id)
{
    if (!id) {
        cv_rect(98, 43, 44, 2, C_BODY2);
        return;
    }
    uint32_t w = FX_ART[id - 1u].width;
    uint16_t palette[] = {C_BODY, C_INK, PV(P_THEME) ? C_BODY2 : RGB(167,123,86), C_LAMP};
    if (id == 8u)
        palette[3] = PV(P_THEME) ? RGB(205,197,178) : RGB(111,105,95);
    uint32_t depth = FX_ART[id - 1u].depth, stride = w * depth / 8u;
    const uint8_t *pixels = effect_decode(FX_ART[id - 1u].art, stride * 64u);
    int32_t width = (int32_t)w * 5 / 4;
    for (int32_t y = 0; y < 80; y++) {
        const uint8_t *row = pixels + y * 4 / 5 * stride;
        for (int32_t x = 0; x < width; x++) {
            uint32_t col = (uint32_t)(x * 4 / 5);
            uint32_t bit = col * depth;
            uint32_t shade = (row[bit >> 3] >> (8u - depth - (bit & 7u))) & ((1u << depth) - 1u);
            if (shade) cv_pset((240 - width) / 2 + x, y + 5, palette[shade]);
        }
    }
}

static void stage_play(void)
{
    if (PV(P_THEME)) wordmark((240 - MEL_LOGO_W) / 2, 0, C_INK);
    else tx_c(120, 1, &F20, "mellodron", C_INK);
    for (uint32_t bank = 0; bank < MEL_NSETS; bank++) {
        int32_t x = 44 + (int32_t)bank * 76;
        int active = PV(P_SOUND) == (int32_t)bank, layer = PV(P_BSND) == (int32_t)bank + 1;
        rrect(x - 34, 29, 68, 24, 3, active ? C_INK : C_BODY2);
        tx_c(x, 30, &F16, MEL_SET_NAME[bank], active ? C_BODY : C_INK);
        if (layer) cv_rect(x - 34, 50, 68, 3, C_LAMP);
    }
}

static const char *fx_label(int enabled, int bypass, int frozen, uint8_t wet)
{
    if (!enabled) return "OFF";
    if (bypass) return wet > 1 ? "TAIL" : "BYP";
    return frozen ? "FRZ" : "ON";
}
static void wide_footer(void)
{
    cv_begin(240, 22, C_BODY);
    if (page == PG_PLAY) {
        tx(3, 2, &F16, "LO-FI", C_INK);
        tx(48, 2, &F16, by_lofi ? "BYP" : "ON", C_LAMP);
        tx(75, 2, &F16, N_DELAY[PV(P_DMODE)], C_INK);
        tx(133, 2, &F16, fx_label(PV(P_DMODE), by_delay, delay_state.frozen, visual_delay), C_LAMP);
        tx(168, 2, &F16, N_REVERB[PV(P_RMODE)], C_INK);
        tx(208, 2, &F16, fx_label(PV(P_RMODE), by_reverb, rev.frozen, visual_room), C_LAMP);
    } else if (PG_GROUP[page] == G_LOFI) {
        tx(10, 2, &F16, by_lofi ? "LO-FI OUT" : "LO-FI ON", C_LAMP);
        tx_c(195, 2, &F16, set.half ? "0.5x" : "1.0x", C_INK);
    } else if (page != PG_ARP) {
        int d = PG_GROUP[page] == G_FX;
        tx_c(120, 2, &F16, d ? fx_label(PV(P_DMODE), by_delay, delay_state.frozen, visual_delay) :
             fx_label(PV(P_RMODE), by_reverb, rev.frozen, visual_room), C_LAMP);
    }
    cv_blit(0, 174);
}
static void wide_status_tick(void)
{
    static uint32_t last, prev;
    if (!wide_panel() || (transport_panel() && page != PG_PLAY) || page == PG_LAYER || fm1_ms - last < 83u || (redraw & 2u)) return;
    uint32_t state = !!delay_state.frozen | (!!rev.frozen << 1) |
                     ((visual_delay > 1) << 2) | ((visual_room > 1) << 3);
    last = fm1_ms;
    if (prev != state) wide_footer();
    prev = state;
}

static void stage_motor(void)
{
    tx_c(120, 9, &F20, N_THEME[PV(P_THEME)], C_INK);
    tx_c(120, 44, &F16, "OCT- HOLD / TAPE STOP", C_LAMPT);
    tx_c(120, 75, &F16, "RELEASE TO RESTART", C_INK2);
}

#include "mel_instruments.h"

static uint8_t layer_last_sound;
static uint8_t layer_art_valid;
static uint32_t layer_art_key;
static int32_t layer_mix_drawn = -1;

static void instrument_art(uint32_t bank, int32_t x, int active)
{
    static const uint16_t wood[2][3] = {
        {RGB(164,153,128), RGB(185,120,70), RGB(195,168,139)},
        {RGB(179,170,151), RGB(183,130,80), RGB(179,170,151)},
    };
    uint16_t tone = active ? C_INK : C_BODY2;
    uint16_t colors[4] = {C_BODY, tone, active ? wood[PV(P_THEME)][bank] : C_OXIDE,
                          active ? (bank == 1 ? RGB(148,76,44) : C_LAMP) : C_BODY2};
    const uint8_t *runs = INSTRUMENT_ART[bank];
    for (int32_t row = 0; row < INSTRUMENT_H; row++) {
        for (int32_t col = 0; col < INSTRUMENT_W;) {
            uint32_t run = *runs++, count = (run & 63u) + 1u, color = run >> 6;
            if (color) cv_rect(x + col, 51 + row, (int32_t)count, 1, colors[color]);
            col += (int32_t)count;
        }
    }
    uint32_t width = INSTRUMENT_LABEL[bank].width;
    uint32_t stride = (width + 7u) / 8u;
    const uint8_t *label = INSTRUMENT_LABEL[bank].data;
    for (uint32_t row = 0; row < INSTRUMENT_LABEL_H; row++)
        for (uint32_t col = 0; col < width; col++)
            if (label[row * stride + col / 8u] & (128u >> (col % 8u)))
                cv_pset(x + (INSTRUMENT_W - (int32_t)width) / 2 + (int32_t)col, 39 + (int32_t)row, tone);
}

static void stage_layer(void)
{
    uint32_t layer = (uint32_t)PV(P_BSND), main = (uint32_t)PV(P_SOUND);
    if (layer) layer_last_sound = (uint8_t)layer;
    uint32_t key = main | (layer << 2) | ((uint32_t)PV(P_THEME) << 4);
    int new_art = !layer_art_valid || key != layer_art_key;
    if (new_art) {
        cv_begin(240, 124, C_BODY);
        tx(10, 1, &F20, "LAYER", C_INK);
        tx(204, 3, &F16, layer ? "ON" : "OFF", layer ? C_LAMP : C_INK2);
        cv_rect(10, 20, 220, 1, C_OXIDE2);
        tx_c(59, 22, &F16, "PRIMARY", C_INK2);
        tx_c(181, 22, &F16, "SECONDARY", C_INK2);
        rrect(10, 37, 98, 87, 5, C_INK2);
        rrect(11, 38, 96, 85, 4, C_BODY);
        rrect(132, 37, 98, 87, 5, layer ? C_LAMP : C_BODY2);
        rrect(133, 38, 96, 85, 4, C_BODY);
        instrument_art(main, 19, 1);
        uint16_t plus = layer ? C_LAMP : C_INK2;
        disc(120, 82, 10, plus);
        disc(120, 82, 9, C_BODY);
        cv_rect(116, 81, 9, 2, plus);
        cv_rect(119, 78, 2, 9, plus);
        if (layer_last_sound) instrument_art(layer_last_sound - 1u, 141, layer != 0);
        else tx_c(181, 71, &F16, "OFF", C_INK2);
        cv_blit(0, 24);
        layer_art_valid = 1;
        layer_art_key = key;
    }
    int32_t mix = PV(P_BMIX);
    if (new_art || mix != layer_mix_drawn) {
        cv_begin(240, 48, C_BODY);
        tx_c(120, 8, &F16, "LAYER MIX", C_INK2);
        rrect(24, 31, 192, 7, 3, C_BODY2);
        int32_t at = 24 + 191 * mix / 100;
        if (layer) cv_rect(25, 32, at > 25 ? at - 25 : 0, 5, C_INK);
        rrect(at - 2, 27, 5, 15, 2, layer ? C_LAMP : C_INK2);
        cv_blit(0, 148);
        layer_mix_drawn = mix;
    }
}

static void stage_tape(void)
{
    tx(10, 7, &F20, "TAPE MOTION", C_INK);
    tx(10, 35, &F16, reel_speed ? "PLAYING" : "STOPPED", C_INK2);
    tx(204, 9, &F16, "1/2", C_LAMP);
}

static void stage_wear(void)                    /* WEAR: a phrase of wave, the master and the worn copy */
{
    static const char *const GEN[5] = {"MASTER TAPE", "2ND GENERATION", "3RD GENERATION", "4TH GENERATION",
                                       "COPY OF A COPY"};
    int32_t raw[224], x, py = 0, acc = 0, w = 1 + PV(P_AGE) / 9, hold_n = 1 + PV(P_CRUSH) / 8;
    int32_t q = 1 << (PV(P_CRUSH) / 25), yv = 0, age = PV(P_AGE);
    uint32_t t = ui_lv ? fm1_ms : 0u;
    for (x = 0; x < 224; x++) {
        uint32_t ph = (uint32_t)x * 0x03400000u + t * 0x00200000u
                    + (uint32_t)(sn((uint32_t)x * 0x00C00000u + t * 0x00080000u, PV(P_DRIFT) / 3) << 24);   /* DRIFT */
        int32_t v = sn(ph, 20) + sn(ph * 3u + 0x1000000u, 7), gap = ((uint32_t)(x / 16) * 2654435761u + t / 120u * 40503u) >> 25;
        cv_pset(8 + x, (44 - sn((uint32_t)x * 0x03400000u + t * 0x00200000u, 20) - sn(((uint32_t)x * 0x03400000u + t * 0x00200000u) * 3u + 0x1000000u, 7)) / 2, C_BODY2);
        if ((int32_t)gap < PV(P_DROP) * 128 / 200)   /* DROPOUT */
            v /= 5;
        raw[x] = v;
    }
    for (x = 0; x < 224; x++) {                 /* AGE: the edges go soft; CRUSH: held and stepped */
        int32_t y;
        acc += raw[x] - (x >= w ? raw[x - w] : 0);
        if (x % hold_n == 0) yv = acc / (x + 1 < w ? x + 1 : w) / q * q;
        y = (44 - yv) / 2;
        if (x) thick(8 + x - 1, py, 8 + x, y, 2, C_OXIDE2);
        py = y;
    }
    tx(204, 45, &F16, "2/2", C_LAMP);
    tx_c(120, 43, &F16, GEN[age == 0 ? 0 : age < 30 ? 1 : age < 60 ? 2 : age < 85 ? 3 : 4], C_INK2);
}

static void stage_setup(void)                   /* SETUP: the settings, the one you touch marked */
{
    static const char *const NAME[4] = {"LENGTH", "SCREEN", "COLOUR", "VELOCITY"};
    int32_t k;
    char s[8];
    for (k = 0; k < (BOARD_SMK37 ? 4 : 3); k++) {   /* (VELOCITY: the SMK-37's keys) */
        int32_t y = 2 + k * 22;
        if ((uint32_t)k == touched) rrect(2, y + 4, 6, 8, 3, C_LAMP);
        tx(12, y, &F16, NAME[k], C_INK2);
        if (k == 3) put(put_int(s, PV(P_VEL), 0), "%");
        tx(84, y, &F16, k == 3 ? s : k == 2 ? N_COLOR[PV(P_COLOR)] : k ? ("--")
                                : PV(P_LEN) ? "8 SECONDS" : "AS HELD", C_INK);
    }
    rrect(160, 47, 20, 14, 3, C_LAMP);          /* (the colour: its lamp and what runs) */
    rrect(184, 47, 20, 14, 3, C_OXIDE2);
}

static void stage_sounds(void)                  /* SOUNDS: every sound's PLAY, the one playing lit */
{
    static const char *const HEAD[NPLAY] = {"TONE", "PITCH", "ATK", "REL"};
    uint32_t k, i, own = (uint32_t)PV(P_PMODE), snd = (uint32_t)PV(P_SOUND);
    char s[12];
    tx(8, 0, &F16, own ? "PLAY OWN" : "PLAY SHARED", C_INK);
    for (i = 0; i < NPLAY; i++)
        tx_c(100 + (int32_t)i * 41, 16, &F16, HEAD[i], C_INK2);
    for (k = 0; k < MEL_NSETS; k++) {
        int32_t y = 31 + (int32_t)k * 15;
        uint16_t c = k == snd ? C_INK : own ? C_INK2 : C_BODY2;
        if (k == snd) rrect(2, y + 4, 6, 8, 3, C_LAMP);
        s[0] = (char)('A' + k); s[1] = ' '; put(s + 2, MEL_SET_NAME[k]);
        tx(12, y, &F16, s, c);
        for (i = 0; i < NPLAY; i++) {           /* (the one playing: the knobs as they are) */
            int32_t v = k == snd || !own ? PV(P_TONE + i) : set.play[k][i];
            put_int(s, v, i == 1u);
            tx_c(100 + (int32_t)i * 41, y, &F16, s, c);
        }
    }
}

static uint32_t arp_drawn;

static uint32_t arp_status(void)
{
    return ((uint32_t)arp_on << 16) | ((uint32_t)arp_n << 8) | arp_pos_shown;
}

static void stage_arp(void)                     /* ARP: the mode, the arpeggio (the note sounding lit) */
{
    uint32_t i, n = arp_n, lo = 127;
    arp_drawn = arp_status();
    tx_c(120, 4, &F16, ARP_MODE[PV(P_AMODE)], arp_on ? C_INK : C_INK2);
    if (!n) {
        if (!arp_on) tx_c(120, 35, &F16, "OFF", C_INK2);
        return;
    }
    if (n > 24u) n = 24u;
    for (i = 0; i < n; i++)
        if (arp_list[i] < lo) lo = arp_list[i];
    for (i = 0; i < n; i++) {
        int32_t x = 120 - (int32_t)n * 5 + (int32_t)i * 10, h = 6 + (int32_t)(arp_list[i] - lo) * 2;
        if (h > 30) h = 30;
        rrect(x, 54 - h, 8, h, 2, i == arp_pos_shown ? C_LAMP : C_OXIDE);
    }
}

static void stage_seq(void)                     /* SEQ: the 16 steps, the one playing lit, the cursor under */
{
    uint32_t i, k, len = (uint32_t)PV(P_SLEN);
    char s[40];
    for (i = 0; i < 16u; i++) {
        int32_t x = 4 + (int32_t)(i % 8u) * 29, y = 4 + (int32_t)(i / 8u) * 42;
        int on = i < len, cur = seq_play && i == seq_step, cursor = i == seq_cur;
        rrect(x, y, 27, 38, 4, !on ? C_BODY : cur ? C_LAMP : C_BODY2);
        if (cursor)
            cv_rect(x, y + 36, 27, 2, seq_rec ? C_RED : C_INK);
        for (k = 0; k < 4u; k++) {
            uint32_t nt = set.steps[i][k];
            if (nt) {
                int32_t ny = y + 30 - (int32_t)(((nt + 128u - 36u) % 128u) * 26u / 60u);
                ny = ny < y + 2 ? y + 2 : ny > y + 30 ? y + 30 : ny;
                rrect(x + 3 + (int32_t)k * 6, ny, 5, 5, 2, on ? (cur ? C_BODY : C_OXIDE) : C_BODY2);
            }
        }
        if (on && !(i % 4u))
            cv_rect(x + 12, y - 2, 3, 1, C_INK2);
    }
    put(s, seq_rec ? (seq_play ? "PLAYING  REC" : "STEP REC") : seq_play ? "PLAYING" : "STOPPED");
    tx_c(120, 88, &F16, s, seq_rec ? C_RED : C_INK2);
}

static int32_t lv_drawn;
static uint8_t transport_drawn;
static uint8_t transport_status(void) { return stop_pressed ? 2u : stop_speed < STOP_UNITY; }

static int stage_moves(void)
{
    if (!preset_menu && page == PG_LAYER) return 0;
    if (!preset_menu && transport_panel()) {
        if (transport_drawn != transport_status()) return 1;
        if (page == PG_TAPE) return (reel_speed != 0) != lv_drawn;
        if (page == PG_WEAR) return PV(P_ANIMATION) && ui_lv != lv_drawn;
        return 0;
    }
    return page == PG_PROFILE || (!preset_menu && PG_GROUP[page] != G_FX &&
        PG_GROUP[page] != G_REVERB && PV(P_ANIMATION) && ui_lv != lv_drawn);
}

static void stage_delay(void)
{
    uint32_t g = PG_GROUP[page];
    char count[12], *p = put_int(count, page - G_FIRST[g] + 1, 0);
    put_int(put(p, "/"), G_COUNT[g], 0);
    effect_title(effect_art_id(1, PV(P_DMODE)), N_DELAY[PV(P_DMODE)]);
    const char *section = PG_NAME[page];
    if (PV(P_DMODE) >= DELAY_BBD) {
        if (page == PG_GRAIN) section = "MOD / TONE";
        else if (page == PG_SPACE || page == PG_ECHO) section = "DRIVE / MIX";
    }
    tx_c(120, 33, &F16, section, C_INK2);
    tx(200, 5, &F16, count, C_LAMP);
}

#if !defined(DINGHY_HOST) && !defined(DINGHY_WEB)
static uint32_t audio_load_pct(uint32_t ticks)
{
    uint32_t period = audio_period_ticks;
    return (ticks / period) * 100u + ((ticks % period) * 100u + period / 2u) / period;
}
#endif
static void stage_profile(void)
{
#if !defined(DINGHY_HOST) && !defined(DINGHY_WEB)
    char text[32];
    put(put_int(put(text, "PEAK "), (int32_t)(audio_peak_ticks / FM1_TICKS_PER_US), 0), " us");
    tx(10, 2, &F16, text, C_INK);
    put(put_int(text, (int32_t)(audio_load_pct(audio_peak_ticks)), 0), "%");
    tx(154, 2, &F16, text, C_INK2);
    put(put_int(put(text, "MEAN "), (int32_t)(audio_mean_ticks / FM1_TICKS_PER_US), 0), " us");
    tx(10, 23, &F16, text, C_INK2);
    put(put_int(text, (int32_t)(audio_load_pct(audio_mean_ticks)), 0), "%");
    tx(112, 23, &F16, text, C_INK2);
    put_int(put(text, "T "), (int32_t)(audio_period_ticks / FM1_TICKS_PER_US), 0);
    tx(154, 23, &F16, text, C_INK2);
    tx(154, 44, &F16, "K1 RESET", C_INK2);
    put_int(put(text, "LATE "), (int32_t)audio_late_blocks, 0);
    tx(10, 44, &F16, text, C_INK2);
    put(put_int(put(text, "MAIN "), (int32_t)fm1_stack_used(_ustack_lo, _ustack_top), 0), " B");
    tx(10, 65, &F16, text, C_INK2);
    put(put_int(put(text, "IRQ  "), (int32_t)fm1_stack_used(_sstack_lo, _sstack_top), 0), " B");
    tx(10, 86, &F16, text, C_INK2);
#else
    tx_c(120, 42, &F16, "FM-1 HARDWARE", C_INK);
#endif
}

static void stage_reverb(void)
{
    uint32_t g = PG_GROUP[page];
    char count[12], *p = put_int(count, page - G_FIRST[g] + 1, 0);
    put_int(put(p, "/"), G_COUNT[g], 0);
    effect_title(effect_art_id(0, PV(P_RMODE)), N_REVERB[PV(P_RMODE)]);
    tx_c(120, 33, &F16, PG_NAME[page], C_INK2);
    tx(200, 5, &F16, count, C_LAMP);
}

static void draw_stage(void)
{
    static void (*const STAGE[NPG])(void) = {stage_play, stage_layer, stage_tape, stage_wear, stage_setup, stage_sounds, stage_motor, stage_arp, stage_seq, stage_delay, stage_delay, stage_delay, stage_delay, stage_profile, stage_reverb, stage_reverb, stage_reverb};
    int effects = wide_panel() && !transport_panel() && page != PG_LAYER;
    if (!effects) effect_art_key = 0;
    if (page == PG_LAYER && !preset_menu) {
        stage_layer();
        return;
    }
    layer_art_valid = 0;
    if (wide_panel()) {
        if (transport_drawn != transport_status()) draw_header(0);
        cv_begin(240, 60, C_BODY);
        STAGE[page]();
        cv_blit(0, 24);
        if (effects) {
            int delay = PG_GROUP[page] == G_FX;
            uint32_t id = effect_art_id(delay, delay ? PV(P_DMODE) : PV(P_RMODE));
            uint32_t key = 1u + id + ((uint32_t)PV(P_THEME) << 4);
            if (key != effect_art_key) {
                cv_begin(240, 90, C_BODY);
                effect_art(id);
                cv_blit(0, 84);
                effect_art_key = key;
            }
        } else {
            cv_begin(240, 90, C_BODY);
            motion_strip(10, 0);
            cv_blit(0, 84);
        }
        wide_footer();
        lv_drawn = page == PG_TAPE ? reel_speed != 0 : ui_lv;
        transport_drawn = transport_status();
        return;
    }
    cv_begin(240, STAGE_H, C_BODY);
    cv_oy = (STAGE_H - 108) / 2;
    if (preset_menu) preset_stage();
    else STAGE[page]();
    if (!preset_menu && PG_GROUP[page] == G_LOFI && by_lofi) {   /* this section is out */
        rrect(40, 40, 160, 24, 6, C_INK);
        tx_c(120, 42, &F16, "LOFI OUT", C_BODY);
    }
    cv_oy = 0;
    cv_blit(0, STAGE_Y);
    lv_drawn = ui_lv;
    transport_drawn = transport_status();
}

static void arp_status_tick(void)
{
    if (page != PG_ARP || preset_menu || (redraw & 2u) || arp_drawn == arp_status()) return;
    cv_begin(240, 60, C_BODY);
    stage_arp();
    cv_blit(0, 24);
}

/* ---- the keyboard: the 27 keys (SMK: 37), lit while they sound; with LENGTH 8 S the light drains as the key's tape runs out */
static uint32_t tapes_sig = 1;
static void draw_tapes(uint32_t base, int force)
{
    uint8_t lit[UI_NKEY];                       /* how much of the key is lit, 0..24 */
    uint32_t k, v, sig = 2166136261u;
    int32_t wx[UI_NKEY], nw = 0;
    base -= UI_K0;
    for (k = 0; k < UI_NKEY; k++) {
        uint32_t note = base + k, a = 0, t = note < 128u ? tpos[note] : 0;
        for (v = 0; v < NV; v++)
            if (voice[v].busy && voice[v].note == note && (uint32_t)voice[v].amp > a)
                a = (uint32_t)voice[v].amp;
        lit[k] = (uint8_t)(!a ? 0u : PV(P_LEN) ? 1u + (TAPE_LEN - (t > TAPE_LEN ? TAPE_LEN : t)) * 23u / TAPE_LEN : 24u);
        sig = (sig ^ lit[k]) * 16777619u;
    }
    if (sig == tapes_sig && !force)
        return;
    tapes_sig = sig;
    for (k = 0; k < UI_NKEY; k++)               /* where each key is: the white ones side by side */
        wx[k] = black(base + k) ? nw * 240 / UI_NWHITE : nw++ * 240 / UI_NWHITE;
    cv_begin(240, 32, C_FRAME);
    for (k = 0; k < UI_NKEY; k++)               /* the white keys */
        if (!black(base + k)) {
            int32_t x = wx[k], w = (wx[k] + 240 / UI_NWHITE) - x - 1;
            rrect(x + 1, -4, w, 34, 3, C_BODY);
            cv_rect(x + 1, 2, w, 1, C_BODY2);   /* (the felt's shadow) */
            if (lit[k]) rrect(x + 1, 26 - lit[k] * 28 / 24, w, lit[k] * 28 / 24 + 4, 3, C_LAMP);
        }
    for (k = 0; k < UI_NKEY; k++)               /* the black ones, over them */
        if (black(base + k)) {
            int32_t x = wx[k] - UI_BX;
            cv_rect(x, 0, UI_BW, 19, C_FRAME);
            cv_rect(x + 1, 0, UI_BW - 2, 18, lit[k] ? C_LAMPT : C_KNOB);
            if (lit[k]) cv_rect(x + 1, 18 - lit[k] * 18 / 24, UI_BW - 2, lit[k] * 18 / 24, C_LAMP);
            cv_rect(x + 2, 14, UI_BW - 4, 2, lit[k] ? C_OXIDE2 : RGB(70, 70, 76));   /* (its front edge, caught by light) */
        }
    cv_rect(0, 0, 240, 2, C_FRAME);             /* the felt */
    cv_rect(0, 1, 240, 1, RGB(120, 30, 34));
    cv_blit(0, TAPES_Y);
}

/* ---- the plate: aluminium; for each of the four knobs, its name, its value and where it stands */
static void plate_label(int32_t cx, const char *name)
{
    int32_t count = tw(&F16, name) / 8;
    if (count <= 7) {
        tx_c(cx, 3, &F16, name, C_INK);
        return;
    }
    int32_t x = cx - count * 6 / 2;
    for (; *name; name++, x += 6) {
        uint8_t ch = (uint8_t)*name;
        const uint8_t *glyph = F16.data + (ch - F16.first) * 16u;
        for (uint32_t y = 0; y < 16u; y++)
            for (uint32_t col = 0; col < 6u; col++)
                if (glyph[y] & (128u >> (col * 8u / 6u)))
                    cv_pset(x + (int32_t)col, 3 + (int32_t)y, C_INK);
    }
}
static void plate_val(int32_t cx, int32_t y, const char *v, uint16_t c)   /* in the window from y down (27 px): the
                                                * number big, its unit small on its baseline; smaller if too wide */
{
    tx_c(cx, y + 6, &F16, v, c);
}
static void plate_bar(int32_t cx, int32_t y, uint32_t pid, int32_t p256, uint16_t bg, uint16_t fg)   /* where the
                                       * knob stands, a thin bar (from the middle for a value around 0: PITCH, the EQ) */
{
    int32_t x0 = cx - 24, w = 48, at = p256 * w >> 8, z = 0;
    if (param_info(pid)[0] < 0 && param_info(pid)[1] > 0)
        z = (0 - param_info(pid)[0]) * w / (param_info(pid)[1] - param_info(pid)[0]);
    cv_rect(x0, y, w + 1, 3, bg);
    if (at >= z) cv_rect(x0 + z, y, at - z + 1, 3, fg);
    else cv_rect(x0 + at, y, z - at + 1, 3, fg);
}
static void draw_plate(void)                    /* the aluminium plate: the knobs' names; under them one dark
                                                 * window in four, each a value and where it stands */
{
    uint32_t k;
    if (wide_panel()) {
        cv_begin(240, 44, C_BODY2);
        for (uint32_t k = 0; k < 4; k++) {
            const ctl_t *c = page_control(page, k);
            if (!c->name) continue;
            int32_t x = 30 + (int32_t)k * 60;
            char value[16];
            fmt_val(c, PV(c->pid), value);
            plate_label(x, c->name);
            tx_c(x, 18, &F16, value, C_INK);
            plate_bar(x, 38, c->pid, pos256(c->pid), C_FRAME, C_LAMP);
        }
        cv_blit(0, 196);
        return;
    }
    cv_begin(240, 60, C_BODY2);
    cv_rect(0, 0, 240, 1, C_WHITE);
    rrect(2, 20, 236, 38, 4, C_FRAME);            /* the window */
    for (k = 0; k < 4u; k++) {
        const ctl_t *c = page_control(page, k);
        char v[16];
        int32_t cx = 30 + (int32_t)k * 60;
        int lit = touched == k;
        if (k) cv_rect(cx - 30, 23, 1, 32, RGB(90, 84, 76));   /* the dividers */
        if (!c->name) continue;                 /* (no knob there) */
        fmt_val(c, PV(c->pid), v);
        plate_label(cx, c->name);      /* the name, printed black on the plate */
        if (lit) {                              /* the knob just turned: its quarter lit (round only at the ends) */
            int32_t x0 = k ? cx - 29 : 2, x1 = k < 3u ? cx + 30 : 238;
            rrect(x0, 20, x1 - x0, 38, 4, C_LAMP);
            if (k) cv_rect(x0, 20, 4, 38, C_LAMP);
            if (k < 3u) cv_rect(x1 - 4, 20, 4, 38, C_LAMP);
        }
        plate_val(cx, 21, v, lit && PV(P_THEME) == 0 ? C_FRAME : RGB(238,233,218));
        plate_bar(cx, 51, c->pid, c->pid == P_STEP ? (int32_t)seq_cur * 256 / 15 : pos256(c->pid),
                  lit ? C_FRAME : RGB(84, 78, 72), lit ? RGB(238,233,218) : C_LAMP);
    }
    cv_blit(0, PLATE_Y);
}
