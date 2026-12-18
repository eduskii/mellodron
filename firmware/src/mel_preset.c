/* SPDX-License-Identifier: GPL-3.0-only */
#define PRESET_COUNT 16u
#define PRESET_VERSION 1u

typedef struct {
    int16_t p[NP];
    int16_t room[REV_COUNT - 1][NPARAM - P_RDECAY];
    uint8_t steps[16][4];
    uint8_t flags, mode, edit, reserved;
} preset_t;

typedef struct {
    uint32_t version, generation, occupied;
    preset_t slots[PRESET_COUNT];
} preset_book_t;
_Static_assert(sizeof(preset_book_t) <= 4084u, "preset bank must fit one sector");

static preset_book_t preset_book, preset_work;
static uint8_t preset_initialised, preset_copy, preset_index, preset_confirm;
static uint8_t preset_pending; /* 1..16, immutable snapshot until committed */
static preset_t preset_request;

typedef struct { uint8_t param; int16_t value; } factory_value_t;
typedef struct {
    const char *name;
    uint8_t bank, layer, half, lofi, delay, room;
    const factory_value_t *values;
} factory_preset_t;

#define SOUND_VALUES(...) (const factory_value_t[]){__VA_ARGS__, {0, 0}}
static const factory_preset_t factory_presets[PRESET_COUNT] = {
    {"Pure Flute",0}, {"Pure Strings",1}, {"Pure Choir",2},
    {"Strawberry",0,0,0,1,DELAY_OFF,REV_SPRING, SOUND_VALUES(
        {P_WOW,17},{P_FLUT,13},{P_SAT,12},{P_HISS,3},{P_AGE,19},{P_DRIFT,17},
        {P_RMIX,17},{P_RDECAY,43},{P_RDAMP,51})},
    {"1973",1,0,0,1,DELAY_TAPE,REV_PLATE, SOUND_VALUES(
        {P_WOW,12},{P_FLUT,9},{P_SAT,17},{P_AGE,14},{P_HISS,2},
        {P_DTIME,340},{P_DFEEDBACK,29},{P_DMIX,18},{P_DTONE,48},{P_DWOW,16},
        {P_RDECAY,55},{P_RMIX,24},{P_RDAMP,49})},
    {"Cathedral",2,0,0,0,DELAY_OFF,REV_HALL, SOUND_VALUES(
        {P_ATK,13},{P_REL,53},{P_RDECAY,84},{P_RMIX,40},{P_RPRE,30},{P_RSIZE,88},{P_RD,21})},
    {"Broadcast",0,0,0,1,DELAY_OFF,REV_PLATE, SOUND_VALUES(
        {P_TONE,74},{P_WOW,41},{P_FLUT,35},{P_AGE,30},{P_HISS,9},{P_SAT,17},
        {P_RDECAY,59},{P_RMIX,26},{P_RDAMP,63})},
    {"Broken Tape",1,0,0,1,DELAY_BBD,REV_SPRING, SOUND_VALUES(
        {P_TONE,61},{P_WOW,62},{P_FLUT,49},{P_AGE,66},{P_DROP,28},{P_HISS,7},{P_SAT,27},{P_CRUSH,8},
        {P_DTIME,300},{P_DFEEDBACK,40},{P_DMIX,30},{P_DWOW,36},{P_DTONE,37},{P_DSPRAY,25},{P_DDRIVE,16},
        {P_RDECAY,52},{P_RMIX,25})},
    {"Disintegration",1,0,1,1,DELAY_TAPE,REV_HALL, SOUND_VALUES(
        {P_TONE,70},{P_WOW,29},{P_FLUT,25},{P_AGE,32},{P_HISS,4},{P_REL,44},
        {P_DTIME,980},{P_DFEEDBACK,37},{P_DMIX,26},{P_DTONE,25},{P_DWOW,29},
        {P_RDECAY,89},{P_RMIX,36},{P_RDAMP,66},{P_RD,26})},
    {"Reverse Memories",0,0,0,0,DELAY_GRAIN,REV_PLATE, SOUND_VALUES(
        {P_DTIME,760},{P_DSIZE,255},{P_DDENSITY,13},{P_DSPRAY,27},{P_DREVERSE,85},
        {P_DFEEDBACK,49},{P_DMIX,32},{P_RDECAY,66},{P_RMIX,27})},
    {"Underwater",2,0,1,1,DELAY_GRAIN,REV_CLOUD, SOUND_VALUES(
        {P_TONE,45},{P_ATK,41},{P_REL,64},{P_WOW,22},{P_FLUT,16},{P_AGE,19},{P_HISS,2},
        {P_DTIME,920},{P_DSIZE,210},{P_DPITCH,-7},{P_DSPRAY,46},{P_DMIX,29},{P_DFEEDBACK,38},
        {P_RDECAY,79},{P_RDAMP,70},{P_RMIX,43},{P_RA,170},{P_RB,16})},
    {"Ghost Flute",0,0,0,0,DELAY_GRAIN,REV_HALL, SOUND_VALUES(
        {P_ATK,10},{P_REL,39},{P_DTIME,640},{P_DSIZE,180},{P_DDENSITY,17},{P_DSPRAY,46},
        {P_DPITCH,12},{P_DMIX,29},{P_DFEEDBACK,37},{P_RDECAY,89},{P_RPRE,26},{P_RMIX,39},{P_RDAMP,34})},
    {"Dark Cinema",1,0,0,0,DELAY_GRAIN,REV_HALL, SOUND_VALUES(
        {P_TONE,77},{P_ATK,47},{P_REL,64},{P_DTIME,840},{P_DSIZE,235},{P_DDENSITY,12},
        {P_DPITCH,-12},{P_DMIX,24},{P_DFEEDBACK,30},{P_RDECAY,90},{P_RMIX,38},{P_RDAMP,63},{P_RD,35})},
    {"Moonlight",0,2,0,0,DELAY_DIGITAL,REV_PLATE, SOUND_VALUES(
        {P_BMIX,58},{P_ATK,35},{P_REL,56},{P_DTIME,430},{P_DFEEDBACK,35},{P_DMIX,25},{P_DTONE,36},
        {P_DWIDTH,17},{P_DSPRAY,18},{P_DWOW,14},{P_DDRIVE,7},
        {P_RDECAY,75},{P_RSIZE,87},{P_RMIX,34})},
    {"Solaris",1,3,0,0,DELAY_GRAIN,REV_CLOUD, SOUND_VALUES(
        {P_BMIX,53},{P_ATK,47},{P_REL,72},{P_DTIME,940},{P_DSIZE,225},{P_DDENSITY,16},
        {P_DSPRAY,58},{P_DREVERSE,19},{P_DFEEDBACK,45},{P_DMIX,34},
        {P_RDECAY,91},{P_RMIX,44},{P_RA,155},{P_RB,27},{P_RC,7})},
    {"mellodron",1,0,0,1,DELAY_GRAIN,REV_HALL, SOUND_VALUES(
        {P_TONE,87},{P_ATK,20},{P_REL,54},{P_WOW,30},{P_FLUT,22},{P_AGE,27},{P_HISS,4},{P_SAT,18},
        {P_DTIME,710},{P_DSIZE,190},{P_DDENSITY,19},{P_DSPRAY,42},{P_DREVERSE,13},
        {P_DFEEDBACK,42},{P_DMIX,30},{P_RDECAY,91},{P_RSIZE,91},{P_RPRE,24},{P_RMIX,37},{P_RD,19})},
};
#undef SOUND_VALUES

static int preset_valid(const preset_book_t *book)
{
    return book->version == PRESET_VERSION && !(book->occupied >> PRESET_COUNT);
}

static void presets_open(void)
{
    if (preset_initialised) return;
    preset_initialised = 1;
    preset_copy = 1; /* first write goes to A */
    preset_book.version = PRESET_VERSION;
    for (uint32_t copy = 0; copy < 2u; copy++) {
        if (!preset_read(copy, &preset_work, sizeof preset_work) && preset_valid(&preset_work) &&
            (!preset_book.occupied || (int32_t)(preset_work.generation - preset_book.generation) > 0)) {
            preset_book = preset_work;
            preset_copy = (uint8_t)copy;
        }
    }
}

static void preset_capture(preset_t *p)
{
    memcpy(p->p, set.p, sizeof p->p);
    p->p[P_DFREEZE] = 0;
    memcpy(p->room, set.reverb, sizeof p->room);
    p->room[REV_CLOUD - 1][P_RD - P_RDECAY] = 0;
    memcpy(p->steps, set.steps, sizeof p->steps);
    p->mode = (uint8_t)set.reverb_mode;
    p->edit = (uint8_t)set.reverb_edit;
    p->flags = set.half | (by_lofi << 1) | (by_delay << 2) | (by_reverb << 3);
    p->reserved = 0;
}

static void preset_flush(void)
{
    if (!preset_pending || fx_clear_until || !quiet() || !delay_save_safe || !rev_save_safe) return;
    uint32_t slot = preset_pending - 1u, next = preset_copy ^ 1u;
    preset_pending = 0;
    preset_work = preset_book;
    preset_work.generation++;
    preset_work.occupied |= 1u << slot;
    preset_work.slots[slot] = preset_request;
    if (preset_write(next, &preset_work, sizeof preset_work) ||
        preset_read(next, &preset_work, sizeof preset_work) || !preset_valid(&preset_work) ||
        preset_work.generation != preset_book.generation + 1u) {
        say("PRESET SAVE FAILED");
        return;
    }
    preset_book = preset_work;
    preset_copy = (uint8_t)next;
    redraw |= 2u;
    say("PRESET SAVED");
}

static void panic_clear(void)
{
    in_clear(S_KEY | S_MIDI | S_PED | S_LATCH);
    arp_release();
    seq_start(0);
    for (uint32_t v = 0; v < NV; v++) voice[v].gate = 0;
    hold = pedal = seq_rec = chord_open = 0;
    p_bend16 = p_mod = 0;
    set.p[P_DFREEZE] = 0;
    set.reverb[REV_CLOUD - 1][P_RD - P_RDECAY] = 0;
    fx_clear_until = fm1_ms + 120u;
    if (!fx_clear_until) fx_clear_until = 1;
    apply();
    redraw |= 15u;
}

static void preset_defaults(preset_t *p, uint8_t bank)
{
    memset(p, 0, sizeof *p);
    for (uint32_t i = 0; i < NP; i++) p->p[i] = PINFO[i][2];
    for (uint32_t room = 0; room < REV_COUNT - 1; room++)
        for (uint32_t i = P_RDECAY; i < NPARAM; i++) {
            const int16_t *spec = i < P_RA ? PINFO[i] : REV_SPECIAL[room][i - P_RA];
            p->room[room][i - P_RDECAY] = spec[2];
        }
    p->p[P_SOUND] = bank;
    p->p[P_TONE] = 100;
    p->p[P_PITCH] = p->p[P_ATK] = 0;
    p->flags = 14u;
    p->edit = REV_HALL;
}

static void preset_restore(const preset_t *p)
{
    panic_clear();
    for (uint32_t i = 0; i < NP; i++)
        set.p[i] = (int16_t)delay_clamp(p->p[i], PINFO[i][0], PINFO[i][1]);
    for (uint32_t room = 0; room < REV_COUNT - 1; room++)
        for (uint32_t i = P_RDECAY; i < NPARAM; i++) {
            const int16_t *spec = i < P_RA ? PINFO[i] : REV_SPECIAL[room][i - P_RA];
            set.reverb[room][i - P_RDECAY] = (int16_t)delay_clamp(p->room[room][i - P_RDECAY], spec[0], spec[1]);
        }
    memcpy(set.steps, p->steps, sizeof set.steps);
    set.reverb_mode = p->mode < REV_COUNT ? p->mode : REV_OFF;
    set.reverb_edit = set.reverb_mode ? set.reverb_mode :
        p->edit > REV_OFF && p->edit < REV_COUNT ? p->edit : REV_HALL;
    set.half = p->flags & 1u;
    by_lofi = (p->flags >> 1) & 1u;
    by_delay = (p->flags >> 2) & 1u;
    by_reverb = (p->flags >> 3) & 1u;
    set.p[P_DFREEZE] = 0;
    set.reverb[REV_CLOUD - 1][P_RD - P_RDECAY] = 0;
    play_keep();
    read_transport();
    delay_forget();
    apply();
}

static void load_selected(void)
{
    if (preset_index >= PRESET_COUNT) {
        uint32_t slot = preset_index - PRESET_COUNT;
        if (!(preset_book.occupied & (1u << slot))) {
            say("EMPTY USER PRESET");
            return;
        }
        preset_restore(&preset_book.slots[slot]);
    } else {
        const factory_preset_t *f = &factory_presets[preset_index];
        preset_t p;
        preset_defaults(&p, f->bank);
        p.p[P_BSND] = f->layer;
        p.p[P_DMODE] = f->delay;
        p.mode = f->room;
        p.flags = (uint8_t)(f->half | (!f->lofi << 1) | (!f->delay << 2) | (!f->room << 3));
        for (const factory_value_t *v = f->values; v && v->param; ++v) {
            if (v->param < NP)
                p.p[v->param] = v->value;
            else
                p.room[f->room - 1][v->param - P_RDECAY] = v->value;
        }
        preset_restore(&p);
    }
    preset_active = preset_index;
    say("PRESET LOADED");
}

static void preset_stage(void)
{
    char title[24];
    int user = preset_index >= PRESET_COUNT;
    put_int(put(title, user ? "USER " : "FACTORY "), preset_index % PRESET_COUNT + 1, 0);
    tx_c(120, 4, &F16, title, C_INK2);
    tx_c(120, 27, &F16, user ? (preset_book.occupied & (1u << (preset_index - PRESET_COUNT)) ? "SAVED" : "EMPTY") :
         factory_presets[preset_index].name, C_INK);
    tx_c(120, 54, &F16, preset_confirm == 1 ? "REC AGAIN TO REPLACE" :
         preset_confirm == 2 ? "SEL AGAIN TO INIT" : "HOME LOAD   REC SAVE", C_INK2);
    char active[24];
    if (preset_active == 255) put(active, "LIVE SOUND");
    else put_int(put(active, preset_active < PRESET_COUNT ? "ACTIVE F" : "ACTIVE U"),
                 preset_active % PRESET_COUNT + 1, 0);
    tx_c(120, 73, &F16, active, C_LAMPT);
    tx_c(120, 91, &F16, "SEL INIT  PLAY+EDIT PANIC", C_INK2);
}

static int preset_buttons(uint32_t pressed)
{
    static uint32_t panic_start;
    static uint8_t panic_fired;
    if (pressed & (1u << BTN_SAVE)) {
        presets_open();
        preset_menu ^= 1u;
        preset_confirm = 0;
        redraw |= 15u;
        return 1;
    }
    if (!preset_menu) return 0;
    const uint32_t chord = (1u << BTN_PLAY) | (1u << BTN_EDIT);
    if ((fm1_in.buttons & chord) == chord) {
        if (!panic_start) panic_start = fm1_ms ? fm1_ms : 1u;
        if (!panic_fired && (int32_t)(fm1_ms - panic_start) >= 600) {
            panic_fired = 1;
            panic_clear();
            say("PANIC CLEAR");
        }
    } else {
        panic_start = panic_fired = 0;
    }
    if (pressed & (1u << BTN_HOME)) {
        preset_confirm = 0;
        load_selected();
    } else if (pressed & (1u << BTN_SEL)) {
        if (preset_confirm == 2) {
            preset_t init;
            preset_defaults(&init, (uint8_t)PV(P_SOUND));
            memcpy(init.steps, set.steps, sizeof init.steps);
            preset_restore(&init);
            preset_confirm = 0;
            preset_active = 255;
            say("INITIALISED");
        } else preset_confirm = 2;
        redraw |= 2u;
    } else if (pressed & (1u << BTN_REC)) {
        if (preset_index < PRESET_COUNT) say("SELECT USER SLOT");
        else if (preset_pending) say("SAVE ALREADY QUEUED");
        else if (preset_confirm == 1 || !(preset_book.occupied & (1u << (preset_index - PRESET_COUNT)))) {
            preset_capture(&preset_request);
            preset_pending = preset_index - PRESET_COUNT + 1u;
            preset_confirm = 0;
            say("SAVES WHEN SILENT");
        } else preset_confirm = 1;
        redraw |= 2u;
    }
    return 1;
}
