/* SPDX-License-Identifier: MPL-2.0 */
#include "plat.h"
#define POOL PLAT_POOL
#define SAFE() __asm__ volatile("" ::: "memory")
#define PX_OWN
#ifndef PLAT_HOST
void plat_yield(void);
#define YIELD() plat_yield()
#endif
#include "vassel.h"
#undef clamp
#include "sound.h"
#include "world.h"
#include "draw.h"
static volatile uint32_t awake;
static uint16_t lut[256];
#define VS_MAGIC 0x344C5356u             /* "VSL4" */
#define VS_MAGIC3 0x334C5356u            /* "VSL3", 0.3: the same record; its keys did not start in the pentatonic */
#define VS_MAGIC2 0x324C5356u            /* "VSL2", 0.2: three worlds */
#define VS_MAGIC1 0x314C5356u            /* "VSL1", 0.1: the same record without the air; its rooms were not the worlds' own */
typedef struct { uint32_t magic; int32_t jp; uint8_t world, music, life, anom, busy, view, scale, voice, len, room, breath, mi; int8_t oct; uint8_t air, flags, known; mot_t m[NM]; } rec_t;
_Static_assert(sizeof(rec_t) <= VS_BYTES, "the saved record fits");
_Static_assert(_Alignof(vassel_save_t) >= _Alignof(rec_t), "the saved record can be read where it lies");

void vassel_begin(const vassel_save_t *s, uint32_t seed)
{
    const rec_t *r = (const rec_t *)s;
    static const uint8_t was[3] = {DERIVA, NAVE, ABISMO};    /* the three worlds of 0.1 and 0.2 */
    int32_t i, a, b, c, ok, old, sev;
    sev = s && (r->magic == VS_MAGIC || r->magic == VS_MAGIC3);    /* seven chapters */
    ok = s && (sev || r->magic == VS_MAGIC1 || r->magic == VS_MAGIC2) && r->world < (sev ? NW : 3) && r->music <= 100 && r->life <= 100 && r->anom < 7 && r->busy < 6 && r->view < 3 && r->scale < 5
        && r->voice < 7 && r->len < 3 && r->room < 4 && r->breath < 3 && r->mi < NM && r->oct >= -1 && r->oct <= 1 && r->jp >= 0 && r->jp < 65536;
    old = ok && !sev;
    init_(ok ? old ? was[r->world] : r->world : CRYO, seed);
    if (ok) {
        S.jp = r->jp; S.music = r->music; S.life = r->life; S.anom = r->anom; S.busy = r->busy; S.view = r->view; S.scale = r->magic == VS_MAGIC ? r->scale : 0;
        S.voice = r->voice; S.len = r->len; S.room = r->room; S.breath = r->breath; S.oct = r->oct;
        if (r->magic != VS_MAGIC1) S.air = r->air % 3; else S.room = 3;
        room(S.room);
        for (i = 0; i < NM; i++) { M[i] = r->m[i]; if (M[i].n < 0 || M[i].n > 6 || M[i].src < 0 || M[i].src >= (old ? 3 : NW)) M[i].n = 0;
            if (old && M[i].n) M[i].src = was[M[i].src];
            for (a = 0; a < 6; a++) { M[i].nt[a] = (int16_t)CL(M[i].nt[a], 30, 103); M[i].gap[a] = (int16_t)CL(M[i].gap[a], 0, 400); }
            if (M[i].n) mc = i + 1; }
        mi = r->mi;
        if (!old) { S.deep = r->flags & 1; S.ren = r->flags >> 2 & 1; known = r->known; if (r->flags & 24) eng = r->flags >> 4 & 1; if (r->flags & 2) { S.seq = 1; stjp(); } }
    }
    for (i = 0; i < 256; i++) { uint32_t v; tone(i, &a, &b, &c); v = (uint32_t)((a >> 3) << 11 | (b >> 2) << 5 | c >> 3); lut[i] = (uint16_t)(v >> 8 | v << 8); }
    awake = 1;
}
void vassel_get(vassel_save_t *s)
{
    rec_t *r = (rec_t *)s; uint32_t i;
    for (i = 0; i < VS_BYTES; i++) s->b[i] = 0;
    r->magic = VS_MAGIC; r->jp = S.jp; r->world = (uint8_t)(pend >= 0 ? pend : S.world); r->music = (uint8_t)S.music; r->life = (uint8_t)S.life; r->anom = (uint8_t)S.anom;
    r->busy = (uint8_t)S.busy; r->view = (uint8_t)S.view; r->scale = (uint8_t)S.scale; r->voice = (uint8_t)S.voice; r->len = (uint8_t)S.len; r->room = (uint8_t)S.room;
    r->breath = (uint8_t)S.breath; r->oct = (int8_t)S.oct; r->mi = (uint8_t)mi; r->air = (uint8_t)S.air;
    r->flags = (uint8_t)((S.deep != 0) | (S.seq != 0) << 1 | (S.ren != 0) << 2 | (eng ? 16 : 8)); r->known = (uint8_t)(known > 255 ? 255 : known);
    for (i = 0; i < NM; i++) r->m[i] = M[i];
}
void vassel_tick(void) { tick(); }
void vassel_load(uint32_t pct)            /* a busy chip plays fewer notes at once, never a broken sound */
{
    if (pct > 80u && vcap > 7) vcap--;
    else if (pct < 60u && vcap < NV) vcap++;
}
void vassel_render(int32_t *lr, uint32_t n, uint32_t gain)
{
    static int32_t g;                    /* glides to MASTER: turning it does not click */
    uint32_t i;
    if (!awake || n != BLK) { for (i = 0; i < 2u * n; i++) lr[i] = 0; return; }
    render();
    for (i = 0; i < n; i++) {
        g += ((int32_t)(gain << 8) - g) >> 8;
        lr[2 * i] = OUT[2 * i] * (g >> 8) >> 4;
        lr[2 * i + 1] = OUT[2 * i + 1] * (g >> 8) >> 4;
    }
}
void vassel_draw(uint16_t *p)
{
    uint32_t i;
    px = (u8 *)p + W * W;                /* tones in the upper half; colouring forward never overtakes them */
    draw8();
    for (i = 0; i < W * W; i++) p[i] = lut[px[i]];
}
void vassel_enc(uint32_t w, int32_t d) { enc((int32_t)w, d); }
void vassel_key(uint32_t k) { key((int32_t)k); }
void vassel_held(uint32_t k) { kmask = k; }
void vassel_note(uint32_t n, uint32_t v) { playnote((int32_t)n, (int32_t)v * 2); }
void vassel_mode(uint32_t m) { mode((int32_t)m); }
void vassel_home(void) { page = (page + 1) % 3; idle = 0; }
void vassel_octave(int32_t d) { S.oct = CL(S.oct + d, -1, 1); num(rob, S.oct); show("OCTAVA", rob); }
void vassel_say(const char *s) { show("VASSEL", s); }
void vassel_diag(const char *s) { diag = s; }
int vassel_wake(void) { return wake(); }
int vassel_asleep(void) { return nap && mast < 200; }
uint32_t vassel_lamps(void)
{
    return (uint32_t)((S.arp != 0) << VM_ARP | (S.rec != 0) << VM_REC | (S.seq != 0) << VM_SEQ | (S.sleep > 0) << VM_SLEEP | (S.play != 0) << 16
                      | (page != 0) << 17 | (S.oct < 0) << 18 | (S.oct > 0) << 19);
}
int vassel_world(void) { return pend >= 0 ? pend : S.world; }
int vassel_anomaly(void) { return S.anom; }
int vassel_memories(void) { int32_t i, k = 0; for (i = 0; i < NM; i++) k += M[i].n > 0 && M[i].user; return k; }
const char *vassel_name(void) { return tr(wname(pend >= 0 ? pend : S.world)); }
int vassel_news(void) { int n = news; news = 0; return n; }
void vassel_mark(vassel_save_t *s) { rec_t *r = (rec_t *)s; if (r->magic != VS_MAGIC) vassel_get(s); r->flags = (uint8_t)((r->flags & ~24) | (S.deep != 0) | (eng ? 16 : 8)); }
const char *vassel_tr(const char *s) { return tr(s); }
int vassel_story(void) { return S.seq; }
