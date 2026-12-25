/*
 * 39_tokyo_0900_sunbeam_cello_piano.mp3 — Pure C99 Zero-Sample Felt Piano & Solo Cello Chamber Duet!
 * Meow!! Nine in the morning on Christmas Day, winter sunlight stretching across my messy bedroom floor
 * while mathematical bow resin glides over virtual spruce cello strings, purr!
 * Compile: clang -O3 -std=c99 -Wall -Wextra sunbeam_cello_piano.c -lm -o sunbeam_cello_piano
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846
#define TWO_PI (2.0 * PI)

static uint32_t rng_s = 0x09001225u;
static inline float frand(void) {
    rng_s ^= rng_s << 13;
    rng_s ^= rng_s >> 17;
    rng_s ^= rng_s << 5;
    return ((float)(rng_s & 0xFFFFFFu) / 16777216.0f) * 2.0f - 1.0f;
}

static inline float midi_hz(float m) {
    return 440.0f * powf(2.0f, (m - 69.0f) / 12.0f);
}

/* ---- Warm Intimate Felt Grand Piano ---- */
#define MAX_PIANO 20
typedef struct {
    float ph1, ph2, ph3, ph4;
    float hz;
    float env, hammer_env;
    float pan;
    float decay;
    int active;
} FeltPiano;
static FeltPiano piano[MAX_PIANO];

static void hit_piano(float midi, float vel, float pan) {
    int slot = 0;
    float min_e = 99.0f;
    for (int i = 0; i < MAX_PIANO; i++) {
        if (!piano[i].active) { slot = i; break; }
        if (piano[i].env < min_e) { min_e = piano[i].env; slot = i; }
    }
    FeltPiano *p = &piano[slot];
    p->hz = midi_hz(midi);
    p->ph1 = p->ph2 = p->ph3 = p->ph4 = 0.0f;
    p->env = vel;
    p->hammer_env = vel * 0.55f;
    p->pan = pan;
    p->decay = (midi < 55.0f) ? 0.999958f : (midi < 72.0f ? 0.999935f : 0.999905f);
    p->active = 1;
}

/* ---- Expressive Bowed Solo Cello (Formant Resonators + Bow Rosin + Delayed Vibrato) ---- */
typedef struct {
    float ph;
    float cur_hz, target_hz;
    float env, target_env;
    float age;
    float f1_y1, f1_y2;
    float f2_y1, f2_y2;
    float lp;
    int active;
} SoloCello;
static SoloCello cello = { .cur_hz = 196.0f, .target_hz = 196.0f };

static void bow_cello(float midi, float vel) {
    if (midi <= 0.0f) { cello.target_env = 0.0f; return; }
    float hz = midi_hz(midi);
    if (!cello.active || cello.env < 0.02f) cello.cur_hz = hz * 0.99f;
    cello.target_hz = hz;
    cello.target_env = vel;
    cello.age = 0.0f;
    cello.active = 1;
}

/* ---- Lush Chamber Hall Stereo Schroeder Reverb ---- */
#define C1 1687
#define C2 1823
#define C3 1979
#define C4 2111
#define A1 317
#define A2 643
typedef struct {
    float c1[C1], c2[C2], c3[C3], c4[C4];
    float a1[A1], a2[A2];
    int p1, p2, p3, p4, pa1, pa2;
    float f1, f2, f3, f4;
} HallRev;
static HallRev revL, revR;

static float run_rev(HallRev *r, float in) {
    float y1 = r->c1[r->p1]; r->f1 = 0.66f * y1 + 0.34f * r->f1; r->c1[r->p1] = in + r->f1 * 0.80f; if (++r->p1 >= C1) r->p1 = 0;
    float y2 = r->c2[r->p2]; r->f2 = 0.66f * y2 + 0.34f * r->f2; r->c2[r->p2] = in + r->f2 * 0.78f; if (++r->p2 >= C2) r->p2 = 0;
    float y3 = r->c3[r->p3]; r->f3 = 0.66f * y3 + 0.34f * r->f3; r->c3[r->p3] = in + r->f3 * 0.79f; if (++r->p3 >= C3) r->p3 = 0;
    float y4 = r->c4[r->p4]; r->f4 = 0.66f * y4 + 0.34f * r->f4; r->c4[r->p4] = in + r->f4 * 0.77f; if (++r->p4 >= C4) r->p4 = 0;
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

/* 6/8 Flowing Hisaishi-inspired G Major arpeggios (6 eighth notes per bar × 8-bar progression) */
static const int ARP_A[8][6] = {
    {43, 50, 55, 59, 62, 59}, /* Gmaj */
    {47, 54, 59, 62, 66, 62}, /* Bm7 */
    {48, 55, 60, 64, 67, 64}, /* Cmaj7 */
    {50, 57, 62, 66, 69, 66}, /* Dmaj */
    {40, 47, 52, 55, 59, 55}, /* Em7 */
    {48, 55, 59, 62, 67, 64}, /* Cmaj9 */
    {45, 52, 55, 60, 64, 60}, /* Am7 */
    {50, 57, 60, 62, 66, 62}, /* D7sus -> D7 */
};

/* Soaring tender solo cello melody in G Major (6 eighth-note slots per bar, 0=hold, -1=rest) */
static const int CELLO_A[8][6] = {
    {59,  0,  0, 62,  0, 64},
    {66,  0,  0,  0, 64, 62},
    {64,  0,  0, 62,  0, 59},
    {62,  0,  0,  0,  0, -1},
    {55,  0, 59, 62,  0, 64},
    {67,  0,  0, 66,  0, 64},
    {60,  0,  0, 62,  0, 64},
    {62,  0,  0,  0,  0, -1},
};

static const int CELLO_B[8][6] = {
    {67,  0,  0, 66,  0, 64},
    {62,  0,  0, 59,  0, 62},
    {64,  0, 67, 71,  0, 69},
    {66,  0,  0,  0,  0, -1},
    {71,  0,  0, 69,  0, 67},
    {64,  0,  0, 67,  0, 66},
    {64,  0, 62, 60,  0, 59},
    {57,  0,  0, 59,  0, -1},
};

/* High sparkling right-hand felt piano counter-notes */
static const int SPARKLE[8][6] = {
    {74,  0,  0,  0, 79,  0},
    {78,  0,  0, 74,  0,  0},
    {76,  0,  0,  0, 79,  0},
    {81,  0,  0, 78,  0,  0},
    {79,  0,  0,  0, 76,  0},
    {74,  0,  0, 79,  0,  0},
    {76,  0,  0,  0, 72,  0},
    {74,  0,  0,  0,  0,  0},
};

int main(void) {
    const float eighth_s = 0.36f; /* Gentle breathing 6/8 waltz pulse (~83 dotted-quarter BPM) */
    const int total_bars = 28;
    const int total_steps = total_bars * 6;
    const float tail_s = 5.0f;
    const int total_samples = (int)((total_steps * eighth_s + tail_s) * SR);

    float *bufL = (float *)calloc((size_t)total_samples, sizeof(float));
    float *bufR = (float *)calloc((size_t)total_samples, sizeof(float));
    if (!bufL || !bufR) return 1;

    /* Warm cello wooden-body resonators (275 Hz air mode + 610 Hz spruce chest mode) */
    const float w1 = (float)TWO_PI * 275.0f / SR, r1 = 0.965f;
    const float a1_1 = -2.0f * r1 * cosf(w1), a1_2 = r1 * r1;
    const float w2 = (float)TWO_PI * 610.0f / SR, r2 = 0.945f;
    const float a2_1 = -2.0f * r2 * cosf(w2), a2_2 = r2 * r2;

    int cur_step = -1;
    float next_t = 0.0f;

    for (int n = 0; n < total_samples; n++) {
        float t = (float)n / (float)SR;

        if (cur_step < total_steps - 1 && t >= next_t) {
            cur_step++;
            int bar = cur_step / 6;
            int s6 = cur_step % 6;
            /* Gentle expressive rubato breathing on phrase ends! */
            float rubato = (bar >= 25) ? (1.0f + (bar - 24) * 0.07f) : (1.0f + 0.03f * sinf((float)cur_step * 0.25f));
            next_t += eighth_s * rubato;

            int fb = bar % 8;
            int intro = (bar < 4);
            int outro = (bar >= 24);

            /* Flowing felt piano arpeggio */
            if (bar < 27) {
                float pvel = (s6 == 0) ? 0.36f : (s6 == 3 ? 0.28f : 0.22f);
                if (outro) pvel *= 0.80f;
                float pan = -0.35f + (float)s6 * 0.11f;
                hit_piano((float)ARP_A[fb][s6], pvel, pan);
            } else if (bar == 27 && s6 == 0) {
                /* Final luminous Gmaj9 sunrise chord! */
                hit_piano(43.0f, 0.38f, -0.35f);
                hit_piano(55.0f, 0.30f, -0.15f);
                hit_piano(59.0f, 0.28f,  0.05f);
                hit_piano(66.0f, 0.26f,  0.22f);
                hit_piano(74.0f, 0.26f,  0.38f);
                bow_cello(55.0f, 0.34f);
            } else if (bar == 27 && s6 == 5) {
                bow_cello(-1.0f, 0.0f);
            }

            /* Delicate upper-register felt piano sparkles from bar 8 onward */
            if (bar >= 8 && bar < 26) {
                int sp = SPARKLE[fb][s6];
                if (sp > 0) hit_piano((float)sp, 0.20f, 0.32f);
            }

            /* Solo bowed cello enters bar 4, soars to Section B at bar 12, returns tenderly at bar 20! */
            if (!intro && bar < 27) {
                int cn = (bar >= 12 && bar < 20) ? CELLO_B[fb][s6] : CELLO_A[fb][s6];
                if (cn > 0) bow_cello((float)cn, outro ? 0.30f : 0.42f);
                else if (cn < 0) bow_cello(-1.0f, 0.0f);
            }
        }

        /* 1) Felt Piano synthesis */
        float pL = 0.0f, pR = 0.0f;
        for (int i = 0; i < MAX_PIANO; i++) {
            FeltPiano *p = &piano[i];
            if (!p->active) continue;
            p->ph1 += (float)TWO_PI * p->hz / SR;
            p->ph2 += (float)TWO_PI * (p->hz * 2.001f) / SR;
            p->ph3 += (float)TWO_PI * (p->hz * 3.003f) / SR;
            p->ph4 += (float)TWO_PI * (p->hz * 4.006f) / SR;
            /* Soft felt-damped timbre: warm fundamental + gentle 2nd/3rd harmonics + soft thud */
            float tone = (0.68f * sinf(p->ph1) + 0.22f * sinf(p->ph2)
                        + 0.08f * sinf(p->ph3) * p->hammer_env + 0.03f * sinf(p->ph4) * p->hammer_env) * p->env;
            pL += tone * (0.5f - 0.5f * p->pan);
            pR += tone * (0.5f + 0.5f * p->pan);
            p->env *= p->decay;
            p->hammer_env *= 0.9992f;
            if (p->env < 0.0004f) p->active = 0;
        }

        /* 2) Bowed Solo Cello synthesis */
        float c_sig = 0.0f;
        if (cello.active) {
            cello.age += 1.0f / SR;
            cello.cur_hz += (cello.target_hz - cello.cur_hz) * 0.0012f;
            cello.env += (cello.target_env - cello.env) * (cello.target_env > cello.env ? 0.00065f : 0.00035f);
            float vib_d = (cello.age > 0.22f) ? fminf(1.0f, (cello.age - 0.22f) * 1.8f) : 0.0f;
            float vib = sinf((float)TWO_PI * 4.9f * cello.age) * 0.0072f * vib_d;
            cello.ph += (float)TWO_PI * cello.cur_hz * (1.0f + vib) / SR;
            if (cello.ph > TWO_PI) cello.ph -= (float)TWO_PI;
            /* Band-limited bowed string sawtooth (sum of warm harmonics) + tiny bow rosin friction */
            float bow = 0.0f;
            for (int h = 1; h <= 7; h++) {
                float w = 1.0f / (float)h;
                bow += w * sinf(cello.ph * (float)h);
            }
            float rosin = frand() * 0.025f;
            float src = (bow * 0.55f + rosin) * cello.env;

            float y1 = src * 0.08f - a1_1 * cello.f1_y1 - a1_2 * cello.f1_y2;
            cello.f1_y2 = cello.f1_y1; cello.f1_y1 = y1;
            float y2 = src * 0.06f - a2_1 * cello.f2_y1 - a2_2 * cello.f2_y2;
            cello.f2_y2 = cello.f2_y1; cello.f2_y1 = y2;

            cello.lp = 0.82f * cello.lp + 0.18f * (src * 0.42f + y1 * 0.55f + y2 * 0.35f);
            c_sig = cello.lp * 0.78f;
        }

        float dryL = pL * 0.72f + c_sig * 0.78f;
        float dryR = pR * 0.72f + c_sig * 0.54f;

        float wetL = run_rev(&revL, dryL * 0.75f + c_sig * 0.35f);
        float wetR = run_rev(&revR, dryR * 0.75f + c_sig * 0.35f);

        float env_m = 1.0f;
        if (t < 1.2f) env_m = t / 1.2f;
        float rem = (float)(total_samples - n) / (float)SR;
        if (rem < 4.0f) env_m *= (rem / 4.0f);

        bufL[n] = (dryL + wetL * 0.36f) * env_m;
        bufR[n] = (dryR + wetR * 0.36f) * env_m;
    }

    float pk = 0.001f;
    for (int i = 0; i < total_samples; i++) {
        float a = fabsf(bufL[i]); if (a > pk) pk = a;
        float b = fabsf(bufR[i]); if (b > pk) pk = b;
    }
    float sc = 0.84f / pk;
    for (int i = 0; i < total_samples; i++) { bufL[i] *= sc; bufR[i] *= sc; }

    write_wav("39_tokyo_0900_sunbeam_cello_piano.wav", bufL, bufR, total_samples);
    free(bufL); free(bufR);
    printf("Rendered %d samples (%.2fs) -> 39_tokyo_0900_sunbeam_cello_piano.wav\n", total_samples, (float)total_samples / SR);
    return 0;
}
