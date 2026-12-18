/* SPDX-License-Identifier: GPL-3.0-only
 * Adapted designs: JIANT fx.c (Juan Ignacio Antonucci, Leo Kuroshita and
 * contributors): Cloud capture and dispersive Spring.
 * FMEL-1 mel_fx.c (Antonio Altea and contributors): half-rate Plate tank
 * and multi-line Hall feedback. MELLO-DRON uses its own fixed-point layouts.
 */
enum { REV_OFF, REV_SPRING, REV_PLATE, REV_HALL, REV_CLOUD, REV_COUNT };
#ifndef MEL_ROOM_MASK
#define MEL_ROOM_MASK 30u
#endif
#define REV_ON(mode) ((MEL_ROOM_MASK & (1u << (mode))) != 0u)
#define REV_RATE (FS / 2u)
#define REV_LINE 1024u
#define REV_PRE 4096u
#define REV_CLOUD_LINE 16384u
#define REV_GRAINS 4u

typedef struct {
    int32_t mode, decay, pre, damp, size, width, mix, a, b, c, d, bypass;
} rev_control_t;
static volatile rev_control_t rev_control;
static volatile uint8_t rev_save_safe = 1u;

/* Only one reverb mode owns the shared tank at a time. */
static struct {
    int16_t pre[REV_PRE];
    union {
#if (MEL_ROOM_MASK & 12u)
        int32_t lines[8][REV_LINE];
#elif (MEL_ROOM_MASK & 16u)
        int32_t lines[4][REV_LINE];
#endif
#if (MEL_ROOM_MASK & 2u) || !MEL_ROOM_MASK
        int16_t spring[4096];
#endif
    } tank;
#if (MEL_ROOM_MASK & 16u)
    int16_t cloud[REV_CLOUD_LINE];
#endif
} rev_mem __attribute__((section(".pool")));

typedef struct {
    uint32_t pos, left, window, inc, step;
    int32_t pan;
} rev_grain_t;
static struct {
    uint32_t mode, clock, mod_phase, history, capture, filled, next, random, frozen, quiet;
    int32_t mix, direct, send, size, damping, shelf, width, pre, mod, input, left, right, color, a, b;
    int32_t input_low, input_cut;
    int32_t gain[8], lp[8], spring[10][4];
    rev_grain_t grains[REV_GRAINS];
} rev;
static rev_control_t rev_previous;

static int16_t rev_limit(int32_t x)
{
    return (int16_t)delay_clamp(x, -32767, 32767);
}

static int32_t rev_read(const int16_t *line, uint32_t mask, uint32_t pos)
{
    uint32_t i = pos >> 8;
    int32_t a = line[i & mask], b = line[(i + 1u) & mask];
    return (a * (int32_t)(256u - (pos & 255u)) + b * (int32_t)(pos & 255u)) / 256;
}

/* A fresh mode considers only samples written since its start. */
static int32_t rev_age(const int16_t *line, uint32_t mask, uint32_t age)
{
    return rev.history > (age >> 8) ? rev_read(line, mask, (rev.clock << 8) - age) : 0;
}

static int32_t rev_damp(uint32_t line, int32_t x)
{
    /* Fractional filter state avoids a fixed-point deadband at high DAMP. */
    int32_t diff = x * 16 - rev.lp[line];
    rev.lp[line] += ((diff / 16) * rev.damping + ((diff % 16) * rev.damping) / 16) / 2048;
    return rev.lp[line] / 16;
}

#if (MEL_ROOM_MASK & 28u)
#define REV_TANK_SCALE 64
static int32_t rev_tank_limit(int32_t x)
{
    return delay_clamp(x, -32767 * REV_TANK_SCALE, 32767 * REV_TANK_SCALE);
}

static int32_t rev_tank_gain(int32_t x, int32_t gain)
{
    return ((x / REV_TANK_SCALE) * gain +
            ((x % REV_TANK_SCALE) * gain) / REV_TANK_SCALE) / (32768 / REV_TANK_SCALE);
}

static int32_t rev_tank_read(uint32_t line, uint32_t age)
{
    if (rev.history <= (age >> 8))
        return 0;
    uint32_t pos = (rev.clock << 8) - age;
    uint32_t i = (pos >> 8) & (REV_LINE - 1u);
    int32_t a = rev_mem.tank.lines[line][i];
    int32_t b = rev_mem.tank.lines[line][(i + 1u) & (REV_LINE - 1u)];
    return a + ((b - a) * (int32_t)(pos & 255u)) / 256;
}

static int32_t rev_tank_damp(uint32_t line, int32_t x)
{
    rev.lp[line] += rev_tank_gain(x - rev.lp[line], 9600);
    return x + rev_tank_gain(rev.lp[line] - x, rev.shelf);
}
#endif

static uint32_t rev_tap(uint32_t base, uint32_t phase)
{
    /* Q8 delay, smoothly scalable from about half to full size. */
    int32_t age = (int32_t)base * (128 + (rev.size >> 8));
    age += ((sine(phase) >> 8) * rev.mod) >> 8;
    return (uint32_t)delay_clamp(age, 512, (int32_t)((REV_LINE - 2u) << 8));
}

static const uint16_t rev_lengths[] = {443, 571, 653, 787, 821, 907, 953, 1013};

/* Approximate exp(-x) by four squarings of (1+x/16)^-1.
 * Update once per block. Loop lengths are at REV_RATE, including SIZE. */
static int32_t rev_feedback(uint32_t samples, uint32_t ms)
{
    uint32_t x = (samples * 691000u + (REV_RATE / 10u) * ms / 2u) / ((REV_RATE / 10u) * ms);
    uint32_t g = 524288000u / (16000u + x);
    for (uint32_t i = 0; i < 4u; i++)
        g = (g * g + 16384u) >> 15;
    return g < 32760u ? (int32_t)g : 32760;
}

static void rev_targets(const rev_control_t *c)
{
    static const uint16_t times[4][11] = {
        {500, 629, 792, 998, 1256, 1581, 1991, 2506, 3155, 3972, 5000},
        {500, 698, 974, 1359, 1896, 2646, 3692, 5152, 7189, 10033, 14000},
        {1000, 1405, 1974, 2774, 3898, 5477, 7696, 10814, 15195, 21351, 30000},
        {5000, 6229, 7759, 9666, 12041, 15000, 18686, 23278, 28998, 36123, 45000}
    };
    uint32_t k = (uint32_t)c->decay / 10u;
    const uint16_t *t = times[c->mode - 1];
    uint32_t ms = t[k];
    if (k < 10u)
        ms += (t[k + 1] - ms) * ((uint32_t)c->decay % 10u) / 10u;
    /* Offset the additional losses of the longer stereo / pitched paths.
     * This is a calibration of the loop, not a duration shown to the player. */
    if (c->mode == REV_HALL)
        ms += ms * (uint32_t)c->decay / 200u;
    uint32_t scale = 128u + (uint32_t)c->size;
    uint32_t count = c->mode == REV_HALL ? 8u : 4u;
    for (uint32_t i = 0; i < count; i++) {
        uint32_t samples = rev_lengths[i] * scale / 256u;
        if (c->mode == REV_PLATE)
            samples = (i ? 1444u : 1594u) * scale / 256u;
        if (c->mode == REV_SPRING)
            samples = 850u + (uint32_t)c->size * 16u + (100u - (uint32_t)c->a) * 9u;
        rev.gain[i] = delay_follow(rev.gain[i], rev_feedback(samples, ms), 1u);
    }
}

#if (MEL_ROOM_MASK & 24u)
static void rev_network(int32_t in, uint32_t count, uint32_t modulation, int32_t diffusion, int32_t *left, int32_t *right)
{
    int32_t y[8], total = 0, l = 0, r = 0;
    for (uint32_t i = 0; i < count; i++) {
        uint32_t ph = modulation * (i + 1u) + 0x23a978efu * i;
        uint32_t age = rev_tap(rev_lengths[i], 0);
        /* Keep interpolation in the stereo taps, outside the long feedback loop. */
        y[i] = rev_tank_damp(i, rev_tank_read(i, (age + 128u) & ~255u));
        int32_t wet = (i & 1u) ? rev_tank_read(i, rev_tap(rev_lengths[i] - 17u, ph)) : y[i];
        l += i & 1u ? -wet : wet;
        r += i & 2u ? -wet : wet;
        total += y[i];
    }
    int32_t reflection = ((total / (int32_t)(count / 2u)) * diffusion) / 256;
    for (uint32_t i = 0; i < count; i++) {
        int32_t x = in * (REV_TANK_SCALE / 2) + rev_tank_gain(rev_tank_limit(y[i] - reflection), rev.gain[i]);
        rev_mem.tank.lines[i][rev.clock & (REV_LINE - 1u)] = rev_tank_limit(x);
    }
    *left = l / ((int32_t)count * REV_TANK_SCALE);
    *right = r / ((int32_t)count * REV_TANK_SCALE);
}
#endif

#if (MEL_ROOM_MASK & 4u)
static int32_t rev_allpass(uint32_t line, uint32_t age, int32_t in, int32_t gain)
{
    int32_t y = rev_tank_read(line, age);
    int32_t w = rev_tank_limit(in - rev_tank_gain(y, gain));
    rev_mem.tank.lines[line][rev.clock & (REV_LINE - 1u)] = w;
    return y + rev_tank_gain(w, gain);
}
#endif

#if (MEL_ROOM_MASK & 16u)
static uint32_t rev_rand(void)
{
    uint32_t x = rev.random;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return rev.random = x;
}

static void rev_cloud_spawn(const rev_control_t *c, uint32_t length)
{
    /* c->c is semitones. step_of is Q16 at the engine's native tape clock. */
    uint32_t step = step_of(c->c * 1600) >> 7;
    uint32_t older = step < 256u ? 256u - step : 0u;
    if (rev.filled < 8u)
        return;
    uint32_t budget = (rev.filled - 3u) << 8;
    uint32_t max_length = budget / (step + older);
    if (length > max_length)
        length = max_length;
    if (length < 128u)
        return;
    uint32_t min_age = 512u + step * length;
    uint32_t room = budget - (step + older) * length;
    for (uint32_t j = 0; j < REV_GRAINS; j++) {
        rev_grain_t *g = &rev.grains[j];
        if (g->left)
            continue;
        g->pos = (rev.capture << 8) - min_age - rev_rand() % (room + 1u);
        g->left = length;
        g->step = step;
        g->window = 0;
        g->inc = (65536u << 8) / length;
        g->pan = (int32_t)(rev_rand() & 127u) - 64;
        return;
    }
}

static void rev_cloud(int32_t in, const rev_control_t *c, uint32_t length, uint32_t gap,
                      int32_t *left, int32_t *right)
{
    /* Feedback is from the previous half-rate result, independent of the delay. */
    if (!c->d)
        rev.frozen = 0;
    else if (rev.filled >= REV_CLOUD_LINE)
        rev.frozen = 1;
    if (!rev.frozen) {
        rev_mem.cloud[rev.capture++ & (REV_CLOUD_LINE - 1u)] =
            rev_limit(in + (rev.left + rev.right) / 8);
        if (rev.filled < REV_CLOUD_LINE) rev.filled++;
    }
    if (!rev.next) {
        rev_cloud_spawn(c, length);
        rev.next = gap;
    }
    rev.next--;
    int32_t l = 0, r = 0;
    for (uint32_t j = 0; j < REV_GRAINS; j++) {
        rev_grain_t *g = &rev.grains[j];
        if (!g->left)
            continue;
        uint32_t age = (rev.capture << 8) - g->pos;
        if (age >= 512u && age <= (rev.filled << 8)) {
            uint32_t ph = g->window >> 8;
            int32_t w = (int32_t)(ph < 32768u ? ph : 65536u - ph);
            int32_t y = (rev_read(rev_mem.cloud, REV_CLOUD_LINE - 1u, g->pos) * w) >> 16;
            l += (y * (128 - g->pan)) >> 8;
            r += (y * (128 + g->pan)) >> 8;
        }
        g->left--;
        g->pos += g->step;
        g->window += g->inc;
    }
    rev_network(rev_limit((l + r) >> 1), 4u, rev.clock * 17000u, 256, left, right);
    *left += rev_damp(4u, l) >> 1;
    *right += rev_damp(5u, r) >> 1;
}
#endif

#if (MEL_ROOM_MASK & 4u)
static void rev_plate(int32_t in, int32_t *left, int32_t *right)
{
    int32_t diffusion = 6500 + (rev.a >> 8) * 144;
    int32_t x = rev_allpass(0u, rev_tap(129u, 0), in * (REV_TANK_SCALE / 2), diffusion);
    x = rev_allpass(1u, rev_tap(181u, 0), x, diffusion);
    x = rev_allpass(2u, rev_tap(237u, 0), x, diffusion);
    x = rev_allpass(3u, rev_tap(299u, 0), x, diffusion);
    int32_t a = rev_tank_damp(6u, rev_tank_read(6u, (rev_tap(993u, 0) + 128u) & ~255u));
    int32_t b = rev_tank_damp(7u, rev_tank_read(7u, (rev_tap(927u, 0) + 128u) & ~255u));
    int32_t l = rev_allpass(4u, (rev_tap(517u, 0) + 128u) & ~255u, (x >> 1) + rev_tank_gain(b, rev.gain[0]), 14200);
    int32_t r = rev_allpass(5u, (rev_tap(601u, 0) + 128u) & ~255u, (x >> 1) + rev_tank_gain(a, rev.gain[1]), 14200);
    rev_mem.tank.lines[6][rev.clock & (REV_LINE - 1u)] = rev_tank_limit(l);
    rev_mem.tank.lines[7][rev.clock & (REV_LINE - 1u)] = rev_tank_limit(r);
    *left = (a + rev_tank_read(7u, rev_tap(281u, rev.mod_phase)) -
             rev_tank_read(6u, rev_tap(613u, 0u)) / 2) / (2 * REV_TANK_SCALE);
    *right = (b + rev_tank_read(6u, rev_tap(347u, rev.mod_phase * 3u)) -
              rev_tank_read(7u, rev_tap(563u, 0u)) / 2) / (2 * REV_TANK_SCALE);
}
#endif

#if (MEL_ROOM_MASK & 2u)
static void rev_spring(int32_t in, int32_t *left, int32_t *right)
{
    uint32_t period = (850u + (uint32_t)(rev.size >> 4) + (100u - (uint32_t)(rev.a >> 8)) * 9u) << 8;
    int32_t tap = rev_age(rev_mem.tank.spring, 4095u, period);
    tap += (rev_damp(0u, tap) - tap) * rev.shelf / 32768;
    int32_t x = (in >> 2) + (tap * rev.gain[0] / 32768);
    rev.color += (x * 64 - rev.color) / 64;
    x -= rev.color / 64;
    uint32_t lane = rev.clock & 3u;
    int32_t gain = 11000 + (rev.b >> 8) * 100;
    for (uint32_t i = 0; i < 10u; i++) {
        int32_t prior = rev.spring[i][lane];
        int32_t w = rev_limit(x - (prior * gain / 32768));
        x = prior + (w * gain / 32768);
        rev.spring[i][lane] = w;
    }
    rev_mem.tank.spring[rev.clock & 4095u] = rev_limit(x);
    *left = (tap + rev_age(rev_mem.tank.spring, 4095u, period >> 1)) >> 1;
    *right = (tap + rev_age(rev_mem.tank.spring, 4095u, (period >> 2) * 3u)) >> 1;
}
#endif

static void rev_process(int32_t *out, uint32_t n)
{
    rev_control_t request = rev_control;
    if (!REV_ON((uint32_t)request.mode))
        request.mode = REV_OFF;
    if (!rev.mix && !rev.direct && (uint32_t)request.mode != rev.mode) {
        rev = (typeof(rev)){.mode = (uint32_t)request.mode, .random = 0xbfcbd931u};
        rev.send = request.bypass ? 0 : 32767;
        rev.size = request.size * 256;
        rev.width = request.width * 327;
        rev.a = request.a * 256;
        rev.b = request.b * 256;
    }
    if (!rev.mode) {
        rev_save_safe = 1u;
        return;
    }
    int changing = (uint32_t)request.mode != rev.mode;
    rev_control_t c = changing ? rev_previous : request;
    rev_previous = c;
    int32_t target_mix = changing ? 0 : c.mix * 32767 / 100;
    int32_t target_pre = c.pre * (int32_t)REV_RATE * 256 / 1000;
    int32_t target_direct = c.bypass ? 0 : target_mix;
    if (c.bypass && ((c.mode == REV_CLOUD && c.d) || rev.quiet >= 2u * REV_RATE))
        target_mix = 0;
    rev_targets(&c);
    int32_t target_damp = 1000 + (100 - c.damp) * 208;
    int32_t target_shelf = c.damp * (c.mode == REV_SPRING ? 180 : 8 - c.decay * 7 / 100);
    int32_t target_mod = c.mode == REV_PLATE || c.mode == REV_HALL ? c.b * 6 : 180;
    uint32_t mod_step = c.mode == REV_HALL ? 12000u + (uint32_t)c.c * 920u : 41000u;
#if (MEL_ROOM_MASK & 16u)
    uint32_t length = (uint32_t)(c.a > 0 ? c.a : 20) * REV_RATE / 1000u;
    uint32_t gap = REV_RATE / (uint32_t)(c.b > 0 ? c.b : 2);
#endif
    for (uint32_t i = 0; i < n; i++) {
        rev.mix = delay_follow(rev.mix, target_mix, 8u);
        rev.direct = delay_follow(rev.direct, target_direct, 8u);
        rev.send = delay_follow(rev.send, c.bypass || changing ? 0 : 32767, 8u);
        int32_t prev_l = rev.left, prev_r = rev.right;
        if (!(i & 1u)) {
            int32_t dry = (out[2u * i] + out[2u * i + 1u]) >> 1;
            int32_t sent = rev.send == 32767 ? dry : dry * rev.send / 32768;
            rev.input = delay_follow(rev.input, sent, 1u);
            rev.size = delay_follow(rev.size, c.size << 8, 10u);
            rev.damping = delay_follow(rev.damping, target_damp, 8u);
            rev.shelf = delay_follow(rev.shelf, target_shelf, 8u);
            rev.width = delay_follow(rev.width, c.width * 327, 8u);
            rev.pre = delay_follow(rev.pre, target_pre, 10u);
            rev.a = delay_follow(rev.a, c.a * 256, 8u);
            rev.b = delay_follow(rev.b, c.b * 256, 8u);
            rev.mod = delay_follow(rev.mod, target_mod, 8u);
            rev.mod_phase += mod_step;
            rev_mem.pre[rev.clock & (REV_PRE - 1u)] = rev_limit(rev.input);
            int32_t input = rev.pre > 256 ? rev_age(rev_mem.pre, REV_PRE - 1u, (uint32_t)rev.pre) : rev.input;
            int32_t l = 0, r = 0;
            /* While fading out, the old voice uses the last active controls;
             * the caller provides those until its wet gain reaches zero. */
            switch (rev.mode) {
#if (MEL_ROOM_MASK & 2u)
            case REV_SPRING: rev_spring(input, &l, &r); break;
#endif
#if (MEL_ROOM_MASK & 4u)
            case REV_PLATE: rev_plate(input, &l, &r); break;
#endif
#if (MEL_ROOM_MASK & 8u)
            case REV_HALL:
                rev.input_cut = delay_follow(rev.input_cut, c.d * 256, 8u);
                rev.input_low += (input * 256 - rev.input_low) * (rev.input_cut / 256) / 8192;
                rev_network(input - ((rev.input_low / 256) * rev.input_cut) / (100 * 256),
                            8u, rev.mod_phase, rev.a / 100, &l, &r);
                break;
#endif
#if (MEL_ROOM_MASK & 16u)
            case REV_CLOUD: rev_cloud(input, &c, length, gap, &l, &r); break;
#endif
            default: break;
            }
            int32_t mid = (l + r) >> 1;
            int32_t side = (((l - r) >> 1) * rev.width) >> 15;
            rev.left = rev_limit(mid + side);
            rev.right = rev_limit(mid - side);
            rev.clock++;
            if (rev.history < REV_PRE) rev.history++;
            int32_t floor = c.bypass ? 12 : 24;
            if (sent < -floor || sent > floor || l < -floor || l > floor || r < -floor || r > floor)
                rev.quiet = 0;
            else if (rev.quiet < 2u * REV_RATE)
                rev.quiet++;
        }
        if (rev.mix || rev.direct) {
            int32_t l = out[2u * i], r = out[2u * i + 1u];
            out[2u * i] = delay_clamp(l + (((rev.left + prev_l) >> 1) * rev.mix - l * rev.direct) / 32768, -32768, 32767);
            out[2u * i + 1u] = delay_clamp(r + (((rev.right + prev_r) >> 1) * rev.mix - r * rev.direct) / 32768, -32768, 32767);
        }
    }
    rev_save_safe = !rev.mix || (!rev.frozen && rev.quiet >= 2u * REV_RATE);
}
