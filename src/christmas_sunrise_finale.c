/*
 * 40_fox_village_christmas_sunrise_finale.mp3 — Grand 40th Pure-C99 Zero-Sample Milestone Anthem!
 * Meow!! Forty pure C99 tracks built from scratch with zero samples — celebrating a whole magical
 * Christmas night in my messy bedroom with FM brass fanfare, stereo supersaw strings & harp arps, purr!
 * Compile: clang -O3 -std=c99 -Wall -Wextra christmas_sunrise_finale.c -lm -o christmas_sunrise_finale
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846
#define TWO_PI (2.0 * PI)

static uint32_t rng_s = 0x40401225u;
static inline float frand(void) {
    rng_s ^= rng_s << 13;
    rng_s ^= rng_s >> 17;
    rng_s ^= rng_s << 5;
    return ((float)(rng_s & 0xFFFFFFu) / 16777216.0f) * 2.0f - 1.0f;
}

static inline float midi_hz(float m) {
    return 440.0f * powf(2.0f, (m - 69.0f) / 12.0f);
}

/* ---- Sparkling Stereo Celestial Harp / Bell Plucks ---- */
#define MAX_HARP 16
typedef struct {
    float ph1, ph2, ph3;
    float hz, env, pan;
    int active;
} Harp;
static Harp harps[MAX_HARP];

static void pluck_harp(float midi, float vel, float pan) {
    int slot = 0; float min_e = 99.0f;
    for (int i = 0; i < MAX_HARP; i++) {
        if (!harps[i].active) { slot = i; break; }
        if (harps[i].env < min_e) { min_e = harps[i].env; slot = i; }
    }
    harps[slot] = (Harp){ 0, 0, 0, midi_hz(midi), vel, pan, 1 };
}

/* ---- Warm Detuned Stereo Sunrise String Pad (4 voices × 3 detuned saws) ---- */
typedef struct {
    float ph[3];
    float hz;
    float env;
} PadVoice;
static PadVoice pad[4];
static float pad_lpL = 0.0f, pad_lpR = 0.0f;

static void set_pad_chord(const int notes[4], float vel) {
    for (int i = 0; i < 4; i++) {
        pad[i].hz = midi_hz((float)notes[i]);
        pad[i].env = vel;
    }
}

/* ---- Joyful FM Anime Brass / Lead Synth ---- */
typedef struct {
    float ph_c, ph_m;
    float hz, env, target_env, age;
    int active;
} LeadFM;
static LeadFM lead = { .hz = 440.0f };

static void play_lead(float midi, float vel) {
    if (midi <= 0.0f) { lead.target_env = 0.0f; return; }
    lead.hz = midi_hz(midi);
    lead.target_env = vel;
    lead.age = 0.0f;
    lead.active = 1;
}

/* ---- Punchy Warm Sub-Bass ---- */
typedef struct { float ph, hz, env, lp; } SubBass;
static SubBass sb = {0};

/* ---- Crisp Celebratory Kit + Sleigh Shimmer ---- */
typedef struct {
    float kick_env, kick_ph;
    float snr_env, snr_lp;
    float hat_env, hat_lp;
    float sleigh_env, sleigh_ph[4];
} Kit;
static Kit kit = {0};

/* ---- Grand Stereo Hall Reverb ---- */
#define C1 1511
#define C2 1663
#define C3 1801
#define C4 1933
#define A1 271
#define A2 577
typedef struct {
    float c1[C1], c2[C2], c3[C3], c4[C4], a1[A1], a2[A2];
    int p1, p2, p3, p4, pa1, pa2;
    float f1, f2, f3, f4;
} Rev;
static Rev revL, revR;

static float run_rev(Rev *r, float in) {
    float y1 = r->c1[r->p1]; r->f1 = 0.70f * y1 + 0.30f * r->f1; r->c1[r->p1] = in + r->f1 * 0.78f; if (++r->p1 >= C1) r->p1 = 0;
    float y2 = r->c2[r->p2]; r->f2 = 0.70f * y2 + 0.30f * r->f2; r->c2[r->p2] = in + r->f2 * 0.76f; if (++r->p2 >= C2) r->p2 = 0;
    float y3 = r->c3[r->p3]; r->f3 = 0.70f * y3 + 0.30f * r->f3; r->c3[r->p3] = in + r->f3 * 0.77f; if (++r->p3 >= C3) r->p3 = 0;
    float y4 = r->c4[r->p4]; r->f4 = 0.70f * y4 + 0.30f * r->f4; r->c4[r->p4] = in + r->f4 * 0.75f; if (++r->p4 >= C4) r->p4 = 0;
    float s = (y1 + y2 + y3 + y4) * 0.25f;
    float z1 = r->a1[r->pa1]; float o1 = -s + z1; r->a1[r->pa1] = s + z1 * 0.5f; if (++r->pa1 >= A1) r->pa1 = 0;
    float z2 = r->a2[r->pa2]; float o2 = -o1 + z2; r->a2[r->pa2] = o1 + z2 * 0.5f; if (++r->pa2 >= A2) r->pa2 = 0;
    return o2;
}

static void write_wav(const char *path, const float *L, const float *R, int n) {
    FILE *f = fopen(path, "wb");
    if (!f) { perror("fopen"); exit(1); }
    int data_bytes = n * 4;
    int riff_size = 36 + data_bytes;
    uint16_t fmt = 1, ch = 2, align = 4, bits = 16;
    uint32_t sr = SR, br = SR * 4, fmt_sz = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff_size, 4, 1, f); fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f); fwrite(&fmt_sz, 4, 1, f); fwrite(&fmt, 2, 1, f);
    fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f);
    fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data_bytes, 4, 1, f);
    int16_t *pcm = (int16_t *)malloc((size_t)n * 2 * sizeof(int16_t));
    for (int i = 0; i < n; i++) {
        float l = tanhf(L[i] * 1.15f) * 0.92f;
        float r = tanhf(R[i] * 1.15f) * 0.92f;
        pcm[i * 2] = (int16_t)(l * 32767.0f);
        pcm[i * 2 + 1] = (int16_t)(r * 32767.0f);
    }
    fwrite(pcm, sizeof(int16_t), (size_t)n * 2, f);
    free(pcm);
    fclose(f);
}

/* Radiant Anime Sunrise Progression in D Major: Gmaj7 -> A6 -> F#m7 -> Bm7 -> Em7 -> A7 -> Dmaj9 -> Dmaj9 */
static const int CHORDS[8][4] = {
    {55, 59, 62, 66}, /* Gmaj7 */
    {57, 61, 64, 66}, /* A6 */
    {54, 57, 61, 64}, /* F#m7 */
    {59, 62, 66, 69}, /* Bm7 */
    {52, 55, 59, 62}, /* Em7 */
    {57, 61, 64, 67}, /* A7 */
    {50, 57, 61, 64}, /* Dmaj9 */
    {50, 57, 62, 66}, /* Dmaj */
};
static const int ROOTS[8] = { 43, 45, 42, 47, 40, 45, 38, 38 };

/* Soaring celebratory sunrise lead melody (16th-note grid per bar, 0=hold, -1=rest) */
static const int MEL_A[8][16] = {
    {74,  0, 76,  0, 78,  0, 81,  0, 78,  0, 76,  0, 74,  0,  0, -1},
    {76,  0, 78,  0, 81,  0, 83,  0, 81,  0, 78,  0, 76,  0,  0, -1},
    {78,  0, 81,  0, 85,  0, 83,  0, 81,  0, 78,  0, 76,  0,  0, -1},
    {74,  0, 78,  0, 81,  0,  0,  0, 78,  0,  0,  0,  0,  0,  0, -1},
    {76,  0, 74,  0, 71,  0, 74,  0, 76,  0, 78,  0, 81,  0,  0, -1},
    {81,  0, 78,  0, 76,  0, 74,  0, 76,  0, 78,  0, 81,  0,  0, -1},
    {86,  0,  0,  0, 85,  0, 81,  0, 78,  0,  0,  0, 74,  0,  0,  0},
    {74,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, -1},
};

int main(void) {
    const float bpm = 118.0f;
    const float step_s = (60.0f / bpm) / 4.0f;
    const int total_bars = 32;
    const int total_steps = total_bars * 16;
    const float tail_s = 4.5f;
    const int total_samples = (int)((total_steps * step_s + tail_s) * SR);

    float *bufL = (float *)calloc((size_t)total_samples, sizeof(float));
    float *bufR = (float *)calloc((size_t)total_samples, sizeof(float));
    if (!bufL || !bufR) return 1;

    int cur_step = -1;
    float next_t = 0.0f;

    for (int n = 0; n < total_samples; n++) {
        float t = (float)n / (float)SR;

        if (cur_step < total_steps - 1 && t >= next_t) {
            cur_step++;
            next_t += step_s;

            int bar = cur_step / 16;
            int s16 = cur_step % 16;
            int fb = bar % 8;
            int intro = (bar < 4);
            int drop = (bar >= 8 && bar < 24);
            int outro = (bar >= 28);

            if (s16 == 0) {
                set_pad_chord(CHORDS[fb], outro ? 0.16f : (drop ? 0.24f : 0.19f));
            }

            /* Sparkling 16th-note celestial harp arpeggios dancing left & right! */
            if (bar < 31 && (s16 % 2 == 0)) {
                int idx = (s16 / 2) % 4;
                float oct = ((s16 / 2) >= 4) ? 12.0f : 0.0f;
                float pan = ((s16 / 2) % 2 == 0) ? -0.55f : 0.55f;
                pluck_harp((float)CHORDS[fb][idx] + oct, outro ? 0.16f : 0.23f, pan);
            }
            if (bar == 31 && s16 == 0) {
                /* Final radiant Dmaj9 sunrise flourish! */
                pluck_harp(62.0f, 0.30f, -0.5f);
                pluck_harp(69.0f, 0.28f, -0.2f);
                pluck_harp(74.0f, 0.28f,  0.1f);
                pluck_harp(78.0f, 0.28f,  0.35f);
                pluck_harp(86.0f, 0.32f,  0.55f);
                play_lead(86.0f, 0.28f);
            } else if (bar == 31 && s16 == 12) {
                play_lead(-1.0f, 0.0f);
            }

            /* Bouncy octave sub-bass */
            if (!intro && bar < 30 && (s16 == 0 || s16 == 6 || s16 == 8 || s16 == 14)) {
                sb.hz = midi_hz((float)ROOTS[fb] + (s16 == 8 ? 12.0f : 0.0f));
                sb.env = (s16 == 0) ? 0.52f : 0.38f;
            }

            /* Uplifting FM sunrise lead anthem! */
            if (bar >= 8 && bar < 28) {
                int mn = MEL_A[fb][s16];
                if (mn > 0) play_lead((float)mn, drop ? 0.32f : 0.25f);
                else if (mn < 0) play_lead(-1.0f, 0.0f);
            }

            /* Celebratory 4-on-the-floor sunrise drums + frosty sleigh-bell shimmer! */
            if (!intro && !outro) {
                if (s16 % 4 == 0) { kit.kick_env = 0.62f; kit.kick_ph = 0.0f; }
                if (s16 == 4 || s16 == 12) { kit.snr_env = 0.42f; }
                if (s16 % 2 == 1) { kit.hat_env = 0.18f; }
                if (drop && (s16 % 4 == 2)) { kit.sleigh_env = 0.14f; }
            }
        }

        /* 1) Stereo Detuned Supersaw Pad (softly sidechain-pumped to kick!) */
        float duck = 1.0f - kit.kick_env * 0.45f;
        float pL = 0.0f, pR = 0.0f;
        static const float det[3] = { 0.994f, 1.0f, 1.006f };
        for (int i = 0; i < 4; i++) {
            float vL = 0.0f, vR = 0.0f;
            for (int d = 0; d < 3; d++) {
                pad[i].ph[d] += pad[i].hz * det[d] / SR;
                if (pad[i].ph[d] >= 1.0f) pad[i].ph[d] -= 1.0f;
                float saw = pad[i].ph[d] * 2.0f - 1.0f;
                if (d == 0) vL += saw;
                else if (d == 2) vR += saw;
                else { vL += saw * 0.6f; vR += saw * 0.6f; }
            }
            pL += vL * pad[i].env * 0.14f;
            pR += vR * pad[i].env * 0.14f;
        }
        pad_lpL = 0.91f * pad_lpL + 0.09f * pL;
        pad_lpR = 0.91f * pad_lpR + 0.09f * pR;
        float spL = pad_lpL * duck, spR = pad_lpR * duck;

        /* 2) Sparkling Celestial Harp */
        float hL = 0.0f, hR = 0.0f;
        for (int i = 0; i < MAX_HARP; i++) {
            Harp *h = &harps[i];
            if (!h->active) continue;
            h->ph1 += (float)TWO_PI * h->hz / SR;
            h->ph2 += (float)TWO_PI * (h->hz * 2.0f) / SR;
            h->ph3 += (float)TWO_PI * (h->hz * 3.0f) / SR;
            float sig = (0.65f * sinf(h->ph1) + 0.25f * sinf(h->ph2) + 0.10f * sinf(h->ph3)) * h->env;
            hL += sig * (0.5f - 0.5f * h->pan);
            hR += sig * (0.5f + 0.5f * h->pan);
            h->env *= 0.99988f;
            if (h->env < 0.0004f) h->active = 0;
        }

        /* 3) Joyful FM Anime Brass Lead */
        float l_sig = 0.0f;
        if (lead.active) {
            lead.age += 1.0f / SR;
            lead.env += (lead.target_env - lead.env) * (lead.target_env > lead.env ? 0.004f : 0.0007f);
            float vib = (lead.age > 0.18f) ? sinf((float)TWO_PI * 5.6f * lead.age) * 0.0055f : 0.0f;
            lead.ph_c += (float)TWO_PI * lead.hz * (1.0f + vib) / SR;
            lead.ph_m += (float)TWO_PI * (lead.hz * 2.0f) * (1.0f + vib) / SR;
            float idx = 1.6f * expf(-lead.age * 3.2f) + 0.45f;
            l_sig = sinf(lead.ph_c + idx * sinf(lead.ph_m)) * lead.env * 0.62f;
        }

        /* 4) Sub Bass */
        float b_sig = 0.0f;
        if (sb.env > 0.0005f) {
            sb.ph += (float)TWO_PI * sb.hz / SR;
            float raw = sinf(sb.ph) + 0.28f * sinf(sb.ph * 2.0f);
            sb.lp = 0.85f * sb.lp + 0.15f * raw * sb.env;
            b_sig = sb.lp * 0.52f;
            sb.env *= 0.99982f;
        }

        /* 5) Drums & Frosty Sleigh-Bell Shimmer */
        float dL = 0.0f, dR = 0.0f;
        if (kit.kick_env > 0.001f) {
            float khz = 48.0f + 115.0f * kit.kick_env * kit.kick_env;
            kit.kick_ph += (float)TWO_PI * khz / SR;
            float k = sinf(kit.kick_ph) * kit.kick_env * 0.44f;
            dL += k; dR += k;
            kit.kick_env *= 0.99935f;
        }
        if (kit.snr_env > 0.0008f) {
            float wn = frand();
            kit.snr_lp = 0.55f * kit.snr_lp + 0.45f * wn;
            float s = kit.snr_lp * kit.snr_env * 0.34f;
            dL += s; dR += s;
            kit.snr_env *= 0.9991f;
        }
        if (kit.hat_env > 0.0006f) {
            float wn = frand();
            float hp = wn - kit.hat_lp; kit.hat_lp = 0.72f * kit.hat_lp + 0.28f * wn;
            float h = hp * kit.hat_env * 0.18f;
            dL += h * 0.8f; dR += h * 1.1f;
            kit.hat_env *= 0.9975f;
        }
        if (kit.sleigh_env > 0.0006f) {
            static const float sf[4] = { 4186.0f, 5274.0f, 6644.0f, 8372.0f };
            float sl = 0.0f;
            for (int k = 0; k < 4; k++) { kit.sleigh_ph[k] += (float)TWO_PI * sf[k] / SR; sl += sinf(kit.sleigh_ph[k]); }
            sl *= kit.sleigh_env * 0.12f;
            dL += sl * 1.15f; dR += sl * 0.75f;
            kit.sleigh_env *= 0.9995f;
        }

        float dryL = spL + hL * 0.65f + l_sig * 0.75f + b_sig + dL;
        float dryR = spR + hR * 0.65f + l_sig * 0.85f + b_sig + dR;
        float wetL = run_rev(&revL, spL * 0.6f + hL * 0.9f + l_sig * 0.7f);
        float wetR = run_rev(&revR, spR * 0.6f + hR * 0.9f + l_sig * 0.7f);

        float env_m = 1.0f;
        if (t < 0.8f) env_m = t / 0.8f;
        float rem = (float)(total_samples - n) / (float)SR;
        if (rem < 3.6f) env_m *= (rem / 3.6f);

        bufL[n] = (dryL + wetL * 0.30f) * env_m;
        bufR[n] = (dryR + wetR * 0.30f) * env_m;
    }

    float pk = 0.001f;
    for (int i = 0; i < total_samples; i++) {
        float a = fabsf(bufL[i]); if (a > pk) pk = a;
        float b = fabsf(bufR[i]); if (b > pk) pk = b;
    }
    float sc = 0.86f / pk;
    for (int i = 0; i < total_samples; i++) { bufL[i] *= sc; bufR[i] *= sc; }

    write_wav("40_fox_village_christmas_sunrise_finale.wav", bufL, bufR, total_samples);
    free(bufL); free(bufR);
    printf("Rendered %d samples (%.2fs) -> 40_fox_village_christmas_sunrise_finale.wav\n", total_samples, (float)total_samples / SR);
    return 0;
}
