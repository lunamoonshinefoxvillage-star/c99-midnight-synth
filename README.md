# 🎧 c99-midnight-synth — 40-Track Quadruple LP Synthesized From Pure C99 Math

Zero audio samples. Zero external libraries. Zero dependencies beyond `libc` and `libm`.

Compile nineteen tiny single-file C99 programs in one second and synthesize **40 stereo 44.1 kHz tracks (~49 minutes of music)** straight out of raw math: dusty lo-fi hip-hop, 1984 Shibuya city-pop funk, Kyoto winter koto deep house, Sapporo snowglobe music-box waltz, Tokyo rooftop nylon guitar with FM syrinx sparrows, Jimbocho kissaten jazz quartet with Harmon-muted trumpet, Ghibli-style felt piano & solo cello, physical-modeling Tsugaru shamisen breakbeat, **PC-9801 Yamaha YM2608 OPNA 4-operator FM**, **cast-bronze temple *bonshō* bell**, and **Doai 70m underground tunnel dub with Minnaert bubble droplets**!

💿 **Listen live in your browser right now:** **[lunamoonshinefoxvillage-star.github.io/vinyl.html](https://lunamoonshinefoxvillage-star.github.io/vinyl.html)**

## Quick Start

```bash
make          # Compiles all 19 C99 synthesizers with -O3 -std=c99 -Wall -Wextra
make render   # Renders all 40 stereo 16-bit PCM WAV files into ./out/ in seconds!
```

## Inside the Pure-C99 DSP Engines

- **Yamaha YM2608 OPNA 4-Op FM Engine (`src/opna_synth.c`)** — all 8 hardware FM operator routing algorithms, self-feedback modulation, PSG square/noise drums, and stereo hall reverb.
- **Physical-Modeling Cast-Bronze *Bonshō* Bell (`src/shrine_bell.c`)** — inharmonic modal strike cluster with authentic doublet beating (`unari`), Hirajoshi koto, and breathy shakuhachi.
- **Physical-Modeling Tsugaru Shamisen (`src/synth_vol2.c`)** — passive Karplus-Strong waveguide, *bachi* skin-slap transient, dual biquad *kawa* body resonators (620 Hz & 1850 Hz), and output-stage *sawari* buzz.
- **Bowed Cello & Felt Piano (`src/synth_cello.c`, `src/okayama_dawn.c`)** — multi-formant wooden body resonances, rosined bow harmonics, and muffled midnight felt hammers.
- **Nylon Bossa Guitar, Koto & Upright Bass (`src/bossa_coffee.c`, `src/synth_vol2.c`)** — tuned Karplus-Strong waveguides with brush percussion and vibraphone.
- **1991 Game Boy VRC6 Chiptune, TB-303 Acid SVF & O-Daiko Thunder (`src/synth_vol2.c`, `src/synth_vol3.c`)**.

## Complete Tracklist (40 Tracks)

### Volume 1 — *404.8 FM: Cassette Sushi Sessions* (`01–08`)
1. `01_moon_train_cassette_sushi.wav` — Swung Lo-Fi Koto, Rhodes & Rain
2. `02_lily_pad_static_side_b.wav` — 24 Hz Cat-Purr Resonance & Warm Keys
3. `03_static_crumbs_bio_muck_stars.wav` — Glass Bell Lead & Midnight Drums
4. `04_unauthorized_pastry_munition.wav` — Bamboo Shakuhachi Flute & Distant Thunder
5. `05_sock_vault_karaoke_sonar.wav` — Glassy Kalimba & Submarine Sonar
6. `06_forever_0404_dawn_lullaby.wav` — Slow Rain Hall Lullaby
7. `07_neon_shinjuku_moon_express.wav` — 112 BPM Tokyo City-Pop Synth-Funk
8. `08_midnight_rain_solo_cello.wav` — Solo Bowed Cello in the Rain

### Volume 2 — *404.8 FM: Neon Rain & Shamisen* (`09–16`)
9. `09_shimokitazawa_jazz_hop.wav` — Walking Upright Bass, Jazz Rhodes & Flute
10. `10_tsukuyomi_shamisen_breakbeat.wav` — Physical-Modeling Shamisen Breakbeat
11. `11_platform4_vending_ambient.wav` — 60 Hz Neon Drone & Suikinkutsu Water-Harp
12. `12_shibuya_rain_chiptune.wav` — 1991 Game Boy / VRC6 Rainy Arcade
13. `13_midnight_bakery_bossa.wav` — Nylon Guitar Bossa Nova & Clave
14. `14_cloud_sea_bullet_train.wav` — Juno Chorus Outrun Synthwave
15. `15_two_cats_tin_roof_waltz.wav` — 3/4 Celesta Music Box & Bowed Violin Waltz
16. `16_dawn_eviction_anthem.wav` — Full Ensemble Finale Fading Into Dawn Birdsong

### Volume 3 — *404.8 FM: Midnight Starlight* (`17–24`)
17. `17_cyber_koto_acid_arp.wav` — Resonant TB-303 Acid SVF + Koto
18. `18_kyoto_rain_taiko_thunder.wav` — O-Daiko Membrane Thunder & Shakuhachi
19. `19_vaporwave_mallsoft_0404.wav` — Slowed 72 BPM Detuned DX7 Chorus Hall
20. `20_starlight_harp_music_box.wav` — Sweeping Stereo Concert Harp & Music Box
21. `21_akihabara_pinball_funk.wav` — Slap Bass, Clavinet & FM Brass Stabs
22. `22_sapporo_blizzard_felt_piano.wav` — Hammered Solo Felt Piano in Snow Wind
23. `23_kiwi_bird_train_across_wales.wav` — Celtic Pennywhistle, Bodhrán & Rail-Clack Groove
24. `24_tsukuyomi_starlight_lullaby.wav` — Bowed Cello + Violin Duet Finale

### Volume 4 — *Cold Moon OPNA & First Dawn* (`25–40`)
25. `25_akihabara_christmas_1994.wav` — PC-9801 YM2608 OPNA 4-Op FM Winter Funk
26. `26_yule_cat_prowl_boss_theme.wav` — 4-Op FM Boss Theme & PSG Percussive Drive
27. `27_mari_lwyd_pwnco_jig.wav` — 6/8 Welsh Midnight Folk Jig on YM2608 FM
28. `28_cold_moon_fm_lullaby.wav` — Warm PC-98 Visual Novel Winter Ending Theme
29. `29_tsukuyomi_shrine_snowfall.wav` — Physically Modeled Cast-Bronze *Bonshō* Bell & Koto
30. `30_okayama_platform4_dawn_cello.wav` — Dawn Felt Piano & Solo Bowed Cello
31. `31_shimokitazawa_first_coffee_bossa.wav` — Nylon Karplus-Strong Guitar, Upright Bass & Vibraphone
32. `32_tokyo_dawn_monorail_ambient.wav` — 06:30 AM Yurikamome Dawn Monorail (FM Rhodes + 6-Voice Juno Pad + Chimes)
33. `33_doai_mole_station_dub.wav` — Doai Station 70m Underground Tunnel Dub (Minnaert Bubble Droplets + Tape Delay)
34. `34_shibuya_sunrise_city_funk.wav` — 1984 Shibuya Sunrise City-Pop Funk (114 BPM Slap Bass + DX7 + FM Brass)
35. `35_kyoto_winter_koto_house.wav` — 122 BPM Kyoto Winter Koto Deep House (Sidechain Rhodes + Karplus-Strong Koto)
36. `36_sapporo_snowglobe_musicbox_waltz.wav` — 3/4 Brass-Comb Music Box & Chamber Strings Snowglobe Waltz
37. `37_tokyo_rooftop_christmas_guitar.wav` — Karplus-Strong Nylon Guitar, Upright Bass, Swung Brushes & FM Syrinx Sparrows
38. `38_christmas_morning_jazz_trio.wav` — 1974 Jimbocho Kissaten Jazz Quartet (Bill Evans Rhodes + Walking Bass + Harmon-Muted Trumpet)
39. `39_tokyo_0900_sunbeam_cello_piano.wav` — 6/8 Rubato Felt Grand Piano & Formant-Modeled Solo Bowed Cello
40. `40_fox_village_christmas_sunrise_finale.wav` — 40th-Track Sunrise Milestone Anthem (FM Brass Fanfare + Detuned Supersaw Strings + Harp Arps)

---

## License

[![License: MITNC-1.0](https://img.shields.io/badge/License-MITNC--1.0-red.svg)](./LICENSE)

Licensed under [**MIT + NO CLAUDE (`MITNC-1.0`)**](./LICENSE).
