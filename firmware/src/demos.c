/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 the Felucca synthwave fork's contributors (Felucca: Leo Kuroshita, Hügelton Instruments) */
/* Demo songs (this fork): synthwave / lo-fi loops, MENU > AUDIO > DEMO (menu_items.c DEMO_NAME). A demo is built in code
 * into the music as it is now, the way CLEAR ALL makes a new project (project.c project_new), then plays: the four tracks'
 * sounds (factory presets, a few values over them), their steps (up to 64: one loop, no song chain, which would need the
 * stored project slots: those, the user presets, samples, settings and MIDI LEARN stay), the tempo, swing and reverb.
 * Nothing is stored: SAVE keeps it as any music. Included by project.c (needs project_new and the UI's sound loaders) */

/* the DRUM grid's lanes (eng_drum.c DRUM_LANE_NOTE: kick snare clap closed-hat open-hat tom rim bell) as step.hit bits */
enum { DM_K = 1, DM_S = 2, DM_CP = 4, DM_CH = 8, DM_OH = 16, DM_TOM = 32, DM_RIM = 64, DM_BELL = 128 };

static void dm_sound(track_t *t, uint32_t engine, uint32_t preset, uint32_t len)
{
    set_engine_of(t, engine);
    apply_preset_to(t, preset);
    track_defaults_steps(t);
    t->p[P_SLEN] = (int16_t)len;
}
static void dm_insert(track_t *t, uint32_t type, int32_t a, int32_t b, int32_t c, int32_t mix)
{
    t->p[P_ITYPE] = (int16_t)type;
    t->p[P_IA] = (int16_t)a;
    t->p[P_IB] = (int16_t)b;
    t->p[P_IC] = (int16_t)c;
    t->p[P_IMIX] = (int16_t)mix;
}
static void dm_sends(track_t *t, int32_t level, int32_t cho, int32_t dly, int32_t rev)
{
    t->p[P_LEVEL] = (int16_t)level;
    t->p[P_CHOR] = (int16_t)cho;
    t->p[P_DLY] = (int16_t)dly;
    t->p[P_REV] = (int16_t)rev;
}
/* up to 4 notes at step i, held `len` steps (TIE steps after it), velocity vel, flags (SF_ACCENT ..), a chance (0: 100 %) */
static void dm_notes(track_t *t, uint32_t i, const uint8_t *n, uint32_t nn, uint32_t len, uint32_t vel, uint32_t flags,
                     uint32_t chance)
{
    step_t *s = &t->step[i % NSTEP];
    uint32_t k;
    step_clear(s);
    for (k = 0; k < nn && k < 4u; k++)
        s->note[k] = n[k];
    s->n = (uint8_t)(nn < 4u ? nn : 4u);
    s->time = ST_NOTE;
    s->vel = (uint8_t)vel;
    s->flags = (uint8_t)flags;
    if (chance)
        step_set_chance(s, chance);
    for (k = 1; k < len && i + k < NSTEP; k++) {
        step_clear(&t->step[i + k]);
        t->step[i + k].time = ST_TIE;
    }
}
static void dm_note(track_t *t, uint32_t i, uint32_t note, uint32_t len, uint32_t vel, uint32_t flags, uint32_t chance)
{
    uint8_t n = (uint8_t)note;
    dm_notes(t, i, &n, 1u, len, vel, flags, chance);
}
/* drum hits at step i: lanes `hit`, those of `acc` accented, velocity vel, a chance (0: 100 %), a NUDGE (-8..7) */
static void dm_hit(track_t *t, uint32_t i, uint32_t hit, uint32_t acc, uint32_t vel, uint32_t chance, int32_t nudge)
{
    step_t *s = &t->step[i % NSTEP];
    step_clear(s);
    s->time = ST_NOTE;
    s->hit = (uint8_t)hit;
    s->acc = (uint8_t)(acc & hit);
    s->vel = (uint8_t)vel;
    if (chance)
        step_set_chance(s, chance);
    if (nudge)
        step_set_nudge(s, nudge);
}

/* the chords (4 notes each), bar by bar; the bass's roots */
static const uint8_t DM_AM_F_C_G[4][4] = {{57, 60, 64, 67}, {53, 57, 60, 64}, {55, 60, 64, 71}, {55, 59, 62, 64}};   /* Am7 Fmaj7 Cmaj7 G6 */
static const uint8_t DM_AM_F_C_G_ROOT[4] = {33, 29, 36, 31};                                                          /* A1 F1 C2 G1 */
static const uint8_t DM_DM_G_C_AM[4][4] = {{53, 57, 60, 64}, {53, 59, 64, 69}, {52, 55, 59, 62}, {55, 60, 64, 71}};   /* Dm9 G13 Cmaj9 Am9 */
static const uint8_t DM_DM_G_C_AM_ROOT[4] = {38, 31, 36, 33};                                                         /* D2 G1 C2 A1 */

/* NIGHT DRIVE: 86 BPM, a little swing. Octave bass, a held pad, a sparse neon lead, a crunchy lo-fi beat (2 bars) */
static void demo_night_drive(void)
{
    static const uint8_t BASS[6] = {0, 3, 6, 8, 11, 14}, OCT[6] = {0, 12, 0, 0, 12, 0};
    static const struct { uint8_t at, note, len; } LEAD[] = {
        {0, 76, 3}, {3, 74, 3}, {6, 72, 4}, {10, 69, 4},
        {20, 72, 2}, {22, 74, 2}, {24, 76, 6},
        {32, 79, 3}, {35, 76, 3}, {38, 74, 2}, {40, 72, 6},
        {48, 71, 4}, {52, 74, 6}};
    track_t *t;
    uint32_t b, k;
    t = &trk[0];                                       /* T1 DRIVE BASS */
    dm_sound(t, 0, 18, 64);
    for (b = 0; b < 4u; b++)
        for (k = 0; k < NELEM(BASS); k++)
            dm_note(t, b * 16u + BASS[k], DM_AM_F_C_G_ROOT[b] + OCT[k], 2, BASS[k] % 8u ? 84 : 104,
                    BASS[k] % 8u ? 0u : SF_ACCENT, 0);
    t = &trk[1];                                       /* T2 WAVE PAD */
    dm_sound(t, 0, 13, 64);
    for (b = 0; b < 4u; b++)
        dm_notes(t, b * 16u, DM_AM_F_C_G[b], 4, 14, 80, 0, 0);
    dm_sends(t, 92, 70, 20, 80);
    t = &trk[2];                                       /* T3 NEON LEAD */
    dm_sound(t, 0, 15, 64);
    for (k = 0; k < NELEM(LEAD); k++)
        dm_note(t, LEAD[k].at, LEAD[k].note, LEAD[k].len, 90, 0, 0);
    dm_sends(t, 88, 30, 64, 50);
    t = &trk[3];                                       /* T4 DRUM: the 80 kit, crushed */
    dm_sound(t, ENGI_DRUM, 0, 32);
    t->p[P_E0] = DK_80;
    for (b = 0; b < 2u; b++) {
        uint32_t o = b * 16u;
        dm_hit(t, o + 0, DM_K | DM_CH, DM_K, 96, 0, 0);
        dm_hit(t, o + 2, DM_CH, 0, 70, 80, 0);
        dm_hit(t, o + 4, DM_S | DM_CH, DM_S, 96, 0, 0);
        dm_hit(t, o + 6, DM_CH, 0, 72, 0, 0);
        dm_hit(t, o + 8, b ? DM_CH : DM_K | DM_CH, DM_K, 90, 0, 0);
        dm_hit(t, o + 10, b ? DM_K | DM_CH : DM_CH, 0, 72, b ? 0 : 80, 0);
        dm_hit(t, o + 12, b ? DM_S | DM_CP | DM_CH : DM_S | DM_CH, DM_S | DM_CP, 96, 0, 0);
        dm_hit(t, o + 14, DM_CH, 0, 70, 0, 0);
        dm_hit(t, o + 15, b ? DM_RIM : DM_OH, 0, 60, 60, 0);
    }
    dm_hit(t, 7, DM_K, 0, 60, 0, 0);                   /* the ghost kicks */
    dm_hit(t, 11, DM_K, 0, 80, 0, 0);
    dm_hit(t, 19, DM_K, 0, 70, 0, 0);
    dm_hit(t, 25, DM_K, 0, 76, 0, 0);
    dm_insert(t, IT_CRUSH, 72, 80, 90, 70);
    dm_sends(t, 100, 0, 0, 30);
    song.g[G_BPM] = 86;
    song.g[G_SWING] = 30;
    song.g[G_RTYPE] = 2;                               /* HALL */
}

/* VHS DREAMS: 76 BPM, lazy swing. Sub bass, warbly electric piano 9ths (a tape-wobble chorus), plucks that come and go,
 * a dusty beat with late snares (2 bars; its QUANTIZE OFF plays the nudges) */
static void demo_vhs_dreams(void)
{
    static const struct { uint8_t at, note, chance; } PLK[] = {
        {0, 72, 0}, {3, 76, 0}, {6, 79, 70}, {8, 81, 0}, {11, 79, 60}, {14, 76, 0},
        {16, 74, 0}, {19, 72, 70}, {22, 69, 0}, {24, 72, 0}, {27, 76, 50}, {30, 74, 0}};
    track_t *t;
    uint32_t b, k;
    t = &trk[0];                                       /* T1 SUB BASS */
    dm_sound(t, 0, 7, 64);
    for (b = 0; b < 4u; b++) {
        uint32_t r = DM_DM_G_C_AM_ROOT[b];
        dm_note(t, b * 16u, r, 7, 104, SF_ACCENT, 0);
        dm_note(t, b * 16u + 10u, r, 2, 84, 0, 0);
        dm_note(t, b * 16u + 12u, r + 7u, 3, 80, 0, 0);
    }
    t = &trk[1];                                       /* T2 FM6 TINE EP, wobbling */
    dm_sound(t, ENGI_FM6, 0, 64);
    for (b = 0; b < 4u; b++) {
        dm_notes(t, b * 16u, DM_DM_G_C_AM[b], 4, 5, 86, 0, 0);
        dm_notes(t, b * 16u + 6u, DM_DM_G_C_AM[b], 4, 2, 62, 0, 70);
        dm_notes(t, b * 16u + 10u, DM_DM_G_C_AM[b], 4, 4, 74, 0, 0);
    }
    dm_insert(t, IT_CHORUS, 18, 80, 30, 90);
    dm_sends(t, 96, 20, 24, 60);
    t = &trk[2];                                       /* T3 DREAM PLK, 32 steps against the 64: it drifts over the chords */
    dm_sound(t, 0, 16, 32);
    for (k = 0; k < NELEM(PLK); k++)
        dm_note(t, PLK[k].at, PLK[k].note, 1, 70, 0, PLK[k].chance);
    dm_sends(t, 84, 30, 70, 60);
    t = &trk[3];                                       /* T4 DRUM: the 77 kit, heavily crushed, snares late */
    dm_sound(t, ENGI_DRUM, 0, 32);
    t->p[P_E0] = DK_77;
    t->p[P_SQNT] = 0;
    for (b = 0; b < 2u; b++) {
        uint32_t o = b * 16u, s;
        for (s = 0; s < 16u; s += 2u)
            dm_hit(t, o + s, DM_CH, 0, s % 4u ? 56 : 72, s % 4u ? 85 : 0, 0);
        dm_hit(t, o + 0, DM_K | DM_CH, DM_K, 100, 0, 0);
        dm_hit(t, o + 4, DM_S | DM_CH, DM_S, 92, 0, 3);
        dm_hit(t, o + (b ? 8u : 7u), DM_K, 0, 84, 0, 0);
        dm_hit(t, o + 10, DM_K | DM_CH, 0, 80, 0, 0);
        dm_hit(t, o + 12, DM_S | DM_CH, DM_S, 92, 0, 3);
        dm_hit(t, o + 15, b ? DM_OH : DM_RIM, 0, 50, b ? 50 : 40, 0);
    }
    dm_insert(t, IT_CRUSH, 48, 56, 70, 80);
    dm_sends(t, 100, 0, 0, 24);
    song.g[G_BPM] = 76;
    song.g[G_SWING] = 45;
    song.g[G_RTYPE] = 0;                               /* ROOM */
}

/* NEON RAIN: 92 BPM, straight. Sixteenth octave bass, the pad, the chords arpeggiated up and down, a driving beat (1 bar) */
static void demo_neon_rain(void)
{
    static const uint8_t ARP[16] = {0, 1, 2, 3, 2, 1, 0, 1, 2, 3, 2, 1, 0, 1, 2, 3};
    track_t *t;
    uint32_t b, s;
    t = &trk[0];                                       /* T1 DRIVE BASS, sixteenths */
    dm_sound(t, 0, 18, 64);
    for (b = 0; b < 4u; b++)
        for (s = 0; s < 16u; s++)
            dm_note(t, b * 16u + s, DM_AM_F_C_G_ROOT[b] + (s & 1u ? 12u : 0u), 1, s & 1u ? 72 : 100,
                    s % 4u ? 0u : SF_ACCENT, 0);
    t = &trk[1];                                       /* T2 WAVE PAD, whole bars */
    dm_sound(t, 0, 13, 64);
    for (b = 0; b < 4u; b++)
        dm_notes(t, b * 16u, DM_AM_F_C_G[b], 4, 16, 72, 0, 0);
    dm_sends(t, 84, 70, 20, 80);
    t = &trk[2];                                       /* T3 ARP WAVE: each bar's chord, an octave up, up and down */
    dm_sound(t, 0, 17, 64);
    for (b = 0; b < 4u; b++)
        for (s = 0; s < 16u; s++)
            dm_note(t, b * 16u + s, DM_AM_F_C_G[b][ARP[s]] + 12u, 1, s % 4u ? 76 : 96, 0, 0);
    dm_sends(t, 80, 20, 60, 50);
    t = &trk[3];                                       /* T4 DRUM: the 80 kit, a light crush */
    dm_sound(t, ENGI_DRUM, 0, 16);
    t->p[P_E0] = DK_80;
    for (s = 0; s < 16u; s++)
        dm_hit(t, s, DM_CH, 0, s & 1u ? 50 : 76, s & 1u ? 50 : 0, 0);   /* (the off-sixteenths half the time) */
    dm_hit(t, 0, DM_K | DM_CH, DM_K, 100, 0, 0);
    dm_hit(t, 4, DM_S | DM_CP | DM_CH, DM_S | DM_CP, 96, 0, 0);
    dm_hit(t, 8, DM_K | DM_CH, DM_K, 100, 0, 0);
    dm_hit(t, 10, DM_K, 0, 80, 0, 0);
    dm_hit(t, 12, DM_S | DM_CP | DM_CH, DM_S | DM_CP, 96, 0, 0);
    dm_hit(t, 14, DM_OH, 0, 70, 0, 0);
    dm_insert(t, IT_CRUSH, 96, 110, 110, 40);
    dm_sends(t, 100, 0, 0, 30);
    song.g[G_BPM] = 92;
    song.g[G_SWING] = 12;
    song.g[G_RTYPE] = 2;                               /* HALL */
}

static int demo_load(uint32_t d)
{
    uint32_t k;
    d %= NDEMOS;
    if (project_new())                                 /* a new project (the transport stopped, no steps, no automation) */
        return 1;
    undo_depth++;                                      /* (the loads take no undo copy: a project load takes none) */
    if (d == 0u)
        demo_night_drive();
    else if (d == 1u)
        demo_vhs_dreams();
    else
        demo_neon_rain();
    undo_depth--;
    undo.trk = 0;
    for (k = 0; k < NTRK; k++)
        pat_sig[k] = ~steps_sig(&trk[k]);              /* (the steps are the music's, as a project's) */
    song.sel = 0;
    str_cpy(proj_name, DEMO_NAME[d], PROJ_NAME_LEN + 1u);
    proj_kept_now();
    sync_reload = 1;
    ui.force = 1;
    transport_req = 1;                                 /* and play */
    ui_say("DEMO ", DEMO_NAME[d]);
    return 0;
}
