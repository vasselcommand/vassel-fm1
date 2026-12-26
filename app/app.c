/* SPDX-License-Identifier: MPL-2.0 */
/* VASSEL on the FM-1's panel. The music is sound.h, the story world.h, the picture draw.h.
 *   PRESETS world   ALGORITHM view   SELECT how busy   K1 music   K2 small sounds   K3 anomaly   K4 the journey
 *   HOME scene / status / log (held: language)   PLAY starts and stops (held: stays here)   FX held: the air   SEQ the story (held: from here)   SAVE wakes up here, with its memories   the rest: vassel.h VM_* */
#include "vassel.h"
static vassel_save_t set;
static uint8_t have;
static volatile uint32_t panicked;
#define NQ_ 16u                          /* notes that came in by MIDI, interrupt -> main loop */
static volatile uint8_t nq[NQ_][2];
static volatile uint32_t nq_w, nq_r;

void app_render(int32_t *lr, uint32_t n, uint32_t gain)
{
    uint32_t pkt, i;
    int port;
    while (plat_midi_in(&pkt, &port))
        if ((pkt >> 8 & 0xF0u) == 0x90u && pkt >> 24 && nq_w - nq_r < NQ_) {
            nq[nq_w % NQ_][0] = (uint8_t)(pkt >> 16 & 0x7Fu);
            nq[nq_w % NQ_][1] = (uint8_t)(pkt >> 24);
            nq_w++;
        }
    if (panicked) { for (i = 0; i < 2u * n; i++) lr[i] = 0; return; }
    vassel_render(lr, n, gain);
}
void app_panic(void) { panicked = 1; }
void app_init(void) { have = plat_store_load(OBJ_SETTINGS, &set, sizeof set) == (int)sizeof set; panicked = 0; }

static struct { uint32_t keys, btn, tick_ms, acc, shown, pic, eat, pt, ft, st, ht; uint8_t begun; } ui;
static char *put(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }
static char *putn(char *p, uint32_t v)
{
    char t[11]; int n = 0;
    do t[n++] = (char)('0' + v % 10u); while (v /= 10u);
    while (n) *p++ = t[--n];
    *p = 0;
    return p;
}
void app_say(const char *a, const char *b)
{
    static char t[2][24]; static uint32_t k; uint32_t n = 0;
    k ^= 1u;
    a = vassel_tr(a);
    while (a && *a && n < 22u) t[k][n++] = *a++;
    if (b && *b && n < 21u) { t[k][n++] = ' '; while (*b && n < 22u) t[k][n++] = *b++; }
    t[k][n] = 0;
    vassel_say(t[k]);
    if (ann_on()) ann_say(t[k], 0, ANN_NOW);
}

/* a button with two jobs: let go soon for the first, held for the second */
static uint32_t two(uint32_t btn, uint32_t down, uint32_t b, uint32_t t, uint32_t tap, uint32_t held)
{
    uint32_t now = plat_ms() | 1u;
    if (down >> b & 1u) return now;
    if (!t) return 0;
    if (!(btn >> b & 1u)) { vassel_mode(tap); return 0; }
    if (now - t > 600u) { vassel_mode(held); return 0; }
    return t;
}

static void input(void)
{
    static const uint8_t WHAT[NE] = {VE_BUSY, VE_VIEW, VE_WORLD, VE_MUSIC, VE_LIFE, VE_ANOMALY, VE_JOURNEY};
    static const uint8_t MB[9] = {B_SEL, B_EDIT, B_ENV, B_FX, B_LFO, B_ARP, B_REC, B_SEQ, B_GLO};
    uint32_t keys = plat_keys(), btn = plat_buttons(), k, down = btn & ~ui.btn, hit = keys & ~ui.keys, l, lit;
    int32_t e[NE], any = 0;
    if (!ui.begun) return;
    for (k = 0; k < NE; k++) { e[k] = plat_enc((int)k); any |= e[k]; }
    if ((down || hit || any) && vassel_wake()) { down = hit = 0; for (k = 0; k < NE; k++) e[k] = 0; }   /* the first touch only wakes it */
    vassel_held(keys);
    for (k = 0; k < NKEYS; k++) if (hit >> k & 1u) vassel_key(k);
    while (nq_r != nq_w) { vassel_wake(); vassel_note(nq[nq_r % NQ_][0], nq[nq_r % NQ_][1]); nq_r++; }
    for (k = 0; k < NE; k++) if (e[k]) { vassel_enc(WHAT[k], e[k]); if (k == EN_PRESET && ann_on()) ann_say(vassel_name(), 0, ANN_NOW); }
    for (k = 0; k < 9u; k++) if (down >> MB[k] & 1u && k != VM_ROOM && k != VM_SEQ) vassel_mode(k);
    ui.pt = two(btn, down, B_PLAY, ui.pt, VM_PLAY, VM_HOLD);
    ui.ft = two(btn, down, B_FX, ui.ft, VM_ROOM, VM_AIR);
    ui.ht = two(btn, down, B_HOME, ui.ht, VM_HOME, VM_LANG);
    ui.st = two(btn, down, B_SEQ, ui.st, VM_SEQ, VM_STORY);
    if (down >> B_OCTDN & 1u) vassel_octave(-1);
    if (down >> B_OCTUP & 1u) vassel_octave(1);
    if (down >> B_SAVE & 1u) {
        vassel_get(&set);
        app_say(plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0 ? "GUARDADO" : "NO SE PUDO GUARDAR", "");
    }
    ui.keys = keys;
    ui.btn = btn;
    l = vassel_lamps(); lit = btn;
    for (k = 0; k < 9u; k++) if (l >> k & 1u) lit |= 1u << MB[k];
    if (l >> 16 & 1u) lit |= 1u << B_PLAY;
    if (l >> 17 & 1u) lit |= 1u << B_HOME;
    if (l >> 18 & 1u) lit |= 1u << B_OCTDN;
    if (l >> 19 & 1u) lit |= 1u << B_OCTUP;
    if (vassel_asleep()) { plat_glow(0); plat_leds(0, 0); }
    else { plat_glow(1); plat_leds(lit, keys); }
}
void app_input_only(void) { input(); }

void app_ui_init(void)
{
    vassel_begin(have ? &set : 0, plat_ticks24() | 1u);
    ui.keys = plat_keys(); ui.btn = plat_buttons(); ui.tick_ms = plat_ms(); ui.acc = 0; ui.shown = 0; ui.begun = 1;
}
void app_frame(void)
{
    static char dg[40];
    uint32_t now = plat_ms();
    char *p;
    input();
    ui.acc += (now - ui.tick_ms) * 43u;
    ui.tick_ms = now;
    if (ui.acc > 9000u) ui.acc = 9000u;  /* a slow picture never makes the journey hurry */
    while (ui.acc >= 1000u) { ui.acc -= 1000u; vassel_tick(); }
    if (vassel_news()) { if (!have) vassel_get(&set); vassel_mark(&set); if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) have = 1; }   /* the way back stays open */
    if (now - ui.shown >= 50u) {         /* up to 20 pictures a second */
        ui.shown = now;
        if (now - ui.eat > 300u) { ui.eat = now; vassel_load((uint32_t)plat_cpu_pct()); }
        p = put(dg, "CPU "); p = putn(p, plat_cpu_pct()); p = put(p, "  +"); p = putn(p, plat_xruns()); p = put(p, "  "); p = putn(p, ui.pic); put(p, " MS");
        vassel_diag(dg);
        cv_begin(240, 240, C_BLACK);
        vassel_draw(cv_px);
        cv_blit(0, 0);
        ui.pic = plat_ms() - now;
    }
    if (ann_on() && ann_where()) ann_say(vassel_name(), 0, ANN_NOW);
    ann_tick(now);
}
#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "world")) *got = vassel_world();
    else if (!strcmp(what, "anomaly")) *got = vassel_anomaly();
    else if (!strcmp(what, "memories")) *got = vassel_memories();
    else if (!strcmp(what, "story")) *got = vassel_story();
    else if (!strcmp(what, "lamps")) *got = (int)vassel_lamps();
    else return 0;
    return 1;
}
#endif
