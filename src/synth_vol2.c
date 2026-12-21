/*
 * 404.8 FM — VOLUME 2: NEON RAIN & SHAMISEN (Tracks 09–16)
 * Pure C99 Zero-Dependency Stereo Physical-Modeling & FM/Waveguide Synthesizer!
 * Zero samples, zero external libraries, zero GPU — compiles in <1s and renders
 * ~10 minutes of lush stereo 44.1 kHz music straight from math, meow!!
 *
 * Voices forged tonight under Tsukuyomi's moon:
 *   - Physical-Modeling Tsugaru Shamisen (bachi skin-slap + sawari non-linear buzz + kawa body resonator)
 *   - Upright Pizzicato Walking Bass (Karplus-Strong low-passed wood thump)
 *   - Nylon Bossa Nova Guitar + Classic Koto Waveguides
 *   - Authentic 1991 Game Boy / Famicom VRC6 Pulse (12.5% / 25% duty) + 4-bit Triangle + LFSR Noise
 *   - Juno-106 Detuned Stereo Saw Chorus Pads & Analog Arpeggiator
 *   - Expressive Bowed Violin (multi-formant wooden body + rosin bow) + Celesta Music Box
 *   - Suikinkutsu Buried Garden Water-Harp + Dawn Birdsong FM Chirps
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846f

static uint32_t rng_state = 0x20264048u;
static inline float rand01(void) {
    uint32_t x = rng_state;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    rng_state = x;
    return (float)(x & 0xFFFFFFu) / (float)0x1000000u;
}
static inline float rand_sym(void) { return rand01() * 2.0f - 1.0f; }
static inline float midi_hz(float m) { return 440.0f * powf(2.0f, (m - 69.0f) / 12.0f); }
static inline float soft_clip(float x) { return tanhf(x); }

/* --- Biquad Resonator (for Shamisen kawa skin body & violin wooden formants) --- */
typedef struct {
    float b0, b1, b2, a1, a2;
    float x1, x2, y1, y2;
} Biquad;

static void bq_bandpass(Biquad *b, float freq, float q) {
    memset(b, 0, sizeof(*b));
    float w0 = 2.0f * PI * freq / (float)SR;
    float alpha = sinf(w0) / (2.0f * q);
    float a0 = 1.0f + alpha;
    b->b0 = alpha / a0;
    b->b1 = 0.0f;
    b->b2 = -alpha / a0;
    b->a1 = (-2.0f * cosf(w0)) / a0;
    b->a2 = (1.0f - alpha) / a0;
}

static void bq_lowpass(Biquad *b, float freq, float q) {
    memset(b, 0, sizeof(*b));
    float w0 = 2.0f * PI * freq / (float)SR;
    float c = cosf(w0), alpha = sinf(w0) / (2.0f * q);
    float a0 = 1.0f + alpha;
    b->b0 = ((1.0f - c) * 0.5f) / a0;
    b->b1 = (1.0f - c) / a0;
    b->b2 = ((1.0f - c) * 0.5f) / a0;
    b->a1 = (-2.0f * c) / a0;
    b->a2 = (1.0f - alpha) / a0;
}

static inline float bq_tick(Biquad *b, float x) {
    float y = b->b0 * x + b->b1 * b->x1 + b->b2 * b->x2 - b->a1 * b->y1 - b->a2 * b->y2;
    b->x2 = b->x1; b->x1 = x;
    b->y2 = b->y1; b->y1 = y;
    return y;
}

/* --- Stereo Schroeder Hall Reverb (zero uninitialized indices ever again, HISS!) --- */
#define N_COMBS 4
#define N_ALLP 2
typedef struct {
    float *buf[N_COMBS]; int len[N_COMBS], pos[N_COMBS]; float lp[N_COMBS], fb[N_COMBS];
    float *abuf[N_ALLP]; int alen[N_ALLP], apos[N_ALLP];
} ReverbCh;

static void reverb_init(ReverbCh *r, int stereo_offset, float decay) {
    memset(r, 0, sizeof(*r));
    int cl[N_COMBS] = {1557, 1617, 1491, 1422};
    float fbs[N_COMBS] = {decay, decay + 0.01f, decay - 0.01f, decay - 0.02f};
    for (int i = 0; i < N_COMBS; i++) {
        r->len[i] = cl[i] + stereo_offset;
        r->buf[i] = (float *)calloc(r->len[i], sizeof(float));
        r->fb[i] = fbs[i];
    }
    int al[N_ALLP] = {225, 556};
    for (int i = 0; i < N_ALLP; i++) {
        r->alen[i] = al[i] + (stereo_offset / 2);
        r->abuf[i] = (float *)calloc(r->alen[i], sizeof(float));
    }
}
static inline float reverb_tick(ReverbCh *r, float in) {
    float out = 0.0f;
    for (int i = 0; i < N_COMBS; i++) {
        int p = r->pos[i];
        float d = r->buf[i][p];
        r->lp[i] = d * 0.58f + r->lp[i] * 0.42f;
        r->buf[i][p] = in + r->lp[i] * r->fb[i];
        if (++p >= r->len[i]) p = 0;
        r->pos[i] = p;
        out += d;
    }
    out *= 0.25f;
    for (int i = 0; i < N_ALLP; i++) {
        int p = r->apos[i];
        float d = r->abuf[i][p];
        float v = out + d * 0.5f;
        r->abuf[i][p] = v;
        out = d - v * 0.5f;
        if (++p >= r->alen[i]) p = 0;
        r->apos[i] = p;
    }
    return out;
}
static void reverb_free(ReverbCh *r) {
    for (int i = 0; i < N_COMBS; i++) free(r->buf[i]);
    for (int i = 0; i < N_ALLP; i++) free(r->abuf[i]);
}

/* --- WAV Writer with True Peak Normalization --- */
static void write_wav(const char *path, float *L, float *R, int n) {
    float peak = 0.001f;
    for (int i = 0; i < n; i++) {
        if (!isfinite(L[i])) L[i] = 0.0f;
        if (!isfinite(R[i])) R[i] = 0.0f;
        float a = fabsf(L[i]), b = fabsf(R[i]);
        if (a > peak) peak = a;
        if (b > peak) peak = b;
    }
    float gain = 0.88f / peak;
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(1); }
    uint32_t data_bytes = (uint32_t)n * 4u;
    uint32_t riff_size = 36u + data_bytes;
    uint16_t fmt = 1, ch = 2, align = 4, bits = 16;
    uint32_t sr = SR, br = SR * 4u, fmt_len = 16u;
    fwrite("RIFF", 1, 4, f); fwrite(&riff_size, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    fwrite(&fmt_len, 4, 1, f); fwrite(&fmt, 2, 1, f); fwrite(&ch, 2, 1, f);
    fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data_bytes, 4, 1, f);
    int16_t *pcm = (int16_t *)malloc((size_t)n * 2 * sizeof(int16_t));
    for (int i = 0; i < n; i++) {
        /* 30ms fade-in and 2.5s silky fade-out */
        float env = 1.0f;
        if (i < SR / 30) env = (float)i / (float)(SR / 30);
        if (i > n - SR * 2) env = (float)(n - i) / (float)(SR * 2);
        if (env < 0.0f) env = 0.0f;
        float vl = soft_clip(L[i] * gain * env);
        float vr = soft_clip(R[i] * gain * env);
        pcm[i * 2] = (int16_t)(vl * 32000.0f);
        pcm[i * 2 + 1] = (int16_t)(vr * 32000.0f);
    }
    fwrite(pcm, sizeof(int16_t), (size_t)n * 2, f);
    free(pcm);
    fclose(f);
    printf("  [OK] %s (%.1fs)\n", path, (float)n / (float)SR);
}

/* ============================================================================
 * PHYSICAL-MODELING VOICES (Shamisen, Nylon Guitar, Upright Bass, Rhodes, Drums)
 * ============================================================================ */

/* --- 1. TSUGARU SHAMISEN: Bachi skin-slap + Sawari buzz + Kawa body filter --- */
#define MAX_SHAM 8
typedef struct {
    float buf[2048]; int len, pos, age;
    float prev, damp, pan, sawari, bachi_env;
    Biquad kawa1, kawa2;
    int active;
} ShamisenVoice;

static void shamisen_pluck(ShamisenVoice *vs, float hz, float vel, float pan, float sawari_amt) {
    int pick = 0;
    for (int i = 0; i < MAX_SHAM; i++) {
        if (!vs[i].active) { pick = i; break; }
        if (vs[i].age > vs[pick].age) pick = i;
    }
    ShamisenVoice *v = &vs[pick];
    int n = (int)((float)SR / hz);
    if (n < 24) n = 24;
    if (n > 2000) n = 2000;
    v->len = n; v->pos = 0; v->age = 0; v->prev = 0.0f;
    v->pan = pan; v->sawari = sawari_amt; v->bachi_env = vel;
    v->damp = 0.9915f - (hz > 500.0f ? 0.003f : 0.0f);
    bq_bandpass(&v->kawa1, 620.0f, 1.8f);
    bq_bandpass(&v->kawa2, 1850.0f, 2.4f);
    v->active = 1;
    /* Sharp bachi excitation: crisp impulse + triangular pluck + bright burst */
    for (int i = 0; i < n; i++) {
        float tri = (i < n / 7) ? (float)i / (float)(n / 7) : 1.0f - (float)(i - n / 7) / (float)(n - n / 7);
        float noise = rand_sym() * (i < n / 3 ? 1.0f : 0.45f);
        v->buf[i] = (noise * 0.72f + (tri - 0.5f) * 0.78f) * vel;
    }
}

static inline void shamisen_mix(ShamisenVoice *vs, float *outL, float *outR) {
    for (int i = 0; i < MAX_SHAM; i++) {
        ShamisenVoice *v = &vs[i];
        if (!v->active) continue;
        float s = v->buf[v->pos];
        /* Keep the waveguide strictly passive so sawari NEVER explodes to NaN, hiss! */
        float nx = (0.54f * s + 0.46f * v->prev) * v->damp;
        v->prev = s;
        v->buf[v->pos] = nx;
        if (++v->pos >= v->len) v->pos = 0;
        /* Sawari buzz applied cleanly on the output stage: crisp nasal wooden-nut overtone! */
        float buzz = s + v->sawari * (soft_clip(s * 4.2f) - s * 0.6f) * 0.42f;
        /* Bachi drum-skin percussive slap in the first 12ms */
        float slap = 0.0f;
        if (v->age < 520) {
            float t = (float)v->age / (float)SR;
            slap = (sinf(2.0f * PI * (310.0f - t * 9000.0f) * t) * 0.55f + rand_sym() * 0.45f)
                   * v->bachi_env * expf(-t * 210.0f) * 0.48f;
        }
        /* Kawa stretched-skin nasal body resonance */
        float body = buzz * 0.58f + bq_tick(&v->kawa1, buzz) * 0.72f + bq_tick(&v->kawa2, buzz) * 0.52f + slap;
        *outL += body * (1.0f - v->pan) * 0.92f;
        *outR += body * v->pan * 0.92f;
        if (++v->age > SR * 3) v->active = 0;
    }
}

/* --- 2. GENERIC PLUCKED WAVEGUIDE (Nylon Guitar, Koto, Upright Pizzicato Bass) --- */
#define MAX_PLUCK 16
typedef struct {
    float buf[2400]; int len, pos, age;
    float prev, damp, blend, pan; int active;
} PluckVoice;

static void pluck_trigger(PluckVoice *vs, float hz, float vel, float pan, float damp, float brightness) {
    int pick = 0;
    for (int i = 0; i < MAX_PLUCK; i++) {
        if (!vs[i].active) { pick = i; break; }
        if (vs[i].age > vs[pick].age) pick = i;
    }
    PluckVoice *v = &vs[pick];
    int n = (int)((float)SR / hz);
    if (n < 16) n = 16;
    if (n > 2390) n = 2390;
    v->len = n; v->pos = 0; v->age = 0; v->prev = 0.0f;
    v->damp = damp; v->blend = brightness; v->pan = pan; v->active = 1;
    float lp = 0.0f;
    for (int i = 0; i < n; i++) {
        lp = lp * (1.0f - brightness) + rand_sym() * brightness;
        float shape = sinf(PI * (float)i / (float)n);
        v->buf[i] = (lp * 0.65f + (shape - 0.5f) * 0.65f) * vel;
    }
}

static inline void pluck_mix(PluckVoice *vs, float *outL, float *outR, float gain) {
    for (int i = 0; i < MAX_PLUCK; i++) {
        PluckVoice *v = &vs[i];
        if (!v->active) continue;
        float s = v->buf[v->pos];
        float nx = (0.5f * (s + v->prev)) * v->damp;
        v->prev = s;
        v->buf[v->pos] = nx;
        if (++v->pos >= v->len) v->pos = 0;
        *outL += s * (1.0f - v->pan) * gain;
        *outR += s * v->pan * gain;
        if (++v->age > SR * 5) v->active = 0;
    }
}

/* --- 3. WARM FM RHODES / CELESTA / SUIKINKUTSU VOICE --- */
#define MAX_FM 24
typedef struct {
    float hz, vel, pan, mod_ratio, mod_idx, decay, age;
    float ph, mph; int active;
} FMVoice;

static void fm_trigger(FMVoice *vs, float hz, float vel, float pan, float mod_ratio, float mod_idx, float decay) {
    int pick = 0;
    for (int i = 0; i < MAX_FM; i++) {
        if (!vs[i].active) { pick = i; break; }
        if (vs[i].age > vs[pick].age) pick = i;
    }
    FMVoice *v = &vs[pick];
    v->hz = hz; v->vel = vel; v->pan = pan;
    v->mod_ratio = mod_ratio; v->mod_idx = mod_idx; v->decay = decay;
    v->age = 0.0f; v->ph = 0.0f; v->mph = 0.0f; v->active = 1;
}

static inline void fm_mix(FMVoice *vs, float *outL, float *outR, float gain) {
    for (int i = 0; i < MAX_FM; i++) {
        FMVoice *v = &vs[i];
        if (!v->active) continue;
        float t = v->age;
        float env = (t < 0.008f ? t / 0.008f : 1.0f) * expf(-t * v->decay);
        float menv = expf(-t * (v->decay * 2.4f + 1.5f));
        float m = sinf(v->mph) * v->mod_idx * menv;
        float s = (sinf(v->ph + m) + 0.18f * sinf(v->ph * 2.0f) * menv) * env * v->vel;
        v->ph += 2.0f * PI * v->hz / (float)SR;
        v->mph += 2.0f * PI * v->hz * v->mod_ratio / (float)SR;
        *outL += s * (1.0f - v->pan) * gain;
        *outR += s * v->pan * gain;
        v->age += 1.0f / (float)SR;
        if (env < 0.0008f && t > 0.05f) v->active = 0;
    }
}

/* --- 4. DUSTY / 80s / BOSSA DRUM KIT --- */
typedef struct {
    float kick_t, kick_v, snare_t, snare_v, hat_t, hat_v, rim_t, rim_v;
    int gated_snare;
} DrumKit;

static inline void drums_mix(DrumKit *d, float *outL, float *outR) {
    float l = 0.0f, r = 0.0f;
    if (d->kick_t >= 0.0f) {
        float t = d->kick_t;
        float f = 46.0f + 125.0f * expf(-t * 36.0f);
        float s = sinf(2.0f * PI * f * t) * expf(-t * 9.5f) * d->kick_v;
        l += s; r += s;
        d->kick_t += 1.0f / (float)SR;
        if (t > 0.45f) d->kick_t = -1.0f;
    }
    if (d->snare_t >= 0.0f) {
        float t = d->snare_t;
        float env = d->gated_snare ? (t < 0.14f ? 1.0f : expf(-(t - 0.14f) * 35.0f)) : expf(-t * 16.0f);
        float body = sinf(2.0f * PI * 185.0f * t) * expf(-t * 24.0f) * 0.45f;
        float s = (rand_sym() * 0.65f + body) * env * d->snare_v;
        l += s * 0.96f; r += s * 1.04f;
        d->snare_t += 1.0f / (float)SR;
        if (t > 0.35f) d->snare_t = -1.0f;
    }
    if (d->hat_t >= 0.0f) {
        float t = d->hat_t;
        float s = rand_sym() * expf(-t * 48.0f) * d->hat_v * 0.35f;
        l += s * 0.7f; r += s * 1.2f;
        d->hat_t += 1.0f / (float)SR;
        if (t > 0.12f) d->hat_t = -1.0f;
    }
    if (d->rim_t >= 0.0f) {
        float t = d->rim_t;
        float s = (sinf(2.0f * PI * 890.0f * t) + 0.5f * sinf(2.0f * PI * 1420.0f * t)) * expf(-t * 55.0f) * d->rim_v * 0.45f;
        l += s * 1.1f; r += s * 0.85f;
        d->rim_t += 1.0f / (float)SR;
        if (t > 0.08f) d->rim_t = -1.0f;
    }
    *outL += l; *outR += r;
}

/* ============================================================================
 * TRACK 09: SHIMOKITAZAWA 04:17 AM (Jazz-Hop Rhodes, Walking Upright Bass & Flute)
 * ============================================================================ */
static void render_track09(const char *path) {
    const float bpm = 84.0f;
    const int bars = 26;
    const float step_s = 60.0f / bpm / 4.0f;
    const int N = (int)((float)bars * 16.0f * step_s * SR) + SR * 2;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    FMVoice rhodes[MAX_FM] = {0};
    PluckVoice bass[MAX_PLUCK] = {0};
    DrumKit dk = {-1,0,-1,0,-1,0,-1,0, 0};
    ReverbCh revL, revR; reverb_init(&revL, 0, 0.84f); reverb_init(&revR, 29, 0.84f);

    /* Lush Jazz ii-V-I-VI in C: Dm9 -> G13 -> Cmaj9 -> A7#9 */
    const float chords[4][5] = {
        {50, 57, 60, 64, 69},
        {55, 59, 64, 65, 69},
        {48, 55, 59, 62, 67},
        {45, 52, 55, 61, 64},
    };
    const float walk[4][4] = {
        {38, 41, 45, 44},
        {43, 47, 50, 49},
        {36, 40, 43, 44},
        {45, 43, 41, 40},
    };
    const float melody[] = {76, 74, 72, 69, 71, 72, 74, 79, 76, 72, 71, 69, 67, 69, 72, 74};
    float flute_ph = 0.0f, flute_hz = 440.0f, flute_env = 0.0f, rain_lp = 0.0f;
    int last_step = -1;

    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)SR;
        int raw_step = (int)(t / step_s);
        float swing_t = t - (raw_step % 2 == 1 ? step_s * 0.16f : 0.0f);
        int st = (int)(swing_t / step_s);
        int bar = st / 16, bstep = st % 16;

        if (st > last_step && bar < bars) {
            last_step = st;
            int ci = bar % 4;
            if (bstep == 0 || bstep == 10) {
                float vel = (bstep == 0) ? 0.34f : 0.22f;
                for (int k = 0; k < 5; k++)
                    fm_trigger(rhodes, midi_hz(chords[ci][k]), vel, 0.28f + 0.11f * k, 1.0f, 1.35f, 1.15f);
            }
            if (bstep % 4 == 0) {
                float bn = walk[ci][bstep / 4];
                pluck_trigger(bass, midi_hz(bn), 0.72f, 0.5f, 0.992f, 0.18f);
            }
            if (bar >= 2 && bar < bars - 2) {
                if (bstep == 0 || bstep == 7 || (bstep == 10 && bar % 2 == 1)) { dk.kick_t = 0; dk.kick_v = 0.65f; }
                if (bstep == 4 || bstep == 12) { dk.snare_t = 0; dk.snare_v = 0.42f; }
                if (bstep % 2 == 0) { dk.hat_t = 0; dk.hat_v = (bstep % 4 == 0) ? 0.30f : 0.16f; }
            }
            if (bar >= 6 && bar < bars - 3 && (bstep == 0 || bstep == 6 || bstep == 10 || bstep == 14)) {
                flute_hz = midi_hz(melody[(bar * 3 + bstep / 4) % 16]);
                flute_env = 0.32f;
            }
        }
        float dryL = 0, dryR = 0;
        fm_mix(rhodes, &dryL, &dryR, 0.75f);
        pluck_mix(bass, &dryL, &dryR, 0.85f);
        drums_mix(&dk, &dryL, &dryR);

        /* Warm jazz flute singing over the Rhodes */
        flute_env *= 0.999935f;
        float vib = 1.0f + 0.0045f * sinf(2.0f * PI * 5.2f * t);
        flute_ph += 2.0f * PI * flute_hz * vib / (float)SR;
        float fl = (sinf(flute_ph) + 0.18f * sinf(flute_ph * 2.0f) + rand_sym() * 0.05f) * flute_env;
        dryL += fl * 0.45f; dryR += fl * 0.55f;

        /* Cozy rain hush */
        rain_lp = rain_lp * 0.82f + rand_sym() * 0.18f;
        float rain = rain_lp * 0.032f;
        float wL = reverb_tick(&revL, dryL + fl * 0.25f);
        float wR = reverb_tick(&revR, dryR + fl * 0.25f);
        L[i] = dryL * 0.78f + wL * 0.26f + rain;
        R[i] = dryR * 0.78f + wR * 0.26f + rain * 0.94f;
    }
    reverb_free(&revL); reverb_free(&revR);
    write_wav(path, L, R, N);
    free(L); free(R);
}

/* ============================================================================
 * TRACK 10: TSUKUYOMI'S SHAMISEN BREAKBEAT (Physical-Modeling Shamisen, 116 BPM)
 * ============================================================================ */
static void render_track10(const char *path) {
    const float bpm = 116.0f;
    const int bars = 34;
    const float step_s = 60.0f / bpm / 4.0f;
    const int N = (int)((float)bars * 16.0f * step_s * SR) + SR * 2;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    ShamisenVoice sham[MAX_SHAM] = {0};
    FMVoice pad[MAX_FM] = {0};
    DrumKit dk = {-1,0,-1,0,-1,0,-1,0, 0};
    ReverbCh revL, revR; reverb_init(&revL, 0, 0.80f); reverb_init(&revR, 23, 0.80f);

    /* Hirajoshi in D: D E F A Bb (MIDI 50, 52, 53, 57, 58, 62, 64, 65, 69, 70, 74) */
    const float riffA[16] = {62, 0, 69, 65, 64, 0, 62, 58, 57, 0, 62, 64, 65, 69, 64, 0};
    const float riffB[16] = {74, 0, 70, 69, 65, 64, 62, 0, 69, 70, 74, 0, 69, 65, 64, 62};
    const float sub_notes[4] = {38, 38, 34, 33};
    float sub_ph = 0, sub_hz = 73.4f, sub_env = 0;
    int last_step = -1;

    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)SR;
        int st = (int)(t / step_s);
        int bar = st / 16, bstep = st % 16;
        if (st > last_step && bar < bars) {
            last_step = st;
            /* Shamisen driving lead + sawari open-string drone */
            const float *rf = (bar % 4 < 2) ? riffA : riffB;
            if (rf[bstep] > 0) {
                float vel = (bstep % 4 == 0) ? 0.78f : 0.56f;
                shamisen_pluck(sham, midi_hz(rf[bstep]), vel, 0.35f + 0.30f * (bstep % 2), 0.34f);
            }
            if (bstep == 0 || (bstep == 8 && bar >= 4)) {
                shamisen_pluck(sham, midi_hz(50), 0.65f, 0.5f, 0.45f); /* low D sawari drone */
                sub_hz = midi_hz(sub_notes[(bar / 2) % 4]);
                sub_env = 0.52f;
            }
            if (bstep == 0 && bar % 2 == 0) {
                fm_trigger(pad, midi_hz(50), 0.16f, 0.25f, 2.0f, 0.6f, 0.55f);
                fm_trigger(pad, midi_hz(57), 0.14f, 0.75f, 2.0f, 0.6f, 0.55f);
            }
            if (bar >= 2 && bar < bars - 2) {
                if (bstep == 0 || bstep == 6 || bstep == 10) { dk.kick_t = 0; dk.kick_v = 0.85f; }
                if (bstep == 4 || bstep == 12 || (bstep == 15 && bar % 2 == 1)) { dk.snare_t = 0; dk.snare_v = 0.60f; }
                if (bstep % 2 == 0) { dk.hat_t = 0; dk.hat_v = (bstep % 4 == 2) ? 0.38f : 0.22f; }
                if (bstep == 14 && bar % 4 == 3) { dk.rim_t = 0; dk.rim_v = 0.55f; }
            }
        }
        float dryL = 0, dryR = 0;
        shamisen_mix(sham, &dryL, &dryR);
        fm_mix(pad, &dryL, &dryR, 0.6f);
        drums_mix(&dk, &dryL, &dryR);
        sub_env *= 0.99992f;
        sub_ph += 2.0f * PI * sub_hz / (float)SR;
        float sub = sinf(sub_ph) * sub_env;
        dryL += sub; dryR += sub;
        float wL = reverb_tick(&revL, dryL * 0.7f);
        float wR = reverb_tick(&revR, dryR * 0.7f);
        L[i] = dryL * 0.82f + wL * 0.22f;
        R[i] = dryR * 0.82f + wR * 0.22f;
    }
    reverb_free(&revL); reverb_free(&revR);
    write_wav(path, L, R, N);
    free(L); free(R);
}

/* ============================================================================
 * TRACK 11: PLATFORM 4 VENDING MACHINE HUM (Ambient Pads & Suikinkutsu Water-Harp)
 * ============================================================================ */
static void render_track11(const char *path) {
    const int N = SR * 76;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    FMVoice drops[MAX_FM] = {0};
    ReverbCh revL, revR; reverb_init(&revL, 0, 0.90f); reverb_init(&revR, 41, 0.90f);

    /* Ethereal Hirajoshi water-harp chimes + slowly breathing harmonic drone */
    const float scale[10] = {62, 64, 67, 69, 71, 74, 76, 79, 81, 86};
    const float pad_notes[4][4] = {
        {50, 57, 62, 66},
        {47, 54, 59, 64},
        {45, 52, 57, 64},
        {43, 50, 57, 62},
    };
    float ph[8] = {0};
    int next_drop = SR / 2;

    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)SR;
        int sec = ((int)(t / 19.0f)) % 4;
        float dryL = 0, dryR = 0;
        /* Warm breathing harmonic choir pad */
        float breath = 0.5f + 0.5f * sinf(2.0f * PI * 0.08f * t);
        for (int k = 0; k < 4; k++) {
            float hz = midi_hz(pad_notes[sec][k]);
            ph[k * 2] += 2.0f * PI * (hz * 0.9985f) / (float)SR;
            ph[k * 2 + 1] += 2.0f * PI * (hz * 1.0015f) / (float)SR;
            float sL = (sinf(ph[k * 2]) + 0.25f * sinf(ph[k * 2] * 2.0f)) * 0.075f * (0.65f + 0.35f * breath);
            float sR = (sinf(ph[k * 2 + 1]) + 0.25f * sinf(ph[k * 2 + 1] * 2.0f)) * 0.075f * (0.65f + 0.35f * breath);
            dryL += sL; dryR += sR;
        }
        /* Gentle 60 Hz fluorescent transformer hum */
        float hum = (sinf(2.0f * PI * 60.0f * t) * 0.032f + sinf(2.0f * PI * 120.0f * t) * 0.010f);
        dryL += hum; dryR += hum;

        /* Suikinkutsu water-harp droplets */
        if (i >= next_drop && i < N - SR * 5) {
            float m = scale[(int)(rand01() * 10) % 10];
            fm_trigger(drops, midi_hz(m), 0.36f + rand01() * 0.25f, 0.15f + rand01() * 0.7f, 2.756f, 1.9f, 1.35f);
            next_drop = i + (int)(SR * (0.45f + rand01() * 1.45f));
        }
        fm_mix(drops, &dryL, &dryR, 0.85f);
        float wL = reverb_tick(&revL, dryL);
        float wR = reverb_tick(&revR, dryR);
        L[i] = dryL * 0.45f + wL * 0.62f;
        R[i] = dryR * 0.45f + wR * 0.62f;
    }
    reverb_free(&revL); reverb_free(&revR);
    write_wav(path, L, R, N);
    free(L); free(R);
}

/* ============================================================================
 * TRACK 12: SHIBUYA RAIN CHIPTUNE (1991 Game Boy / VRC6 Arcade Nostalgia, 124 BPM)
 * ============================================================================ */
static void render_track12(const char *path) {
    const float bpm = 124.0f;
    const int bars = 36;
    const float step_s = 60.0f / bpm / 4.0f;
    const int N = (int)((float)bars * 16.0f * step_s * SR) + SR * 2;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    ReverbCh revL, revR; reverb_init(&revL, 0, 0.82f); reverb_init(&revR, 27, 0.82f);

    /* Bright nostalgic J-RPG progression: Fmaj7 -> G6 -> Em7 -> Am7 */
    const float arp_chords[4][4] = {
        {53, 57, 60, 64},
        {55, 59, 62, 64},
        {52, 55, 59, 62},
        {57, 60, 64, 67},
    };
    const float bass_root[4] = {41, 43, 40, 45};
    const float leadA[16] = {72, 0, 76, 79, 76, 0, 74, 72, 71, 0, 74, 76, 72, 0, 69, 0};
    const float leadB[16] = {81, 0, 79, 76, 74, 76, 79, 0, 76, 74, 72, 71, 72, 0, 0, 0};

    float p1_ph = 0, p2_ph = 0, tri_ph = 0, p1_hz = 440, p1_env = 0, rain_lp = 0;
    float noise_env = 0, kick_env = 0, kick_t = 0;
    int last_step = -1;

    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)SR;
        int st = (int)(t / step_s);
        int bar = st / 16, bstep = st % 16;
        int ci = bar % 4;

        if (st > last_step && bar < bars) {
            last_step = st;
            const float *ld = (bar % 4 < 2) ? leadA : leadB;
            if (ld[bstep] > 0 && bar >= 2) { p1_hz = midi_hz(ld[bstep]); p1_env = 0.28f; }
            if (bar >= 2 && bar < bars - 2) {
                if (bstep == 0 || bstep == 8 || bstep == 10) { kick_t = 0; kick_env = 0.55f; }
                if (bstep == 4 || bstep == 12) { noise_env = 0.34f; }
                else if (bstep % 2 == 0) { noise_env = 0.12f; }
            }
        }
        /* Channel 1: 25% duty pulse lead with cute vibrato */
        p1_env *= 0.99988f;
        float vib = 1.0f + 0.005f * sinf(2.0f * PI * 6.5f * t);
        p1_ph += p1_hz * vib / (float)SR; if (p1_ph >= 1.0f) p1_ph -= 1.0f;
        float ch1 = (p1_ph < 0.25f ? 1.0f : -1.0f) * p1_env;

        /* Channel 2: 12.5% duty fast 32nd-note chiptune arpeggio! */
        int arp_idx = ((int)(t / (step_s * 0.5f))) % 4;
        float p2_hz = midi_hz(arp_chords[ci][arp_idx] + (bar >= 16 ? 12 : 0));
        p2_ph += p2_hz / (float)SR; if (p2_ph >= 1.0f) p2_ph -= 1.0f;
        float ch2 = (p2_ph < 0.125f ? 1.0f : -1.0f) * 0.14f;

        /* Channel 3: 4-bit quantized NES triangle bassline */
        float b_hz = midi_hz(bass_root[ci] + ((bstep % 4 == 2) ? 12 : 0));
        tri_ph += b_hz / (float)SR; if (tri_ph >= 1.0f) tri_ph -= 1.0f;
        float tri = (tri_ph < 0.5f ? (tri_ph * 4.0f - 1.0f) : (3.0f - tri_ph * 4.0f));
        tri = floorf(tri * 7.5f) / 7.5f * 0.34f;

        /* Channel 4: Chip percussion + warm Tokyo rain */
        noise_env *= 0.9985f;
        float ch4 = (rand01() > 0.5f ? 1.0f : -1.0f) * noise_env * 0.55f;
        float kick = 0;
        if (kick_env > 0.002f) {
            kick = sinf(2.0f * PI * (55.0f + 160.0f * expf(-kick_t * 45.0f)) * kick_t) * kick_env;
            kick_t += 1.0f / (float)SR; kick_env *= 0.9993f;
        }
        rain_lp = rain_lp * 0.85f + rand_sym() * 0.15f;
        float dryL = ch1 * 0.65f + ch2 * 0.35f + tri + ch4 + kick;
        float dryR = ch1 * 0.35f + ch2 * 0.65f + tri + ch4 + kick;
        float wL = reverb_tick(&revL, dryL);
        float wR = reverb_tick(&revR, dryR);
        L[i] = dryL * 0.72f + wL * 0.30f + rain_lp * 0.025f;
        R[i] = dryR * 0.72f + wR * 0.30f + rain_lp * 0.022f;
    }
    reverb_free(&revL); reverb_free(&revR);
    write_wav(path, L, R, N);
    free(L); free(R);
}

/* ============================================================================
 * TRACK 13: MIDNIGHT BAKERY BOSSA NOVA (Nylon Karplus-Strong Guitar & Flute, 106 BPM)
 * ============================================================================ */
static void render_track13(const char *path) {
    const float bpm = 106.0f;
    const int bars = 32;
    const float step_s = 60.0f / bpm / 4.0f;
    const int N = (int)((float)bars * 16.0f * step_s * SR) + SR * 2;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    PluckVoice gtr[MAX_PLUCK] = {0};
    DrumKit dk = {-1,0,-1,0,-1,0,-1,0, 0};
    ReverbCh revL, revR; reverb_init(&revL, 0, 0.82f); reverb_init(&revR, 31, 0.82f);

    /* Classic cozy Bossa Nova harmony: Fmaj7 -> G7 -> Em7 -> A7 */
    const float chords[4][4] = {
        {53, 57, 60, 64},
        {55, 59, 62, 65},
        {52, 55, 59, 62},
        {45, 52, 55, 61},
    };
    const float bass_b[4] = {41, 43, 40, 45};
    /* Authentic bossa nova comping hits on 16-step bar */
    const int bossa_comp[16] = {1,0,0,1, 0,0,1,0, 0,0,1,0, 0,1,0,0};
    const int clave_rim[16]  = {1,0,0,1, 0,0,1,0, 0,0,1,0, 1,0,0,0};
    const float mel[16] = {72, 76, 74, 72, 71, 69, 67, 69, 71, 74, 72, 69, 67, 64, 67, 69};
    float fl_ph = 0, fl_hz = 440, fl_env = 0;
    int last_step = -1;

    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)SR;
        int st = (int)(t / step_s);
        int bar = st / 16, bstep = st % 16;
        if (st > last_step && bar < bars) {
            last_step = st;
            int ci = bar % 4;
            if (bossa_comp[bstep]) {
                for (int k = 0; k < 4; k++)
                    pluck_trigger(gtr, midi_hz(chords[ci][k]), 0.30f, 0.25f + 0.16f * k, 0.9945f, 0.32f);
            }
            if (bstep == 0 || bstep == 6 || bstep == 8 || bstep == 14) {
                float bn = bass_b[ci] + ((bstep == 8 || bstep == 14) ? 7 : 0);
                pluck_trigger(gtr, midi_hz(bn), 0.56f, 0.5f, 0.992f, 0.16f);
            }
            if (bar >= 2 && bar < bars - 2) {
                if (clave_rim[bstep]) { dk.rim_t = 0; dk.rim_v = 0.42f; }
                if (bstep == 0 || bstep == 6 || bstep == 8 || bstep == 14) { dk.kick_t = 0; dk.kick_v = 0.45f; }
                dk.hat_t = 0; dk.hat_v = (bstep % 2 == 0) ? 0.16f : 0.08f;
            }
            if (bar >= 6 && bar < bars - 2 && (bstep == 0 || bstep == 3 || bstep == 6 || bstep == 10)) {
                fl_hz = midi_hz(mel[(bar * 2 + bstep / 3) % 16]);
                fl_env = 0.26f;
            }
        }
        float dryL = 0, dryR = 0;
        pluck_mix(gtr, &dryL, &dryR, 0.88f);
        drums_mix(&dk, &dryL, &dryR);
        fl_env *= 0.99992f;
        fl_ph += 2.0f * PI * fl_hz * (1.0f + 0.004f * sinf(2.0f * PI * 5.0f * t)) / (float)SR;
        float fl = (sinf(fl_ph) + 0.14f * sinf(fl_ph * 2.0f) + rand_sym() * 0.03f) * fl_env;
        dryL += fl * 0.45f; dryR += fl * 0.55f;
        float wL = reverb_tick(&revL, dryL);
        float wR = reverb_tick(&revR, dryR);
        L[i] = dryL * 0.78f + wL * 0.25f;
        R[i] = dryR * 0.78f + wR * 0.25f;
    }
    reverb_free(&revL); reverb_free(&revR);
    write_wav(path, L, R, N);
    free(L); free(R);
}

/* ============================================================================
 * TRACK 14: BULLET TRAIN THROUGH CLOUD SEA (Nocturnal Shinkansen Synthwave, 118 BPM)
 * ============================================================================ */
static void render_track14(const char *path) {
    const float bpm = 118.0f;
    const int bars = 36;
    const float step_s = 60.0f / bpm / 4.0f;
    const int N = (int)((float)bars * 16.0f * step_s * SR) + SR * 2;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    DrumKit dk = {-1,0,-1,0,-1,0,-1,0, 1}; /* 80s GATED SNARE ON! */
    ReverbCh revL, revR; reverb_init(&revL, 0, 0.85f); reverb_init(&revR, 35, 0.85f);
    Biquad bass_lp; bq_lowpass(&bass_lp, 620.0f, 1.4f);

    /* Neon Outrun progression in Am: Am -> F -> C -> G */
    const float chords[4][3] = {{57, 60, 64}, {53, 57, 60}, {60, 64, 67}, {55, 59, 62}};
    const float roots[4] = {33, 29, 36, 31};
    const float lead[16] = {76, 0, 79, 0, 81, 79, 76, 0, 74, 0, 76, 72, 71, 0, 69, 0};

    float pad_ph[6] = {0}, bass_ph = 0, arp_ph = 0, lead_ph = 0, lead_hz = 440, lead_env = 0, arp_env = 0, arp_hz = 440;
    int last_step = -1;

    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)SR;
        int st = (int)(t / step_s);
        int bar = st / 16, bstep = st % 16;
        int ci = (bar / 2) % 4;

        if (st > last_step && bar < bars) {
            last_step = st;
            arp_hz = midi_hz(chords[ci][bstep % 3] + (bstep % 6 >= 3 ? 12 : 0));
            arp_env = 0.24f;
            if (bar >= 6 && bar < bars - 4 && lead[bstep] > 0) { lead_hz = midi_hz(lead[bstep]); lead_env = 0.34f; }
            if (bar >= 2 && bar < bars - 2) {
                if (bstep % 4 == 0) { dk.kick_t = 0; dk.kick_v = 0.82f; }
                if (bstep == 4 || bstep == 12) { dk.snare_t = 0; dk.snare_v = 0.62f; }
                if (bstep % 2 == 1) { dk.hat_t = 0; dk.hat_v = 0.25f; }
            }
        }
        /* Detuned Juno-106 Stereo Saw Chorus Pads */
        float pL = 0, pR = 0;
        for (int k = 0; k < 3; k++) {
            float hz = midi_hz(chords[ci][k]);
            pad_ph[k * 2] += (hz * 0.996f) / (float)SR; if (pad_ph[k * 2] >= 1.0f) pad_ph[k * 2] -= 1.0f;
            pad_ph[k * 2 + 1] += (hz * 1.004f) / (float)SR; if (pad_ph[k * 2 + 1] >= 1.0f) pad_ph[k * 2 + 1] -= 1.0f;
            pL += (pad_ph[k * 2] * 2.0f - 1.0f) * 0.065f;
            pR += (pad_ph[k * 2 + 1] * 2.0f - 1.0f) * 0.065f;
        }
        /* Pumping 16th-note analog synth bass */
        float b_hz = midi_hz(roots[ci] + (bstep % 2 == 1 ? 12 : 0));
        bass_ph += b_hz / (float)SR; if (bass_ph >= 1.0f) bass_ph -= 1.0f;
        float b_env = 1.0f - 0.5f * ((t / step_s) - floorf(t / step_s));
        float bass = bq_tick(&bass_lp, (bass_ph * 2.0f - 1.0f) * 0.72f) * b_env;

        /* Sparkling neon arpeggio + soaring synth lead */
        arp_env *= 0.9995f;
        arp_ph += arp_hz / (float)SR; if (arp_ph >= 1.0f) arp_ph -= 1.0f;
        float arp = (arp_ph < 0.35f ? 1.0f : -1.0f) * arp_env * 0.5f;

        lead_env *= 0.99991f;
        lead_ph += lead_hz * (1.0f + 0.004f * sinf(2.0f * PI * 5.8f * t)) / (float)SR;
        if (lead_ph >= 1.0f) lead_ph -= 1.0f;
        float ld = ((lead_ph * 2.0f - 1.0f) * 0.5f + sinf(2.0f * PI * lead_ph) * 0.5f) * lead_env;

        float dryL = pL + bass + arp * 0.75f + ld * 0.55f;
        float dryR = pR + bass + arp * 0.25f + ld * 0.45f;
        drums_mix(&dk, &dryL, &dryR);
        float wL = reverb_tick(&revL, dryL);
        float wR = reverb_tick(&revR, dryR);
        L[i] = dryL * 0.76f + wL * 0.28f;
        R[i] = dryR * 0.76f + wR * 0.28f;
    }
    reverb_free(&revL); reverb_free(&revR);
    write_wav(path, L, R, N);
    free(L); free(R);
}

/* ============================================================================
 * TRACK 15: TWO CATS ON A WARM TIN ROOF (3/4 Music Box & Bowed Violin Waltz)
 * ============================================================================ */
static void render_track15(const char *path) {
    const float bpm = 96.0f;
    const int bars = 38; /* 3/4 waltz = 6 eighth-notes per bar */
    const float step_s = 60.0f / bpm / 2.0f;
    const int N = (int)((float)bars * 6.0f * step_s * SR) + SR * 3;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    FMVoice mbox[MAX_FM] = {0};
    ReverbCh revL, revR; reverb_init(&revL, 0, 0.88f); reverb_init(&revR, 37, 0.88f);
    Biquad vbody1, vbody2; bq_bandpass(&vbody1, 480.0f, 2.2f); bq_bandpass(&vbody2, 1180.0f, 2.5f);

    /* Tender Ghibli-esque 3/4 waltz: C -> G/B -> Am -> Em -> F -> C/E -> Dm7 -> G7 */
    const float waltz[8][3] = {
        {60, 64, 67}, {59, 62, 67}, {57, 60, 64}, {52, 59, 64},
        {53, 57, 60}, {52, 60, 64}, {50, 57, 60}, {55, 59, 62},
    };
    const float vmel[16] = {76, 79, 76, 74, 72, 74, 76, 79, 81, 79, 76, 72, 74, 76, 74, 72};
    float v_ph = 0, v_hz = 659.25f, v_target = 659.25f, v_env = 0, rain_lp = 0;
    int last_step = -1;

    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)SR;
        int st = (int)(t / step_s);
        int bar = st / 6, bstep = st % 6;
        if (st > last_step && bar < bars) {
            last_step = st;
            int ci = bar % 8;
            /* Music box waltz: Oom-pah-pah sparkling celesta */
            if (bstep == 0)
                fm_trigger(mbox, midi_hz(waltz[ci][0] + 12), 0.38f, 0.35f, 3.0f, 0.85f, 1.3f);
            if (bstep == 2 || bstep == 4) {
                fm_trigger(mbox, midi_hz(waltz[ci][1] + 12), 0.25f, 0.65f, 3.0f, 0.75f, 1.7f);
                fm_trigger(mbox, midi_hz(waltz[ci][2] + 12), 0.24f, 0.48f, 3.0f, 0.75f, 1.7f);
            }
            if (bar >= 4 && bar < bars - 4 && (bstep == 0 || bstep == 3)) {
                v_target = midi_hz(vmel[(bar * 2 + bstep / 3) % 16]);
            }
        }
        float dryL = 0, dryR = 0;
        fm_mix(mbox, &dryL, &dryR, 0.82f);

        /* Expressive bowed solo violin gliding tenderly between notes */
        v_hz += (v_target - v_hz) * 0.0025f;
        float target_env = (bar >= 4 && bar < bars - 4) ? 0.34f : 0.0f;
        v_env += (target_env - v_env) * 0.0004f;
        float vib = 1.0f + 0.0065f * sinf(2.0f * PI * 5.6f * t);
        v_ph += (v_hz * vib) / (float)SR; if (v_ph >= 1.0f) v_ph -= 1.0f;
        float raw_bow = (v_ph * 2.0f - 1.0f) * 0.55f + sinf(2.0f * PI * v_ph) * 0.45f + rand_sym() * 0.04f;
        float violin = (raw_bow * 0.32f + bq_tick(&vbody1, raw_bow) * 0.65f + bq_tick(&vbody2, raw_bow) * 0.55f) * v_env;
        dryL += violin * 0.55f; dryR += violin * 0.45f;

        rain_lp = rain_lp * 0.85f + rand_sym() * 0.15f;
        float wL = reverb_tick(&revL, dryL);
        float wR = reverb_tick(&revR, dryR);
        L[i] = dryL * 0.62f + wL * 0.42f + rain_lp * 0.018f;
        R[i] = dryR * 0.62f + wR * 0.42f + rain_lp * 0.016f;
    }
    reverb_free(&revL); reverb_free(&revR);
    write_wav(path, L, R, N);
    free(L); free(R);
}

/* ============================================================================
 * TRACK 16: DAWN EVICTION NOTICE (Grand Ensemble Anthem + Sunrise Birdsong!)
 * ============================================================================ */
static void render_track16(const char *path) {
    const float bpm = 96.0f;
    const int bars = 34;
    const float step_s = 60.0f / bpm / 4.0f;
    const int N = (int)((float)bars * 16.0f * step_s * SR) + SR * 6;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    FMVoice keys[MAX_FM] = {0};
    PluckVoice koto[MAX_PLUCK] = {0};
    ShamisenVoice sham[MAX_SHAM] = {0};
    DrumKit dk = {-1,0,-1,0,-1,0,-1,0, 0};
    ReverbCh revL, revR; reverb_init(&revL, 0, 0.86f); reverb_init(&revR, 33, 0.86f);

    /* Triumphant sunrise progression: Cmaj9 -> Am9 -> Fmaj7 -> G13 */
    const float chords[4][4] = {
        {48, 55, 59, 62},
        {45, 52, 55, 59},
        {53, 57, 60, 64},
        {55, 59, 64, 67},
    };
    const float pent[8] = {67, 69, 72, 74, 76, 79, 81, 84};
    float rain_lp = 0;
    int last_step = -1;

    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)SR;
        int st = (int)(t / step_s);
        int bar = st / 16, bstep = st % 16;

        if (st > last_step && bar < bars) {
            last_step = st;
            int ci = bar % 4;
            if (bstep == 0 || bstep == 10) {
                for (int k = 0; k < 4; k++)
                    fm_trigger(keys, midi_hz(chords[ci][k]), 0.30f, 0.25f + 0.16f * k, 1.0f, 1.25f, 1.0f);
            }
            if (bstep == 0 || bstep == 6) {
                pluck_trigger(koto, midi_hz(chords[ci][0] - 12), 0.65f, 0.5f, 0.992f, 0.2f);
            }
            /* Call & response: Koto on even bars, Shamisen on odd bars! */
            if (bar >= 4 && bar < bars - 4 && (bstep == 0 || bstep == 3 || bstep == 6 || bstep == 10 || bstep == 14)) {
                float m = pent[(bar * 3 + bstep) % 8];
                if (bar % 2 == 0)
                    pluck_trigger(koto, midi_hz(m), 0.52f, 0.28f, 0.995f, 0.55f);
                else
                    shamisen_pluck(sham, midi_hz(m - 12), 0.55f, 0.72f, 0.26f);
            }
            /* Soaring glass-bell finale melody */
            if (bar >= 12 && bar < bars - 4 && (bstep == 0 || bstep == 8 || bstep == 12)) {
                fm_trigger(keys, midi_hz(pent[(bar + bstep / 4) % 8] + 12), 0.26f, 0.52f, 2.0f, 1.1f, 1.4f);
            }
            if (bar >= 2 && bar < bars - 4) {
                if (bstep == 0 || bstep == 6 || bstep == 10) { dk.kick_t = 0; dk.kick_v = 0.72f; }
                if (bstep == 4 || bstep == 12) { dk.snare_t = 0; dk.snare_v = 0.48f; }
                if (bstep % 2 == 0) { dk.hat_t = 0; dk.hat_v = 0.22f; }
            }
        }
        float dryL = 0, dryR = 0;
        fm_mix(keys, &dryL, &dryR, 0.78f);
        pluck_mix(koto, &dryL, &dryR, 0.85f);
        shamisen_mix(sham, &dryL, &dryR);
        drums_mix(&dk, &dryL, &dryR);

        /* Rain fades gently out during the last 10 seconds while dawn birdsong wakes up! */
        float prog = (float)i / (float)N;
        rain_lp = rain_lp * 0.82f + rand_sym() * 0.18f;
        float rain_g = (prog < 0.82f) ? 0.03f : 0.03f * (1.0f - (prog - 0.82f) / 0.18f);
        float bird = 0.0f;
        if (prog > 0.84f) {
            float bt = fmodf(t, 1.7f);
            if (bt < 0.22f) {
                float bf = 2600.0f + 1150.0f * sinf(bt * 38.0f) + 400.0f * sinf(t * 1.9f);
                bird = sinf(2.0f * PI * bf * bt) * sinf(PI * bt / 0.22f) * 0.12f;
            }
        }
        float wL = reverb_tick(&revL, dryL + bird * 0.6f);
        float wR = reverb_tick(&revR, dryR + bird * 0.9f);
        L[i] = dryL * 0.74f + wL * 0.30f + rain_lp * rain_g + bird * 0.35f;
        R[i] = dryR * 0.74f + wR * 0.30f + rain_lp * rain_g * 0.92f + bird * 0.65f;
    }
    reverb_free(&revL); reverb_free(&revR);
    write_wav(path, L, R, N);
    free(L); free(R);
}

int main(void) {
    printf("=== 404.8 FM VOLUME 2: NEON RAIN & SHAMISEN (Pure C99 DSP) ===\n");
    render_track09("09_shimokitazawa_jazz_hop.wav");
    render_track10("10_tsukuyomi_shamisen_breakbeat.wav");
    render_track11("11_platform4_vending_ambient.wav");
    render_track12("12_shibuya_rain_chiptune.wav");
    render_track13("13_midnight_bakery_bossa.wav");
    render_track14("14_cloud_sea_bullet_train.wav");
    render_track15("15_two_cats_tin_roof_waltz.wav");
    render_track16("16_dawn_eviction_anthem.wav");
    printf("=== ALL 8 VOLUME 2 TRACKS RENDERED! ===\n");
    return 0;
}
