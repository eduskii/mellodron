/* SPDX-License-Identifier: GPL-3.0-only
 * Grain windows and grain-latched spray/pitch adapted from JIANT fx.c
 * (Juan Ignacio Antonucci, Leo Kuroshita and contributors, GPL-3.0-only).
 * The moving tape tap and dark feedback follow FMEL-1 mel_fx.c. */
enum { DELAY_OFF, DELAY_TAPE, DELAY_GRAIN, DELAY_BBD, DELAY_DIGITAL };

#define DELAY_RATE (FS / 2u)
#define DELAY_LINE 65536u
#define DELAY_MASK (DELAY_LINE - 1u)
#define DELAY_GRAINS 4u
#define DELAY_MIN_AGE 512u /* Q8, two samples behind the next write */

typedef struct {
    int32_t mode, time, size, density, spray, pitch, reverse, width, freeze;
    int32_t feedback, mix, tone, wow, drive, bypass;
} delay_control_t;

/* Main loop is the only writer. The ISR copies it once per block. */
static volatile delay_control_t delay_control;
static volatile uint8_t delay_save_safe = 1u;
static int16_t delay_line[DELAY_LINE] __attribute__((section(".pool")));

typedef struct {
    uint32_t pos, left;
    int32_t step, window, window_step, pan;
} delay_grain_t;

static struct {
    delay_grain_t grain[DELAY_GRAINS];
    uint32_t mode, write, filled, next, rng, wow_phase, frozen, quiet_frames;
    int32_t mix, direct, send, feedback, tap, tone, input, wet_l, wet_r;
    int32_t wow_level, tone_gain, drive_gain, drive_trim, low;
} delay_state;

static int32_t delay_clamp(int32_t x, int32_t lo, int32_t hi)
{
    return x < lo ? lo : x > hi ? hi : x;
}
static int32_t delay_follow(int32_t current, int32_t target, uint32_t shift)
{
    int32_t diff = target - current, delta = diff / (1 << shift);
    return current + (delta ? delta : diff > 0 ? 1 : diff < 0 ? -1 : 0);
}
static uint32_t delay_rand(void)
{
    uint32_t x = delay_state.rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return delay_state.rng = x;
}
static int32_t delay_read(uint32_t pos)
{
    /* Unsigned subtraction remains valid across write/position rollover.
     * Both taps must be written, including the newer interpolation neighbor. */
    uint32_t age = (delay_state.write << 8) - pos;
    if (age < DELAY_MIN_AGE || age > (delay_state.filled << 8))
        return 0;
    uint32_t i = pos >> 8;
    int32_t a = delay_line[i & DELAY_MASK], b = delay_line[(i + 1u) & DELAY_MASK];
    return a + (((b - a) * (int32_t)(pos & 255u)) >> 8);
}
static void delay_write(int32_t sample)
{
    delay_line[delay_state.write++ & DELAY_MASK] = (int16_t)delay_clamp(sample, -32767, 32767);
    if (delay_state.filled < DELAY_LINE)
        delay_state.filled++;
}

#if !defined(MEL_GRAIN_ONLY) || !MEL_GRAIN_ONLY
static int32_t delay_tape(int32_t input, const delay_control_t *c, int32_t target, int32_t damp, int32_t drive, int32_t trim)
{
    delay_state.tap = delay_follow(delay_state.tap, target, 9u);
    delay_state.wow_phase += 116869u; /* 0.60 Hz at 22.05 kHz */
    delay_state.wow_level = delay_follow(delay_state.wow_level, c->wow << 7, 8u);
    int32_t wow = delay_state.wow_level >> 4;
    int32_t wobble = ((sine(delay_state.wow_phase) >> 6) * wow * 5) >> 8;
    wobble += ((sine(delay_state.wow_phase * 13u) >> 7) * wow) >> 10;
    int32_t offset = delay_clamp(delay_state.tap + wobble, (int32_t)DELAY_MIN_AGE, (int32_t)((DELAY_LINE - 2u) << 8));
    int32_t wet = delay_read((delay_state.write << 8) - (uint32_t)offset);
    delay_state.tone_gain = delay_follow(delay_state.tone_gain, damp, 8u);
    int32_t delta = ((wet - delay_state.tone) * delay_state.tone_gain) / 32768;
    delay_state.tone += delta;
    int32_t repeat = delay_state.tone;
    delay_state.drive_gain = delay_follow(delay_state.drive_gain, drive, 8u);
    delay_state.drive_trim = delay_follow(delay_state.drive_trim, trim, 8u);
    if (delay_state.drive_gain > 32768) {
        repeat = sat((repeat * delay_state.drive_gain) >> 15);
        repeat = (repeat * delay_state.drive_trim) >> 15;  /* preserve small-signal loop gain */
    }
    delay_write(input + ((repeat * delay_state.feedback) >> 15));
    return wet;
}
#endif

static void delay_spawn(const delay_control_t *c, uint32_t time, uint32_t size)
{
    /* Integer sample sweep bounds cover both a running and a frozen writer.
     * Delay age evolves by writer increment minus reader increment. */
    static const uint16_t ratios[25] = {
        2048,2170,2299,2435,2580,2734,2896,3069,3251,3444,3649,3866,4096,
        4340,4598,4871,5161,5468,5793,6137,6502,6889,7298,7732,8192
    };
    if (delay_state.filled < 8u)
        return;
    for (uint32_t i = 0; i < DELAY_GRAINS; i++) {
        delay_grain_t *g = &delay_state.grain[i];
        if (g->left)
            continue;
        int32_t semitone = c->pitch;
        uint32_t ratio = ratios[semitone < -12 ? semitone + 24 : semitone > 12 ? semitone : semitone + 12];
        if (semitone < -12) ratio >>= 1;
        if (semitone > 12) ratio <<= 1;
        int32_t step = (int32_t)((ratio + 8u) >> 4);
        if (delay_rand() % 100u < (uint32_t)c->reverse) step = -step;
        int32_t low_step = step > 0 ? step : 0;
        int32_t high_step = step < 256 ? 256 - step : 0;
        uint32_t room = (delay_state.filled - 3u) << 8;
        uint32_t max_size = room / (uint32_t)(low_step + high_step);
        uint32_t length = size < max_size ? size : max_size;
        if (length < 128u)
            return;
        int32_t lo = (int32_t)DELAY_MIN_AGE + low_step * (int32_t)length;
        int32_t hi = (int32_t)((delay_state.filled - 1u) << 8) - high_step * (int32_t)length;
        uint32_t spray = (uint32_t)c->spray * 44u;
        int32_t spread = spray ? (int32_t)(delay_rand() % (2u * spray + 1u)) - (int32_t)spray : 0;
        int32_t offset = delay_clamp(((int32_t)time + spread) * 256, lo, hi);
        g->pos = (delay_state.write << 8) - (uint32_t)offset;
        g->step = step;
        g->left = length;
        g->window = 0;
        g->window_step = (65536 << 8) / (int32_t)length;
        g->pan = ((int32_t)(delay_rand() & 255u) - 128) * c->width / 100;
        return;
    }
}

static void delay_granular(int32_t input, const delay_control_t *c, uint32_t time, uint32_t size,
                           uint32_t gap, int32_t *left, int32_t *right)
{
    int32_t sum_l = 0, sum_r = 0, weight = 0;
    if (!delay_state.next) {
        delay_spawn(c, time, size);
        delay_state.next = gap;
    }
    delay_state.next--;
    for (uint32_t i = 0; i < DELAY_GRAINS; i++) {
        delay_grain_t *g = &delay_state.grain[i];
        if (!g->left)
            continue;
        int32_t phase = g->window >> 8;
        int32_t gain = phase < 32768 ? phase : 65536 - phase;
        int32_t y = (delay_read(g->pos) * gain) >> 15;
        sum_l += y * (128 - g->pan) >> 7;
        sum_r += y * (128 + g->pan) >> 7;
        weight += gain;
        g->pos += (uint32_t)g->step;
        g->window += g->window_step;
        g->left--;
    }
    if (weight > 32768) {
        sum_l = (sum_l * 4096) / (weight >> 3);
        sum_r = (sum_r * 4096) / (weight >> 3);
    }
    *left = delay_clamp(sum_l, -32767, 32767);
    *right = delay_clamp(sum_r, -32767, 32767);
    if (!c->freeze)
        delay_state.frozen = 0;
    else if (delay_state.filled >= time + size)
        delay_state.frozen = 1;
    if (!delay_state.frozen)
        delay_write(input + ((((*left + *right) >> 1) * delay_state.feedback) >> 15));
}

#if !defined(MEL_GRAIN_ONLY) || !MEL_GRAIN_ONLY
static int32_t delay_colored(int32_t input, const delay_control_t *c,
                             int32_t target, int32_t damp, int32_t drive, int32_t trim)
{
    int bbd = delay_state.mode == DELAY_BBD;
    delay_state.tap = delay_follow(delay_state.tap, target, 9u);
    delay_state.wow_phase += 18000u + (uint32_t)c->spray * 5600u;
    delay_state.wow_level = delay_follow(delay_state.wow_level, c->wow * 32, 8u);
    int32_t delta = (sine(delay_state.wow_phase) * delay_state.wow_level) / 8192;
    uint32_t age = (uint32_t)delay_clamp(delay_state.tap + delta, DELAY_MIN_AGE, (DELAY_LINE - 2u) << 8);
    int32_t wet = delay_read((delay_state.write << 8) - age);
    delay_state.tone_gain = delay_follow(delay_state.tone_gain, damp, 8u);
    delay_state.tone += (wet - delay_state.tone) * delay_state.tone_gain / 32768;
    delay_state.low += (delay_state.tone - delay_state.low) * (bbd ? 350 : 128 + c->width * 35) / 32768;
    int32_t filtered = delay_state.tone - delay_state.low;
    delay_state.drive_gain = delay_follow(delay_state.drive_gain, drive, 8u);
    delay_state.drive_trim = delay_follow(delay_state.drive_trim, trim, 8u);
    if (bbd || delay_state.drive_gain > 32768) {
        filtered = sat(filtered * delay_state.drive_gain / 32768);
        filtered = filtered * delay_state.drive_trim / 32768;
    }
    delay_write(input + filtered * delay_state.feedback / 32768);
    return bbd ? filtered : wet;
}
#endif

static void delay_process(int32_t *out, uint32_t n)
{
    static delay_control_t previous;
    delay_control_t c = delay_control;
    int extended = c.mode >= DELAY_BBD || delay_state.mode >= DELAY_BBD;
    int fading = extended && delay_state.mode && (uint32_t)c.mode != delay_state.mode &&
                 (delay_state.mix || delay_state.direct);
    if (fading) {
        int32_t requested = c.mode;
        c = previous;
        c.mode = requested;
    } else previous = c;
    if (!c.mode && !delay_state.mode) {
        delay_save_safe = 1u;
        return; /* identical dry samples and no running DSP */
    }
#if defined(MEL_GRAIN_ONLY) && MEL_GRAIN_ONLY
    if (c.mode != DELAY_GRAIN) c.mode = DELAY_OFF;
#endif
    uint32_t time = (uint32_t)c.time * DELAY_RATE / 1000u;
    uint32_t size = (uint32_t)c.size * DELAY_RATE / 1000u;
    uint32_t gap = DELAY_RATE / (uint32_t)c.density;
    int32_t target_tap = (int32_t)(time << 8);
    int32_t target_mix = c.mix * 32767 / 100;
    int32_t target_feedback = c.feedback * 29490 / 100; /* gain never above 0.9 */
    int32_t drive = 32768 + c.drive * 250;
    int32_t trim = (1 << 30) / drive;
    int32_t damp = 1024 + c.tone * c.tone * 15360 / 10000; /* dark repeats at the low end */

    uint32_t dsp_mode = fading ? delay_state.mode : (uint32_t)c.mode;
    if (dsp_mode == DELAY_BBD) {
        damp = 1700 + c.tone * 185 - c.time * 2;
        drive += 4000;
        trim = (1 << 30) / drive;
        target_feedback = c.feedback * 31780 / 100;
    } else if (dsp_mode == DELAY_DIGITAL) {
        damp = 3400 + (100 - c.tone) * 275;
        target_feedback = c.feedback * 30470 / 100;
    }

    for (uint32_t i = 0; i < n; i++) {
        int32_t wanted = (uint32_t)c.mode == delay_state.mode ? target_mix : 0;
        if (!delay_state.mix && !delay_state.direct && (uint32_t)c.mode != delay_state.mode) {
            if (extended && delay_state.mode && i) break;
            delay_state = (typeof(delay_state)){.mode = (uint32_t)c.mode};
            delay_state.send = c.bypass ? 0 : 32767;
            delay_state.tap = target_tap;
            delay_state.rng = 0x7a54cc31u;
            delay_state.drive_gain = drive;
            delay_state.drive_trim = trim;
            delay_state.tone_gain = damp;
            if (!c.mode) {
                delay_save_safe = 1u;
                return;
            }
            wanted = target_mix;
        }
        if (delay_state.mode == DELAY_OFF)
            return;
        int32_t direct = c.bypass ? 0 : wanted;
        int32_t wet_target = c.bypass && (delay_state.quiet_frames >= DELAY_LINE || delay_state.frozen ||
            (delay_state.mode == DELAY_GRAIN && c.freeze)) ? 0 : wanted;
        delay_state.mix = delay_follow(delay_state.mix, wet_target, 8u);
        delay_state.direct = delay_follow(delay_state.direct, direct, 8u);
        delay_state.send = delay_follow(delay_state.send, c.bypass ? 0 : 32767, 8u);
        int32_t previous_l = delay_state.wet_l, previous_r = delay_state.wet_r;
        if (!(i & 1u)) {
            int32_t dry = (out[2u * i] + out[2u * i + 1u]) >> 1;
            int32_t sent = delay_state.send == 32767 ? dry : (dry * delay_state.send) / 32768;
            delay_state.input = delay_follow(delay_state.input, sent, 1u);
            delay_state.feedback = delay_follow(delay_state.feedback, target_feedback, 8u);
#if !defined(MEL_GRAIN_ONLY) || !MEL_GRAIN_ONLY
            if (delay_state.mode == DELAY_TAPE)
                delay_state.wet_l = delay_state.wet_r = delay_tape(delay_state.input, &c, target_tap, damp, drive, trim);
            else if (delay_state.mode == DELAY_BBD || delay_state.mode == DELAY_DIGITAL)
                delay_state.wet_l = delay_state.wet_r = delay_colored(delay_state.input, &c, target_tap, damp, drive, trim);
            else
#else
            (void)damp;
            (void)trim;
#endif
                delay_granular(delay_state.input, &c, time, size, gap, &delay_state.wet_l, &delay_state.wet_r);
            int32_t floor = c.bypass ? 12 : 24;
            if (sent < -floor || sent > floor ||
                delay_state.wet_l < -floor || delay_state.wet_l > floor ||
                delay_state.wet_r < -floor || delay_state.wet_r > floor)
                delay_state.quiet_frames = 0;
            else if (delay_state.quiet_frames < DELAY_LINE)
                delay_state.quiet_frames++;
        }
        int32_t wet = delay_state.mix;
        int32_t l = out[2u * i], r = out[2u * i + 1u];
        if (wet || delay_state.direct) {
            /* Products remain within signed 32 bits at full Q15 scale. */
            int32_t wl = (delay_state.wet_l + previous_l) >> 1;
            int32_t wr = (delay_state.wet_r + previous_r) >> 1;
            out[2u * i] = l + ((wl * wet - l * delay_state.direct) >> 15);
            out[2u * i + 1u] = r + ((wr * wet - r * delay_state.direct) >> 15);
            if (wet != delay_state.direct) {
                out[2u * i] = delay_clamp(out[2u * i], -32768, 32767);
                out[2u * i + 1u] = delay_clamp(out[2u * i + 1u], -32768, 32767);
            }
        }
    }
    delay_save_safe = !delay_state.mix || (!delay_state.frozen && delay_state.quiet_frames >= DELAY_LINE);
}
