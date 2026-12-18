/* SPDX-License-Identifier: GPL-3.0-only */
/* Original FMEL-1 tape path, tone, limiter and silence gate.
 * Output vibrato, echo, reverb and speaker EQ are omitted in MELLO-DRON 0.1. */
static volatile int32_t f_wow, f_flut, f_sat, f_hiss, f_age, f_drop, f_crush, f_tone;
static volatile int32_t f_by_lofi;
static volatile int32_t f_lofi_amt = 32767;
static int32_t lofi_bp;
#define GATE_LV 16                              /* the silence gate: nothing plays and the output has stayed within */
#define GATE_N (FS * 3u / 10u)                  /* +-GATE_LV (-66 dB) for 0.3 s: exactly 0 from then on (a codec turns
                                                 * a tail's last LSBs or a DC of 2 into noise on the headphones) */
static uint32_t gate_n;                         /* ISR: how long it has been that quiet, frames */
static uint8_t gate_on;
static volatile int32_t fxv_wow, fxv_drop;      /* ISR -> screen: the wow now (1/16 cent), how deep a dropout is (0..32768) */
static volatile int32_t fxv_flut;               /* ISR -> screen: the flutter now (flut_am: +-1200 at 100) */
static int32_t flut_am;                         /* ISR: flutter's level shake now, Q15 around 0 */
/* ---- the motor: wow (slow, wandering) and flutter (fast, rough), the drag of a dropout; per 32 frames, 1/16 cents */
static int32_t drag, drag_t, drop_t = 32768;
static uint32_t drop_left;
static int32_t fx_pitch16(void)
{
    static uint32_t w1, w2, f1, f2;
    static int32_t walk;
    int32_t wow, fl, wd, fd, c;
    uint32_t sp = (uint32_t)(256 + (motor16 + reel16) * 128 / 19200);   /* the motor's speed, Q8: 256 full .. 128 half
                                                 * (and the hand on the reel) */
    w1 += (1869949u >> 8) * sp;                 /* 0.60 Hz (per 32 frames: f * 2^32 * 32 / 44100) */
    w2 += (3521737u >> 8) * sp;                 /* 1.13 Hz */
    f1 += (25555964u >> 8) * sp;                /* 8.2 Hz */
    f2 += (40203895u >> 8) * sp;                /* 12.9 Hz */
    walk += (int32_t)rnd() >> 22;
    walk -= walk >> 7;
    wow = sine(w1) + (sine(w2) >> 1) + (walk > 16000 ? 16000 : walk < -16000 ? -16000 : walk);
    fl = sine(f1) + (sine(f2) >> 1) + ((int32_t)rnd() >> 19);
    {
        int32_t fv = f_flut + f_age * 2 / 5;    /* (AGE: the copying deck's flutter too) */
        fv = fv > 100 ? 100 : fv;
        wd = f_wow * f_wow * 1280 / 10000;      /* squared: gentle low on the knob, wild at the top */
        fd = fv * (fv + 60) * 405 / 16000;      /* nearly straight: heard from the first quarter */
        flut_am = ((fl >> 6) * fv) >> 6;        /* up to +-6 % of the level at 100 */
        fxv_flut = flut_am;
    }
    c = ((wow >> 6) * wd) >> 9;
    fxv_wow = c;
    c += ((fl >> 6) * fd) >> 9;
    drag += (drag_t - drag) >> 3;
    return ((c + drag) * (32767 - lofi_bp)) >> 15;   /* (LOFI bypassed: a steady motor) */
}

/* ---- per block: dropouts now and then (DROPOUT), a dip of 30..200 ms; past half way the motor drags with it */
static void fx_block(void)
{
    static uint8_t flicks;
    int32_t d = f_drop;
    if (flicks != p_flick) {                    /* a flick of the reel: the tape catches, ~60 ms (as a dropout) */
        flicks = p_flick;
        drop_left = 10u;
        drop_t = 13000;
        drag_t = p_flick_dir * 900;
    } else if (drop_left) {
        if (!--drop_left) { drop_t = 32768; drag_t = 0; }
    } else if (d && (rnd() >> 16) < (uint32_t)(d * d / 5)) {
        drop_left = 5u + (rnd() >> 27);
        drop_t = 32768 - (int32_t)((rnd() >> 17) * (uint32_t)(40 + d / 2) / 100u);
        if (d > 50 && (rnd() >> 30) == 0u)
            drag_t = -(int32_t)(400u + (rnd() >> 22) * (uint32_t)d / 100u);
    }
}

static int32_t drive_clip(int32_t u)            /* DRIVE's soft clipper, |u| up to 8 x full scale */
{
    uint32_t a = (uint32_t)(u < 0 ? -u : u), i, f;
    int32_t y;
    if (a >= 262143u)
        y = 32767;
    else {
        i = a >> 10;
        f = a & 1023u;
        y = (int32_t)MEL_CLIP[i] + ((((int32_t)MEL_CLIP[i + 1u] - (int32_t)MEL_CLIP[i]) * (int32_t)f) >> 10);
    }
    return u < 0 ? -y : y;
}

static int32_t tz_on = -1;
static inline int32_t tz(int32_t m, uint32_t sh) { return (m + ((m >> 31) & ((1 << sh) - 1) & tz_on)) >> sh; }

#if BOARD_SMK37
static uint32_t exp2_neg(uint32_t x)
{
    uint32_t i = x >> 16, u = 32768u - ((x & 0xFFFFu) >> 1), p = 2579u;
    p = ((p * u) >> 15) + 7409u;
    p = ((p * u) >> 15) + 22780u;
    p = ((p * u) >> 15) + 32768u;
    return i < 15u ? p >> (i + 1u) : 0u;
}
#endif

/* ---- the chain, per frame: mix (mono, the voices) -> out (stereo) */
static void fx_run(const int32_t *mix, int32_t *out, uint32_t n, int32_t act)
{
    static int32_t lg, lg2, hg, hg2, lp1, lp2, hiss, hiss2, drop_g = 32768, held, lc, am, dc_x, dc_y, dlp, d1, d2;
    static uint32_t rnd2 = 0x9E3779B9u;
    int32_t age = f_age, kg = MEL_GENLP[age] >> 1, kh = MEL_GENHP[age] >> 1, kt = f_tone >> 1, rl = reel16;
    int32_t rg = 32768 + (rl < 0 ? rl * 2 : 0);   /* the reel held back: the tape quieter (to -2 dB) .. */
    kt = (kt * (32768 + rl * 4)) >> 15;         /* .. and darker; pushed on, a little brighter */
    kt = kt > 16000 ? 16000 : kt < 200 ? 200 : kt;
    int32_t sv_ = f_sat + age / 4 > 100 ? 100 : f_sat + age / 4, hv = f_hiss;   /* (AGE: no hiss) */
    int32_t dg = MEL_DRV[sv_], dmk = MEL_DRVMK[sv_], dlk = MEL_DRVLP[sv_] >> 1, dbias = sv_ * 49;   /* DRIVE */
    int32_t hl = (hv * hv * 13 / 100 * (8192 + act * 3 / 4)) >> 15;
    int32_t blt = f_by_lofi ? 32767 : 32767 - f_lofi_amt, bl = lofi_bp;
    int32_t amt = flut_am, agl = 4096 + age * 14;   /* (AGE: the level the narrowing takes, given back) */
    int32_t crush = f_crush, hold_n = 1 + crush * 7 / 100, mask = ~((1 << (crush * 9 / 100)) - 1);
    uint32_t i;
    tz_on = MEL_ZONE[MEL_SET_Z0[p_sound % MEL_NSETS]].kind == 3u && !p_layer && f_by_lofi ? 0 : -1;
    for (i = 0; i < n; i++) {
        int32_t x = mix[i], y, dry = 0, wetl = 32767 - bl;
        x = x > 65535 ? 65535 : x < -65535 ? -65535 : x;
        bl += (blt - bl) >> 8;                  /* the bypasses, ramped (~6 ms) */
        /* the tape (LOFI) */
        if (bl) {                               /* its dry: the M400's TONE alone */
            d1 += tz((x - d1) * kt, 14u);
            d2 += tz((d1 - d2) * kt, 14u);
            dry = d2;
        }
        if (bl >= 32640 && blt)
            y = dry;
        else {
            lg += tz((x - lg) * kg, 14u);        /* AGE: two poles down from the top, two up from the bottom */
            lg2 += tz((lg - lg2) * kg, 14u);
            hg += tz((lg2 - hg) * kh, 14u);
            hg2 += tz((lg2 - hg - hg2) * kh, 14u);
            y = ((lg2 - hg - hg2) * agl) >> 12;
            am += (amt - am) >> 6;              /* FLUTTER's roughness */
            y += (y * am) >> 15;
            drop_g += (drop_t - drop_g) >> 7;   /* DROPOUT */
            y = (y * (drop_g >> 1)) >> 14;
            lp1 += tz((y - lp1) * kt, 14u);      /* TONE: two poles */
            lp2 += tz((lp1 - lp2) * kt, 14u);
            if (rl) lp2 = (lp2 * rg) >> 15;
            {                                   /* DRIVE: gain, bias, the clipper, the DC out, warm, the level back */
                int32_t u = (lp2 * dg) >> 8;
                u = u > 4000000 ? 4000000 : u < -4000000 ? -4000000 : u;
                y = drive_clip(u + dbias);
                dc_y = y - dc_x + tz(dc_y * 32735, 15);
                dc_x = y;
                dlp += tz((dc_y - dlp) * dlk, 14u);
                y = (dlp * dmk) >> 15;
            }
            rnd2 ^= rnd2 << 13;
            rnd2 ^= rnd2 >> 17;
            rnd2 ^= rnd2 << 5;
            hiss += (((int32_t)rnd2 >> 17) - hiss) >> 1;   /* HISS: soft, not fizzy */
            hiss2 += (hiss - hiss2) >> 2;
            y += (hiss2 * hl) >> 14;
            if (crush) {                        /* CRUSH */
                if (++lc >= hold_n) { lc = 0; held = y & mask; }
                y = held;
            }
            if (bl)                             /* on its way in or out: the dry and the tape, crossfaded */
                y = dry + (((y - dry) * (wetl >> 1)) >> 14);
        }
        y = sat(y);
        if (mix[i] || y > GATE_LV || y < -GATE_LV) {
            gate_on = 0;                        /* (open at once: no attack is cut) */
            gate_n = 0;
        } else if (gate_n < GATE_N)
            gate_n++;
        else if (!act)
            gate_on = 1;
        if (!gate_on) {
            out[2u * i] += y;
            out[2u * i + 1u] += y;
        }
    }
    lofi_bp = bl;
    fxv_drop = 32768 - drop_g;
}
