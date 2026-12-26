/* SPDX-License-Identifier: MPL-2.0 */
/* VASSEL as the app sees it; vassel.c is a unit of its own, compiled -O2. */
#pragma once
#include <stdint.h>
enum { VE_WORLD, VE_MUSIC, VE_LIFE, VE_ANOMALY, VE_JOURNEY, VE_BUSY, VE_VIEW };
enum { VM_SCALE, VM_VOICE, VM_LEN, VM_ROOM, VM_BREATH, VM_ARP, VM_REC, VM_SEQ, VM_SLEEP, VM_AIR, VM_PLAY, VM_HOLD, VM_STORY, VM_HOME, VM_LANG };
#define VS_BYTES 640u
typedef union { uint32_t w[VS_BYTES / 4u]; uint8_t b[VS_BYTES]; } vassel_save_t;   /* w: on a four-byte address. As bytes alone it was not, and the chip faulted on the first save */
/* where it wakes up, and what Thalassa remembers */
void vassel_begin(const vassel_save_t *s, uint32_t seed);   /* s 0: a first start */
void vassel_get(vassel_save_t *s);
void vassel_load(uint32_t cpu_pct);
void vassel_tick(void);                                     /* ~43 a second, main loop */
void vassel_render(int32_t *lr, uint32_t n, uint32_t gain_q12);   /* audio interrupt; 24-bit out */
void vassel_draw(uint16_t *page);                           /* 240 x 240, the panel's byte order */
void vassel_enc(uint32_t what, int32_t d);
void vassel_key(uint32_t k);
void vassel_held(uint32_t keys);
void vassel_note(uint32_t note, uint32_t vel);
void vassel_mode(uint32_t m);
void vassel_home(void);
void vassel_octave(int32_t d);
void vassel_say(const char *line);
void vassel_diag(const char *line);
int vassel_wake(void);                                      /* 1: it was asleep, and the touch only woke it */
int vassel_asleep(void);
uint32_t vassel_lamps(void);                                /* bit VM_*, 16 playing, 17 a page is up, 18 / 19 octave down / up */
int vassel_world(void);
int vassel_anomaly(void);
int vassel_memories(void);
int vassel_news(void);                                      /* 1, once: the last chapter has opened, or the language changed */
const char *vassel_tr(const char *s);
void vassel_mark(vassel_save_t *s);                         /* writes only that into a save */
int vassel_story(void);
const char *vassel_name(void);
