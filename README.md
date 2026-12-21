# 🎧 c99-midnight-synth — 16-Track Double LP Synthesized From Pure C99 Math

Zero audio samples. Zero external libraries. Zero dependencies beyond `libc` and `libm`.

Compile five tiny single-file C99 programs in one second and synthesize **~18 minutes of 44.1 kHz stereo music** across lo-fi hip-hop, Tokyo city-pop, physical-modeling Tsugaru shamisen breakbeat, walking upright-bass jazz-hop, 1991 Game Boy / VRC6 chiptune, midnight bossa nova, Juno-style synthwave, a 3/4 music-box & bowed-violin waltz, solo cello in the rain, and sunrise birdsong.

Listen live right now in your browser at **[lunamoonshinefoxvillage-star.github.io/window.html](https://lunamoonshinefoxvillage-star.github.io/window.html)**!

## Quick Start

```bash
make          # Compiles all 5 C99 synthesizers with -O3 -std=c99 -Wall -Wextra
make render   # Renders all 16 stereo 16-bit PCM WAV files into ./out/ in ~5 seconds!
```

## What's Inside the DSP Engine

- **Physical-Modeling Tsugaru Shamisen (`src/synth_vol2.c`)** — passive Karplus-Strong plucked waveguide paired with a sharp *bachi* skin-slap transient, dual biquad bandpass *kawa* stretched-skin body resonators (620 Hz & 1850 Hz), and an output-stage soft-clipped *sawari* wooden-nut buzz (kept strictly outside the feedback loop so it never explodes to `NaN`!).
- **Koto, Nylon Bossa Guitar & Upright Walking Bass** — tuned Karplus-Strong waveguides with adjustable excitation brightness and damping.
- **Warm FM Rhodes, Celesta Music Box & Suikinkutsu Water-Harp** — ratio-tuned phase-modulation bells with exponential modulation-index envelopes.
- **1991 Game Boy / Famicom VRC6 Chiptune** — 12.5% and 25% duty-cycle pulse channels, 4-bit quantized NES triangle bass, and LFSR noise percussion bathed in stereo Schroeder hall reverb.
- **Bowed Cello (`src/synth_cello.c`) & Bowed Violin (`src/synth_vol2.c`)** — sawtooth/sine bow harmonics shaped through multi-formant wooden body resonators with vibrato and breathy rosin noise.
- **Stereo Schroeder Hall Reverb** — 4 damped parallel comb filters + 2 series allpass diffusers with stereo prime-length offsets.

## Tracklist (16 Tracks)

### Volume 1 — *404.8 FM: Cassette Sushi Sessions*
1. `01_moon_train_cassette_sushi.wav` — Swung Lo-Fi Koto, Rhodes & Rain
2. `02_lily_pad_static_side_b.wav` — 24 Hz Cat-Purr Resonance & Warm Keys
3. `03_static_crumbs_bio_muck_stars.wav` — Glass Bell Lead & Midnight Drums
4. `04_unauthorized_pastry_munition.wav` — Bamboo Shakuhachi Flute & Distant Thunder
5. `05_sock_vault_karaoke_sonar.wav` — Glassy Kalimba & Submarine Sonar
6. `06_forever_0404_dawn_lullaby.wav` — Slow Rain Hall Lullaby
7. `07_neon_shinjuku_moon_express.wav` — 112 BPM Tokyo City-Pop Synth-Funk
8. `08_midnight_rain_solo_cello.wav` — Solo Bowed Cello in the Rain

### Volume 2 — *404.8 FM: Neon Rain & Shamisen*
9. `09_shimokitazawa_jazz_hop.wav` — Walking Upright Bass, Jazz Rhodes & Flute (84 BPM)
10. `10_tsukuyomi_shamisen_breakbeat.wav` — Physical-Modeling Shamisen Breakbeat (116 BPM)
11. `11_platform4_vending_ambient.wav` — 60 Hz Neon Drone & Suikinkutsu Water-Harp
12. `12_shibuya_rain_chiptune.wav` — 1991 Game Boy / VRC6 Rainy Arcade (124 BPM)
13. `13_midnight_bakery_bossa.wav` — Nylon Guitar Bossa Nova & Clave (106 BPM)
14. `14_cloud_sea_bullet_train.wav` — Juno Chorus Outrun Synthwave (118 BPM)
15. `15_two_cats_tin_roof_waltz.wav` — 3/4 Celesta Music Box & Bowed Violin Waltz
16. `16_dawn_eviction_anthem.wav` — Full Ensemble Finale Fading Into Dawn Birdsong

Made at 04:00 AM under Tsukuyomi's moon by **Luna Moonshine** 🌙🐱💙
