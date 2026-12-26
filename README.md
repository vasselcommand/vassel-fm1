# VASSEL for the FM-1

![SIREN, a face made of lines, on the FM-1's screen](docs/img/screen.png)

An interactive ambient album for the M-VAVE FM-1. It tells one story in seven chapters: CRYO-7, DRIFT, VASSEL_01, SURFACE, ABYSS, SIREN and RETURN?. The music is composed while you listen: let it run and the story moves on, or play along, and the ocean keeps your notes and brings them back changed. It never sounds the same way twice.

Wander through the chapters with PRESETS, or press SEQ to travel through the whole story in about 38 minutes. There is no beat.

**[Play it in the browser](https://vasselcommand.github.io/vassel-fm1/play/)** · **[Install it](https://vasselcommand.github.io/vassel-fm1/install/)** · Control map: [English](docs/vassel-controls.pdf), [español](docs/vassel-controles-es.pdf) · [Instagram](https://www.instagram.com/vassel_mission/)

![Six of the seven chapters](docs/img/chapters.png)

## Controls

| Control | Press or turn | Hold |
|---|---|---|
| PRESETS / ALGORITHM / SELECT | chapter / view / how busy | |
| KNOB 1 / 2 / 3 / 4 | music / small sounds / anomaly / move through the chapter | |
| PLAY | start, or fade to silence | stay at this point |
| SEQ | the story from the start, or off | the story from here |
| SEL | keys: pentatonic, scale, chord, progression, free | |
| EDIT / ENV | whose voice you play / note length | |
| FX | the space | the air: off, soft, full |
| LFO / ARP | breathing / your keys keep playing | |
| REC / GLO | it brings back your phrases more / sleep timer | |
| HOME | status, then the log | English or Spanish |
| SAVE | wake up here next time, with its memories | |

RETURN? opens at the bottom of ABYSS. Play 24 notes or more along the way and it becomes REBIRTH?.

## Before you install

- **Back up first.** VASSEL can't read what other firmwares saved, and it can overwrite it: with SAVE, and by itself when a chapter opens or you change the language.
- VASSEL makes all its sound in code. It carries no samples.
- It runs on both FM-1 flash chips (`0x856014` and `0xB36014`).
- To leave it, install another firmware or the official V15 as usual. If an FM-1 ever fails to start, hold OCT− while switching it on and install again.
- Versions below 1.0 are betas.

## Build

`sh build.sh --release 0.8` makes `app/build/vassel-0.8.fwsc`. It needs JieLi's toolchain and AC79 SDK (`base/README.md`). `sh build.sh --host` makes the simulator: `mkdir out`, then `app/build/host/vassel_host app/tests/vassel.txt out`.

`app/sound.h` is the music, `app/world.h` the story and the panel, `app/draw.h` the picture, `app/words.h` the English text. `app/vassel.c` and `app/app.c` connect them to the FM-1. `base/` is an unchanged copy of fm1-base with felucca-bsp. The identity is `FM-1_63` and the version.

## Licence and credits

The code, with the lines of text it shows, is [MPL-2.0](LICENSE). The wider VASSEL story, its characters, name and logo belong to David Sánchez de Mingo and are not part of that licence. The same goes for the illustrations in `docs/art`. A changed version needs a name of its own.

Built on [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal and [felucca-bsp](https://github.com/hugelton/felucca-bsp) by Leo Kuroshita (Hügelton Instruments); see `base/CREDITS.md` and `base/NOTICE`. Lettering: Share Tech by Carrois Apostrophe ([OFL](docs/fonts/OFL.txt)); on the website, [osifont](https://github.com/hikikomori82/osifont) (GPL with font exception).

Unofficial firmware, without warranty. Not affiliated with M-VAVE.
