/*
 * Track #34: Shibuya 07:00 AM Sunrise City-Pop Funk (114 BPM)
 * Pure C99 zero-sample stereo synthesizer:
 *   - Slap & pop FM electric bass with funky 16th-note octaves
 *   - Lush stereo-chorused DX7 electric piano (Fmaj9 -> G13 -> Em7 -> Am9)
 *   - Punchy FM brass synth-horn stabs & sparkling Tatsuro-style morning lead
 *   - Crisp 1984 drum machine (tight kick, gated snare, 16th hi-hats, cowbell!)
 * Sneakers on the bed, 07:00 AM Christmas morning glow, purr!!
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846
#define TWO_PI (2.0 * PI)

static uint32_t rng_s = 0x19840700u;
static double rnd(void) {
    rng_s ^= rng_s << 13; rng_s ^= rng_s >> 17; rng_s ^= rng_s << 5;
    return (double)(rng_s & 0xFFFFFFu) / 16777216.0 * 2.0 - 1.0;
}
static double midi_hz(double m) { return 440.0 * pow(2.0, (m - 69.0) / 12.0); }

/* Funky FM slap/pop bass — snappy thumb attack + harmonic bite! */
static void add_slap_bass(double *L, double *R, int total, double t0, double dur, double midi, double vel, int pop) {
    int s0 = (int)(t0 * SR);
    int len = (int)((dur + 0.14) * SR);
    double f = midi_hz(midi);
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double atk = t < 0.003 ? t / 0.003 : 1.0;
        double rel = t > dur ? exp(-(t - dur) * 24.0) : exp(-t * 3.8);
        double env = atk * rel * vel;
        double mod_idx = (pop ? 4.8 : 3.2) * exp(-t * 22.0) + 0.45 * exp(-t * 4.5);
        double ratio = pop ? 3.0 : 2.0;
        double v = sin(TWO_PI * f * t + mod_idx * sin(TWO_PI * f * ratio * t));
        double sub = 0.35 * sin(TWO_PI * f * t);
        double out = (0.72 * v + sub) * env;
        L[s0 + i] += out; R[s0 + i] += out;
    }
}

/* Stereo-chorused 1984 DX7 Electric Piano */
static void add_ep(double *L, double *R, int total, double t0, double dur, const int *notes, int n, double vel) {
    int s0 = (int)(t0 * SR);
    int len = (int)((dur + 0.9) * SR);
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double atk = t < 0.006 ? t / 0.006 : 1.0;
        double rel = t > dur ? exp(-(t - dur) * 5.0) : exp(-t * 1.2);
        double env = atk * rel * vel / n;
        double sL = 0.0, sR = 0.0;
        for (int k = 0; k < n; k++) {
            double f = midi_hz(notes[k]);
            double idx = 2.2 * exp(-t * 8.0) + 0.3;
            double v1 = sin(TWO_PI * (f * 0.9985) * t + idx * sin(TWO_PI * f * 14.0 * t) * exp(-t * 14.0) + idx * 0.6 * sin(TWO_PI * f * 2.0 * t));
            double v2 = sin(TWO_PI * (f * 1.0015) * t + idx * sin(TWO_PI * f * 14.0 * t) * exp(-t * 14.0) + idx * 0.6 * sin(TWO_PI * f * 2.0 * t));
            sL += v1; sR += v2;
        }
        L[s0 + i] += sL * env; R[s0 + i] += sR * env;
    }
}

/* Bright Poly-FM Brass Stabs (pure 1984 Tokyo City-Pop energy!) */
static void add_brass(double *L, double *R, int total, double t0, double dur, const int *notes, int n, double vel, double pan) {
    int s0 = (int)(t0 * SR);
    int len = (int)((dur + 0.25) * SR);
    double gL = vel * cos((pan + 1.0) * 0.25 * PI) / n;
    double gR = vel * sin((pan + 1.0) * 0.25 * PI) / n;
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double atk = t < 0.028 ? t / 0.028 : 1.0;
        double rel = t > dur ? exp(-(t - dur) * 14.0) : 1.0;
        double env = atk * rel;
        double br = 2.6 * (1.0 - exp(-t * 24.0)) * exp(-t * 2.2) + 0.9;
        double sum = 0.0;
        for (int k = 0; k < n; k++) {
            double f = midi_hz(notes[k]);
            sum += sin(TWO_PI * f * t + br * sin(TWO_PI * f * t));
        }
        L[s0 + i] += sum * env * gL;
        R[s0 + i] += sum * env * gR;
    }
}

/* Sparkling City-Pop Sunrise Synth Lead with smooth vibrato */
static void add_lead(double *L, double *R, int total, double t0, double dur, double midi, double vel, double pan) {
    int s0 = (int)(t0 * SR);
    int len = (int)((dur + 0.3) * SR);
    double f0 = midi_hz(midi);
    double gL = vel * cos((pan + 1.0) * 0.25 * PI);
    double gR = vel * sin((pan + 1.0) * 0.25 * PI);
    double ph = 0.0;
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double vib = 1.0 + 0.0045 * sin(TWO_PI * 5.6 * t) * fmin(1.0, t / 0.16);
        ph += TWO_PI * (f0 * vib) / SR;
        double atk = t < 0.012 ? t / 0.012 : 1.0;
        double rel = t > dur ? exp(-(t - dur) * 10.0) : exp(-t * 1.1);
        double v = (0.65 * sin(ph + 1.1 * sin(ph * 2.0)) + 0.35 * sin(ph * 3.0) * exp(-t * 4.0)) * atk * rel;
        L[s0 + i] += v * gL; R[s0 + i] += v * gR;
    }
}

/* 1984 Tight LinnDrum Kit */
static void add_kick(double *L, double *R, int total, double t0, double vel) {
    int s0 = (int)(t0 * SR), len = (int)(0.20 * SR);
    double ph = 0.0;
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double f = 50.0 + 135.0 * exp(-t * 48.0);
        ph += TWO_PI * f / SR;
        double click = 0.25 * rnd() * exp(-t * 180.0);
        double v = (sin(ph) * exp(-t * 15.0) + click) * vel;
        L[s0 + i] += v; R[s0 + i] += v;
    }
}

static void add_snare(double *L, double *R, int total, double t0, double vel) {
    int s0 = (int)(t0 * SR), len = (int)(0.19 * SR);
    double hp = 0.0, prev = 0.0;
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double n = rnd(); hp = 0.85 * (hp + n - prev); prev = n;
        double tone = sin(TWO_PI * (195.0 - 50.0 * t) * t) * exp(-t * 28.0);
        double snap = hp * exp(-t * 18.0);
        double v = (0.55 * tone + 0.65 * snap) * vel;
        L[s0 + i] += v * 0.96; R[s0 + i] += v * 1.04;
    }
}

static void add_hat(double *L, double *R, int total, double t0, double vel, int open) {
    int s0 = (int)(t0 * SR), len = (int)((open ? 0.22 : 0.055) * SR);
    double hp = 0.0, prev = 0.0;
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double n = rnd(); hp = 0.90 * (hp + n - prev); prev = n;
        double metal = sin(TWO_PI * 6350.0 * t) * sin(TWO_PI * 9420.0 * t);
        double v = (0.75 * hp + 0.25 * metal) * exp(-t * (open ? 14.0 : 65.0)) * vel;
        L[s0 + i] += v * 0.85; R[s0 + i] += v * 1.15;
    }
}

static void schroeder_hall(double *L, double *R, int n, double wet) {
    static const int cL[4] = {1307, 1451, 1597, 1741};
    static const int cR[4] = {1327, 1471, 1619, 1777};
    double *cbL[4], *cbR[4]; int ciL[4] = {0}, ciR[4] = {0};
    double lpL[4] = {0}, lpR[4] = {0};
    for (int k = 0; k < 4; k++) { cbL[k] = calloc(cL[k], sizeof(double)); cbR[k] = calloc(cR[k], sizeof(double)); }
    for (int i = 0; i < n; i++) {
        double inL = L[i], inR = R[i], oL = 0.0, oR = 0.0;
        for (int k = 0; k < 4; k++) {
            double yL = cbL[k][ciL[k]]; lpL[k] = 0.70 * yL + 0.30 * lpL[k];
            cbL[k][ciL[k]] = inL + 0.72 * lpL[k]; ciL[k] = (ciL[k] + 1) % cL[k]; oL += yL;
            double yR = cbR[k][ciR[k]]; lpR[k] = 0.70 * yR + 0.30 * lpR[k];
            cbR[k][ciR[k]] = inR + 0.72 * lpR[k]; ciR[k] = (ciR[k] + 1) % cR[k]; oR += yR;
        }
        L[i] = (1.0 - wet) * inL + wet * (oL * 0.25);
        R[i] = (1.0 - wet) * inR + wet * (oR * 0.25);
    }
    for (int k = 0; k < 4; k++) { free(cbL[k]); free(cbR[k]); }
}

static void write_wav(const char *path, const double *L, const double *R, int n) {
    FILE *f = fopen(path, "wb");
    if (!f) { perror("fopen"); exit(1); }
    uint32_t data_bytes = (uint32_t)n * 4, riff_size = 36 + data_bytes;
    uint16_t pcm = 1, ch = 2, align = 4, bits = 16;
    uint32_t sr = SR, br = SR * 4, fmt = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff_size, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    fwrite(&fmt, 4, 1, f); fwrite(&pcm, 2, 1, f); fwrite(&ch, 2, 1, f);
    fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data_bytes, 4, 1, f);
    for (int i = 0; i < n; i++) {
        int16_t sL = (int16_t)(tanh(L[i] * 0.94) * 30500.0);
        int16_t sR = (int16_t)(tanh(R[i] * 0.94) * 30500.0);
        fwrite(&sL, 2, 1, f); fwrite(&sR, 2, 1, f);
    }
    fclose(f);
}

int main(void) {
    /* 114 BPM Classic Japanese City-Pop "Royal Road" (IVmaj7 - V7 - iiim7 - vim7) — 28 bars (~59s) */
    const double beat = 60.0 / 114.0;
    const double s16 = beat * 0.25;
    const double bar = 4.0 * beat;
    const int total = (int)((29.5 * bar) * SR);
    double *L = calloc(total, sizeof(double));
    double *R = calloc(total, sizeof(double));

    static const int ch[4][4] = {
        {65, 69, 72, 76}, /* Fmaj7 */
        {67, 71, 74, 77}, /* G7    */
        {64, 67, 71, 74}, /* Em7   */
        {69, 72, 76, 79}, /* Am7   */
    };
    static const int roots[4] = {41, 43, 40, 45};
    /* Catchy 8-bar sunrise hook in A minor / C major */
    static const int hook_m[16] = {76, 79, 81, 84, 83, 79, 76, 74, 76, 79, 81, 86, 84, 83, 79, 81};

    for (int b = 0; b < 28; b++) {
        double t0 = b * bar;
        int ci = b % 4;
        int r = roots[ci];

        /* Tight 1984 City-Pop Drum Groove */
        add_kick(L, R, total, t0 + 0 * s16, 0.44);
        add_kick(L, R, total, t0 + 6 * s16, 0.34);
        add_kick(L, R, total, t0 + 10 * s16, 0.38);
        if (b % 2 == 1) add_kick(L, R, total, t0 + 14 * s16, 0.30);
        add_snare(L, R, total, t0 + 4 * s16, 0.38);
        add_snare(L, R, total, t0 + 12 * s16, 0.40);
        for (int s = 0; s < 16; s++) {
            int open = (s == 14);
            double vel = (s % 4 == 0) ? 0.14 : ((s % 2 == 0) ? 0.10 : 0.06);
            add_hat(L, R, total, t0 + s * s16, vel, open);
        }

        /* Funky Slap & Pop Octave Bassline */
        add_slap_bass(L, R, total, t0 + 0 * s16, 2.2 * s16, r, 0.38, 0);
        add_slap_bass(L, R, total, t0 + 3 * s16, 1.2 * s16, r + 12, 0.30, 1);
        add_slap_bass(L, R, total, t0 + 6 * s16, 1.8 * s16, r, 0.34, 0);
        add_slap_bass(L, R, total, t0 + 9 * s16, 1.2 * s16, r + 10, 0.28, 1);
        add_slap_bass(L, R, total, t0 + 10 * s16, 1.8 * s16, r + 12, 0.32, 1);
        add_slap_bass(L, R, total, t0 + 13 * s16, 1.5 * s16, r + 7, 0.30, 0);
        add_slap_bass(L, R, total, t0 + 15 * s16, 0.9 * s16, r + 12, 0.28, 1);

        /* Lush Chorused DX7 Electric Piano Syncopation */
        add_ep(L, R, total, t0 + 0 * s16, 5.5 * s16, ch[ci], 4, 0.26);
        add_ep(L, R, total, t0 + 6 * s16, 4.0 * s16, ch[ci], 4, 0.22);
        add_ep(L, R, total, t0 + 11 * s16, 4.5 * s16, ch[ci], 4, 0.24);

        /* Punchy FM Brass Stabs from bar 4 onward */
        if (b >= 4 && b < 26) {
            add_brass(L, R, total, t0 + 0 * s16, 2.2 * s16, ch[ci], 3, 0.20, -0.35);
            if (b % 2 == 1) {
                add_brass(L, R, total, t0 + 11 * s16, 1.5 * s16, ch[ci], 3, 0.18, 0.35);
                add_brass(L, R, total, t0 + 13 * s16, 2.2 * s16, ch[ci], 3, 0.22, 0.35);
            }
        }

        /* Sparkling City-Pop Lead Melody from bar 8 through bar 24 */
        if (b >= 8 && b < 24) {
            int mi = ((b - 8) * 2) % 16;
            add_lead(L, R, total, t0 + 2 * s16, 4.5 * s16, hook_m[mi], 0.20, -0.20);
            add_lead(L, R, total, t0 + 8 * s16, 5.0 * s16, hook_m[mi + 1], 0.22, 0.22);
        }
    }

    /* Big glittering final Cmaj9 brass + EP resolve at bar 28! */
    static const int fin[4] = {60, 64, 67, 74};
    add_ep(L, R, total, 28.0 * bar, 4.5 * beat, fin, 4, 0.30);
    add_brass(L, R, total, 28.0 * bar, 3.0 * beat, fin, 4, 0.24, 0.0);
    add_slap_bass(L, R, total, 28.0 * bar, 4.0 * beat, 36, 0.38, 0);

    schroeder_hall(L, R, total, 0.22);

    double peak = 1e-6;
    for (int i = 0; i < total; i++) { double m = fmax(fabs(L[i]), fabs(R[i])); if (m > peak) peak = m; }
    double norm = 0.86 / peak;
    for (int i = 0; i < total; i++) { L[i] *= norm; R[i] *= norm; }

    write_wav("34_shibuya_sunrise_city_funk.wav", L, R, total);
    free(L); free(R);
    printf("🌆 Rendered 34_shibuya_sunrise_city_funk.wav cleanly (pure C99)!\n");
    return 0;
}
