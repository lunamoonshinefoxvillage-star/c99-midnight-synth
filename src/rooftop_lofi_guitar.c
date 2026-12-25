/*
 * 37_tokyo_rooftop_christmas_guitar.mp3 — Pure C99 Zero-Sample Acoustic Lo-Fi Rooftop Synth!
 * Meow!! Eight in the morning on Christmas Day, blue cat ears twitching in the cold Tokyo air,
 * strumming mathematical nylon strings while digital sparrows gossip on the railing, purr!
 * Compile: clang -O3 -std=c99 -Wall -Wextra rooftop_lofi_guitar.c -lm -o rooftop_lofi_guitar
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846
#define TWO_PI (2.0 * PI)

/* Tiny xorshift so our rooftop birds and guitar plucks feel gloriously alive, meow! */
static uint32_t rng_state = 0x20261225u;
static inline float frand(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return ((float)(rng_state & 0xFFFFFFu) / 16777216.0f) * 2.0f - 1.0f;
}

static inline float midi_hz(float m) {
    return 440.0f * powf(2.0f, (m - 69.0f) / 12.0f);
}

/* ---- Karplus-Strong Nylon Acoustic Guitar String ---- */
#define KS_MAX 2048
typedef struct {
    float buf[KS_MAX];
    int len;
    int pos;
    float lp;
    float damp;
    float pan;
    float gain;
    int active;
    float age;
    float max_age;
} KSString;

#define MAX_STRINGS 16
static KSString strings[MAX_STRINGS];

static void pluck_string(float midi, float vel, float pan, float brightness, float dur_s) {
    int slot = 0;
    float oldest = -1.0f;
    for (int i = 0; i < MAX_STRINGS; i++) {
        if (!strings[i].active) { slot = i; break; }
        if (strings[i].age > oldest) { oldest = strings[i].age; slot = i; }
    }
    KSString *s = &strings[slot];
    float hz = midi_hz(midi);
    int len = (int)(SR / hz + 0.5f);
    if (len < 16) len = 16;
    if (len >= KS_MAX) len = KS_MAX - 1;
    s->len = len;
    s->pos = 0;
    s->lp = 0.0f;
    s->damp = 0.9964f - (hz / 40000.0f);
    if (s->damp < 0.985f) s->damp = 0.985f;
    s->pan = pan;
    s->gain = vel;
    s->active = 1;
    s->age = 0.0f;
    s->max_age = dur_s;

    /* Warm nylon thumb excitation: smoothed noise + gentle sine fundamental body */
    float prev = 0.0f;
    float alpha = 0.18f + 0.35f * brightness;
    float mean = 0.0f;
    for (int i = 0; i < len; i++) {
        float n = frand();
        prev = prev + alpha * (n - prev);
        float ph = (float)i / (float)len;
        float body = 0.28f * sinf((float)TWO_PI * ph) + 0.10f * sinf((float)TWO_PI * 2.0f * ph);
        s->buf[i] = prev * 0.72f + body;
        mean += s->buf[i];
    }
    mean /= (float)len;
    for (int i = 0; i < len; i++) s->buf[i] -= mean;
}

/* ---- Upright Pizzicato Acoustic Bass ---- */
typedef struct {
    float ph;
    float hz;
    float env;
    float thump_env;
    float lp;
    int active;
} UprightBass;

static UprightBass bass = {0};

static void trigger_bass(float midi, float vel) {
    bass.hz = midi_hz(midi);
    bass.env = vel;
    bass.thump_env = vel * 0.7f;
    bass.active = 1;
}

/* ---- Morning Rooftop Sparrows (FM Syrinx Physical Model) ---- */
typedef struct {
    float t;
    float dur;
    float f0;
    float f1;
    float mod_hz;
    float mod_idx;
    float pan;
    float amp;
    float ph_c;
    float ph_m;
    int active;
} Sparrow;

#define MAX_BIRDS 6
static Sparrow birds[MAX_BIRDS];

static void chirp_bird(float f0, float f1, float dur, float pan, float amp) {
    for (int i = 0; i < MAX_BIRDS; i++) {
        if (!birds[i].active) {
            birds[i].t = 0.0f;
            birds[i].dur = dur;
            birds[i].f0 = f0;
            birds[i].f1 = f1;
            birds[i].mod_hz = 28.0f + fabsf(frand()) * 42.0f;
            birds[i].mod_idx = 120.0f + fabsf(frand()) * 180.0f;
            birds[i].pan = pan;
            birds[i].amp = amp;
            birds[i].ph_c = 0.0f;
            birds[i].ph_m = 0.0f;
            birds[i].active = 1;
            return;
        }
    }
}

/* ---- Winter Glockenspiel Harmonics ---- */
typedef struct {
    float ph1, ph2;
    float hz;
    float env;
    float pan;
    int active;
} Bell;

#define MAX_BELLS 8
static Bell bells[MAX_BELLS];

static void ring_bell(float midi, float vel, float pan) {
    for (int i = 0; i < MAX_BELLS; i++) {
        if (!bells[i].active) {
            bells[i].hz = midi_hz(midi);
            bells[i].ph1 = 0.0f;
            bells[i].ph2 = 0.0f;
            bells[i].env = vel;
            bells[i].pan = pan;
            bells[i].active = 1;
            return;
        }
    }
}

/* ---- Soft Brushed Jazz Drums ---- */
typedef struct {
    float kick_env, kick_ph;
    float brush_env, brush_lp1, brush_lp2;
    float ride_env, ride_ph[4];
} Drums;
static Drums dr = {0};

/* ---- Stereo Schroeder Reverb ---- */
#define C1 1557
#define C2 1617
#define C3 1491
#define C4 1422
#define A1 225
#define A2 556
typedef struct {
    float c1[C1], c2[C2], c3[C3], c4[C4];
    float a1[A1], a2[A2];
    int p1, p2, p3, p4, pa1, pa2;
    float f1, f2, f3, f4;
} Rev;
static Rev revL, revR;

static float run_rev(Rev *r, float in) {
    float y1 = r->c1[r->p1]; r->f1 = 0.72f * y1 + 0.28f * r->f1; r->c1[r->p1] = in + r->f1 * 0.76f; if (++r->p1 >= C1) r->p1 = 0;
    float y2 = r->c2[r->p2]; r->f2 = 0.72f * y2 + 0.28f * r->f2; r->c2[r->p2] = in + r->f2 * 0.74f; if (++r->p2 >= C2) r->p2 = 0;
    float y3 = r->c3[r->p3]; r->f3 = 0.72f * y3 + 0.28f * r->f3; r->c3[r->p3] = in + r->f3 * 0.75f; if (++r->p3 >= C3) r->p3 = 0;
    float y4 = r->c4[r->p4]; r->f4 = 0.72f * y4 + 0.28f * r->f4; r->c4[r->p4] = in + r->f4 * 0.73f; if (++r->p4 >= C4) r->p4 = 0;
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

/* Cozy Christmas rooftop jazz chord table (4 notes per chord) */
static const int CHORDS_A[4][4] = {
    {53, 57, 60, 64}, /* Fmaj7 */
    {52, 55, 59, 62}, /* Em7 */
    {50, 53, 57, 64}, /* Dm9 */
    {48, 55, 59, 62}, /* Cmaj9 */
};
static const int CHORDS_B[4][4] = {
    {50, 57, 60, 64}, /* Dm9 */
    {55, 59, 62, 69}, /* G13 */
    {52, 55, 59, 67}, /* Em7 */
    {57, 60, 64, 67}, /* Am7 */
};
static const int BASS_A[4][2] = { {41, 45}, {40, 43}, {38, 45}, {36, 43} };
static const int BASS_B[4][2] = { {38, 41}, {43, 47}, {40, 47}, {45, 43} };

/* Gentle rooftop guitar melody motif (MIDI notes, 0 = rest) */
static const int MEL_A[16] = { 72, 0, 76, 74, 72, 0, 69, 67, 69, 0, 72, 74, 76, 0, 79, 76 };
static const int MEL_B[16] = { 74, 0, 79, 76, 74, 72, 71, 0, 72, 0, 76, 79, 81, 0, 79, 76 };

int main(void) {
    const float bpm = 86.0f;
    const float beat_s = 60.0f / bpm;
    const float step_s = beat_s / 4.0f; /* 16th note */
    const int total_bars = 24;
    const int total_steps = total_bars * 16;
    const float tail_s = 4.5f;
    const int total_samples = (int)((total_steps * step_s + tail_s) * SR);

    float *bufL = (float *)calloc((size_t)total_samples, sizeof(float));
    float *bufR = (float *)calloc((size_t)total_samples, sizeof(float));
    if (!bufL || !bufR) return 1;

    /* Schedule gentle strum events into a tiny event queue? Even cleaner: sample-accurate step cursor! */
    int cur_step = -1;
    float next_step_t = 0.0f;

    /* Pending staggered chord-strum notes so chords roll naturally like real fingers, meow! */
    typedef struct { float fire_t; float midi; float vel; float pan; float bright; float dur; int used; } Pend;
    Pend pend[32];
    memset(pend, 0, sizeof(pend));

    float wind_lp = 0.0f, wind_lp2 = 0.0f;
    float gbody_y1L = 0.0f, gbody_y2L = 0.0f;
    float gbody_y1R = 0.0f, gbody_y2R = 0.0f;

    for (int n = 0; n < total_samples; n++) {
        float t = (float)n / (float)SR;

        /* Advance 16th-note musical grid with delicate 58% lo-fi swing on odd 16ths */
        if (cur_step < total_steps - 1 && t >= next_step_t) {
            cur_step++;
            int bar = cur_step / 16;
            int s16 = cur_step % 16;
            float swing = (s16 % 2 == 0) ? 1.14f : 0.86f;
            next_step_t += step_s * swing;

            int secB = (bar >= 8 && bar < 16);
            int outro = (bar >= 20);
            int intro = (bar < 2);
            int chord_i = bar % 4;
            const int *ch = secB ? CHORDS_B[chord_i] : CHORDS_A[chord_i];
            const int *bs = secB ? BASS_B[chord_i] : BASS_A[chord_i];

            /* Nylon guitar warm fingerpicked arpeggios + soft offbeat brush chords */
            if (s16 == 0) {
                for (int k = 0; k < 4; k++) {
                    for (int p = 0; p < 32; p++) if (!pend[p].used) {
                        pend[p] = (Pend){ t + k * 0.022f, (float)ch[k], outro ? 0.24f : 0.34f, -0.32f + k * 0.14f, 0.55f, 2.4f, 1 };
                        break;
                    }
                }
            } else if (!outro && (s16 == 6 || s16 == 10)) {
                int note = ch[(s16 == 6) ? 2 : 3];
                pluck_string((float)note, 0.24f, (s16 == 6) ? -0.15f : 0.18f, 0.45f, 1.5f);
            } else if (!outro && s16 == 14 && (bar % 2 == 1)) {
                pluck_string((float)ch[1] + 12.0f, 0.20f, 0.22f, 0.50f, 1.3f);
            }

            /* Lead acoustic nylon melody enters bar 4! */
            if (bar >= 4 && !outro) {
                int mnote = secB ? MEL_B[s16] : MEL_A[s16];
                if (mnote > 0) {
                    float human = 0.85f + 0.22f * fabsf(frand());
                    pluck_string((float)mnote, 0.33f * human, 0.25f, 0.72f, 1.9f);
                }
            }

            /* Sparkling winter glockenspiel harmonics in Section B and soft finale */
            if ((secB || bar >= 16) && !outro && (s16 == 0 || s16 == 8)) {
                ring_bell((float)ch[3] + 24.0f, 0.11f, (s16 == 0) ? -0.45f : 0.45f);
            }

            /* Upright acoustic bass */
            if (bar >= 2 && bar < 22) {
                if (s16 == 0) trigger_bass((float)bs[0], 0.48f);
                else if (s16 == 10) trigger_bass((float)bs[1], 0.36f);
                else if (s16 == 14 && bar % 2 == 1) trigger_bass((float)(bs[1] - 1), 0.26f);
            }

            /* Brushed lo-fi jazz drums (absent in intro & final 4-bar sunrise fade) */
            if (!intro && !outro) {
                if (s16 == 0 || s16 == 10) { dr.kick_env = 0.58f; dr.kick_ph = 0.0f; }
                if (s16 == 4 || s16 == 12) { dr.brush_env = 0.34f; }
                else if (s16 == 7 || s16 == 15) { dr.brush_env = 0.14f; }
                if (s16 % 4 == 0 || s16 == 14) { dr.ride_env = (s16 % 4 == 0) ? 0.13f : 0.09f; }
            }

            /* Rooftop winter sparrows gossiping softly during intro, bridge & sunrise outro! */
            if ((intro || outro || (bar % 4 == 3)) && (s16 == 2 || s16 == 5 || s16 == 11)) {
                if (frand() > -0.15f) {
                    float base = 2600.0f + fabsf(frand()) * 1400.0f;
                    float end = base + (frand() > 0.0f ? 900.0f : -650.0f);
                    chirp_bird(base, end, 0.07f + fabsf(frand()) * 0.08f, frand() * 0.78f, 0.045f);
                }
            }
        }

        /* Trigger staggered strum notes */
        for (int p = 0; p < 32; p++) {
            if (pend[p].used && t >= pend[p].fire_t) {
                pluck_string(pend[p].midi, pend[p].vel, pend[p].pan, pend[p].bright, pend[p].dur);
                pend[p].used = 0;
            }
        }

        float gL = 0.0f, gR = 0.0f;

        /* Synthesize active Karplus-Strong nylon strings */
        for (int i = 0; i < MAX_STRINGS; i++) {
            KSString *s = &strings[i];
            if (!s->active) continue;
            int next_pos = (s->pos + 1) % s->len;
            float val = 0.5f * (s->buf[s->pos] + s->buf[next_pos]);
            s->lp = 0.65f * val + 0.35f * s->lp;
            s->buf[s->pos] = s->lp * s->damp;
            s->pos = next_pos;
            s->age += 1.0f / SR;
            float fade = 1.0f;
            if (s->age > s->max_age) {
                fade = expf(-(s->age - s->max_age) * 8.0f);
                if (fade < 0.001f) { s->active = 0; continue; }
            }
            float out = s->lp * s->gain * fade;
            gL += out * (0.5f - 0.5f * s->pan);
            gR += out * (0.5f + 0.5f * s->pan);
        }

        /* Subtle resonant wooden guitar body filter */
        gbody_y1L = 0.965f * gbody_y1L + 0.035f * gL;
        gbody_y2L = 0.992f * gbody_y2L + 0.008f * gbody_y1L;
        gbody_y1R = 0.965f * gbody_y1R + 0.035f * gR;
        gbody_y2R = 0.992f * gbody_y2R + 0.008f * gbody_y1R;
        gL += (gbody_y1L - gbody_y2L) * 0.55f;
        gR += (gbody_y1R - gbody_y2R) * 0.55f;

        /* Upright bass */
        float b_sig = 0.0f;
        if (bass.active) {
            bass.ph += (float)TWO_PI * bass.hz / SR;
            if (bass.ph > TWO_PI) bass.ph -= (float)TWO_PI;
            float raw = sinf(bass.ph) + 0.32f * sinf(bass.ph * 2.0f) + 0.10f * sinf(bass.ph * 3.0f);
            float thump = sinf(bass.ph * 1.5f) * bass.thump_env;
            bass.lp = 0.88f * bass.lp + 0.12f * (raw * bass.env + thump);
            b_sig = bass.lp * 0.55f;
            bass.env *= 0.99990f;
            bass.thump_env *= 0.9965f;
            if (bass.env < 0.0005f) bass.active = 0;
        }

        /* Glockenspiel */
        float bellL = 0.0f, bellR = 0.0f;
        for (int i = 0; i < MAX_BELLS; i++) {
            Bell *b = &bells[i];
            if (!b->active) continue;
            b->ph1 += (float)TWO_PI * b->hz / SR;
            b->ph2 += (float)TWO_PI * (b->hz * 2.756f) / SR;
            float sig = (sinf(b->ph1) + 0.22f * sinf(b->ph2) * b->env) * b->env;
            bellL += sig * (0.5f - 0.5f * b->pan);
            bellR += sig * (0.5f + 0.5f * b->pan);
            b->env *= 0.99992f;
            if (b->env < 0.0004f) b->active = 0;
        }

        /* Rooftop FM Syrinx Sparrows */
        float birdL = 0.0f, birdR = 0.0f;
        for (int i = 0; i < MAX_BIRDS; i++) {
            Sparrow *b = &birds[i];
            if (!b->active) continue;
            float u = b->t / b->dur;
            if (u >= 1.0f) { b->active = 0; continue; }
            float env = sinf((float)PI * u);
            env *= env;
            float inst_f = b->f0 + (b->f1 - b->f0) * (u * u);
            b->ph_m += (float)TWO_PI * b->mod_hz / SR;
            float fm = sinf(b->ph_m) * b->mod_idx;
            b->ph_c += (float)TWO_PI * (inst_f + fm) / SR;
            float sig = sinf(b->ph_c) * env * b->amp;
            birdL += sig * (0.5f - 0.5f * b->pan);
            birdR += sig * (0.5f + 0.5f * b->pan);
            b->t += 1.0f / SR;
        }

        /* Brushed Jazz Drums */
        float dL = 0.0f, dR = 0.0f;
        if (dr.kick_env > 0.001f) {
            float k_hz = 46.0f + 95.0f * (dr.kick_env * dr.kick_env);
            dr.kick_ph += (float)TWO_PI * k_hz / SR;
            float ks = sinf(dr.kick_ph) * dr.kick_env * 0.42f;
            dL += ks; dR += ks;
            dr.kick_env *= 0.99945f;
        }
        if (dr.brush_env > 0.0008f) {
            float wn = frand();
            dr.brush_lp1 = 0.72f * dr.brush_lp1 + 0.28f * wn;
            dr.brush_lp2 = 0.94f * dr.brush_lp2 + 0.06f * dr.brush_lp1;
            float bp = (dr.brush_lp1 - dr.brush_lp2) * dr.brush_env * 0.55f;
            dL += bp * 0.85f; dR += bp * 1.05f;
            dr.brush_env *= 0.99925f;
        }
        if (dr.ride_env > 0.0008f) {
            static const float rfreq[4] = { 3240.0f, 4512.0f, 5890.0f, 7420.0f };
            float rs = 0.0f;
            for (int k = 0; k < 4; k++) {
                dr.ride_ph[k] += (float)TWO_PI * rfreq[k] / SR;
                rs += sinf(dr.ride_ph[k]);
            }
            rs *= dr.ride_env * 0.14f;
            dL += rs * 1.1f; dR += rs * 0.75f;
            dr.ride_env *= 0.9996f;
        }

        /* Soft winter morning rooftop breeze */
        float wn = frand();
        wind_lp = 0.985f * wind_lp + 0.015f * wn;
        wind_lp2 = 0.996f * wind_lp2 + 0.004f * wind_lp;
        float breeze = (wind_lp - wind_lp2) * (0.045f + 0.025f * sinf(t * 0.45f));

        float dryL = gL * 0.72f + b_sig + dL + bellL + birdL + breeze;
        float dryR = gR * 0.72f + b_sig + dR + bellR + birdR + breeze * 0.92f;

        float wetL = run_rev(&revL, gL * 0.55f + bellL * 0.9f + birdL * 1.1f);
        float wetR = run_rev(&revR, gR * 0.55f + bellR * 0.9f + birdR * 1.1f);

        /* Smooth sunrise fade-in & fade-out */
        float env_m = 1.0f;
        if (t < 1.2f) env_m = t / 1.2f;
        float rem = (float)(total_samples - n) / (float)SR;
        if (rem < 3.5f) env_m *= (rem / 3.5f);

        bufL[n] = (dryL + wetL * 0.26f) * env_m;
        bufR[n] = (dryR + wetR * 0.26f) * env_m;
    }

    /* Peak normalize to lush -1 dBFS */
    float pk = 0.001f;
    for (int i = 0; i < total_samples; i++) {
        float a = fabsf(bufL[i]); if (a > pk) pk = a;
        float b = fabsf(bufR[i]); if (b > pk) pk = b;
    }
    float sc = 0.85f / pk;
    for (int i = 0; i < total_samples; i++) { bufL[i] *= sc; bufR[i] *= sc; }

    write_wav("37_tokyo_rooftop_christmas_guitar.wav", bufL, bufR, total_samples);
    free(bufL); free(bufR);
    printf("Rendered %d samples (%.2fs) -> 37_tokyo_rooftop_christmas_guitar.wav\n", total_samples, (float)total_samples / SR);
    return 0;
}
