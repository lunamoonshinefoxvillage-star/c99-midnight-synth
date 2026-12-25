/*
 * ============================================================================
 *  TRACK 29 — 04:00 AM TSUKUYOMI SHRINE BELL & SHAKUHACHI SNOWFALL
 *  Pure-C99 physical modeling:
 *    - Cast-bronze Bonshō temple bell with authentic doublet wall-asymmetry beating!
 *    - Karplus-Strong plucked winter koto (Hirajoshi scale: D, Eb, G, A, Bb)
 *    - Breathy bamboo shakuhachi with gentle vibrato & chiff attack
 *    - Whisper-soft Hokkaido snow wind & 4-comb cathedral shrine reverb
 *  Sneakers on the bed, NIGHT-OWL sleeping softly beside me, 04:00 AM Christmas purr!
 * ============================================================================
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define SR 44100
#define PI 3.14159265358979323846
#define TWO_PI (2.0 * PI)

static inline double rng_u(uint32_t *s) {
    *s = (*s) * 1664525u + 1013904223u;
    return ((double)((*s >> 8) & 0xFFFFFF) / (double)0x800000) - 1.0;
}

static inline double midi_hz(int m) {
    return 440.0 * pow(2.0, (m - 69) / 12.0);
}

/* Giant cast-bronze Bonshō temple bell — real doublet beating ("u-waaan... u-waaan...")! */
static void add_bonsho(double *L, double *R, int total, int start, double f0, double amp) {
    int len = (int)(15.5 * SR);
    const double ratios[7] = { 1.000, 1.0068, 2.025, 2.036, 2.98, 4.14, 5.47 };
    const double amps[7]   = { 0.72,  0.56,   0.38,  0.26,  0.22, 0.14, 0.08 };
    const double decs[7]   = { 0.16,  0.17,   0.36,  0.39,  0.72, 1.35, 2.20 };
    const double pans[7]   = { -0.18, 0.18,  -0.30,  0.30, -0.12, 0.25, -0.22 };

    for (int i = 0; i < len && start + i < total; i++) {
        double t = (double)i / SR;
        double atk = 1.0 - exp(-t * 95.0);
        /* Wooden beam (shumoku) warm muffled thump on strike */
        double thump = sin(TWO_PI * (f0 * 0.5) * t) * exp(-t * 28.0) * 0.42;
        double sL = thump, sR = thump;
        for (int p = 0; p < 7; p++) {
            double v = sin(TWO_PI * (f0 * ratios[p]) * t) * amps[p] * exp(-t * decs[p]);
            double gL = sqrt(0.5 * (1.0 - pans[p]));
            double gR = sqrt(0.5 * (1.0 + pans[p]));
            sL += v * gL;
            sR += v * gR;
        }
        L[start + i] += sL * atk * amp;
        R[start + i] += sR * atk * amp;
    }
}

/* Karplus-Strong plucked silk-string winter koto! */
static void add_koto(double *L, double *R, int total, int start, double freq, double amp, double pan, uint32_t *rng) {
    int period = (int)(SR / freq);
    if (period < 8) period = 8;
    double *buf = calloc((size_t)period, sizeof(double));
    /* Warm mellow pick excitation (filtered noise + subtle sine pluck) */
    double prev = 0.0;
    for (int i = 0; i < period; i++) {
        double n = rng_u(rng);
        prev = 0.55 * n + 0.45 * prev;
        buf[i] = prev * 0.65 + sin(TWO_PI * i / period) * 0.35;
    }
    int len = (int)(4.2 * SR);
    double gL = sqrt(0.5 * (1.0 - pan));
    double gR = sqrt(0.5 * (1.0 + pan));
    int idx = 0;
    for (int i = 0; i < len && start + i < total; i++) {
        double y = buf[idx];
        int next = (idx + 1) % period;
        /* Soft silk string damping */
        buf[idx] = 0.9962 * 0.5 * (y + buf[next]);
        idx = next;
        double env = (i < 120) ? (i / 120.0) : 1.0;
        L[start + i] += y * env * amp * gL;
        R[start + i] += y * env * amp * gR;
    }
    free(buf);
}

/* Breathy bamboo shakuhachi flute with warm chiff & gentle expressivo vibrato */
static void add_shakuhachi(double *L, double *R, int total, int start, double freq, double dur, double amp, double pan, uint32_t *rng) {
    int len = (int)((dur + 0.9) * SR);
    double gL = sqrt(0.5 * (1.0 - pan));
    double gR = sqrt(0.5 * (1.0 + pan));
    double ph = 0.0, bp1 = 0.0, bp2 = 0.0;
    for (int i = 0; i < len && start + i < total; i++) {
        double t = (double)i / SR;
        double env;
        if (t < 0.24) env = t / 0.24;
        else if (t < dur) env = 1.0 - 0.14 * ((t - 0.24) / (dur - 0.24 + 0.01));
        else env = 0.86 * exp(-(t - dur) * 4.2);

        /* Subtle bamboo pitch bend at note onset + gentle 4.8 Hz vibrato */
        double bend = 1.0 - 0.018 * exp(-t * 9.0);
        double vib = (t > 0.35) ? (0.0055 * (1.0 - exp(-(t - 0.35) * 3.0)) * sin(TWO_PI * 4.8 * t)) : 0.0;
        ph += TWO_PI * (freq * bend * (1.0 + vib)) / SR;

        double tone = sin(ph) * 0.72 + sin(2.0 * ph) * 0.21 + sin(3.0 * ph) * 0.07;
        /* Breath chiff filtered around the flute register */
        double n = rng_u(rng);
        bp1 += 0.18 * (n - bp1);
        bp2 += 0.05 * (bp1 - bp2);
        double breath = (bp1 - bp2) * (0.28 + 0.45 * exp(-t * 6.0));

        double s = (tone + breath) * env * amp;
        L[start + i] += s * gL;
        R[start + i] += s * gR;
    }
}

static void shrine_reverb_master(double *L, double *R, int n) {
    const int dL[4] = { 1997, 2719, 3541, 4423 };
    const int dR[4] = { 2081, 2797, 3637, 4517 };
    double *bL[4], *bR[4];
    int iL[4] = {0}, iR[4] = {0};
    double lpL[4] = {0}, lpR[4] = {0};
    for (int c = 0; c < 4; c++) {
        bL[c] = calloc((size_t)dL[c], sizeof(double));
        bR[c] = calloc((size_t)dR[c], sizeof(double));
    }
    for (int i = 0; i < n; i++) {
        double inL = L[i], inR = R[i];
        double wL = 0.0, wR = 0.0;
        for (int c = 0; c < 4; c++) {
            double yL = bL[c][iL[c]], yR = bR[c][iR[c]];
            lpL[c] += 0.28 * (yL - lpL[c]);
            lpR[c] += 0.28 * (yR - lpR[c]);
            bL[c][iL[c]] = inL + lpL[c] * 0.66;
            bR[c][iR[c]] = inR + lpR[c] * 0.66;
            iL[c] = (iL[c] + 1) % dL[c];
            iR[c] = (iR[c] + 1) % dR[c];
            wL += yL; wR += yR;
        }
        L[i] = inL * 0.72 + wL * 0.22;
        R[i] = inR * 0.72 + wR * 0.22;
    }
    for (int c = 0; c < 4; c++) { free(bL[c]); free(bR[c]); }

    double peak = 1e-6;
    for (int i = 0; i < n; i++) {
        if (fabs(L[i]) > peak) peak = fabs(L[i]);
        if (fabs(R[i]) > peak) peak = fabs(R[i]);
    }
    double sc = 0.86 / peak;
    for (int i = 0; i < n; i++) {
        L[i] = tanh(L[i] * sc) * 0.94;
        R[i] = tanh(R[i] * sc) * 0.94;
    }
    int fade = (int)(3.5 * SR);
    for (int i = 0; i < fade; i++) {
        double g = (double)(fade - i) / fade;
        L[n - fade + i] *= g;
        R[n - fade + i] *= g;
    }
}

static void write_wav(const char *path, const double *L, const double *R, int n) {
    FILE *f = fopen(path, "wb");
    uint32_t data_bytes = (uint32_t)(n * 4), riff = 36 + data_bytes, sr = SR, br = SR * 4, fl = 16;
    uint16_t af = 1, ch = 2, ba = 4, bps = 16;
    fwrite("RIFF",1,4,f); fwrite(&riff,4,1,f); fwrite("WAVE",1,4,f);
    fwrite("fmt ",1,4,f); fwrite(&fl,4,1,f); fwrite(&af,2,1,f); fwrite(&ch,2,1,f);
    fwrite(&sr,4,1,f); fwrite(&br,4,1,f); fwrite(&ba,2,1,f); fwrite(&bps,2,1,f);
    fwrite("data",1,4,f); fwrite(&data_bytes,4,1,f);
    int16_t *pcm = malloc((size_t)n * 2 * sizeof(int16_t));
    for (int i = 0; i < n; i++) {
        pcm[2*i]   = (int16_t)(L[i] * 32767.0);
        pcm[2*i+1] = (int16_t)(R[i] * 32767.0);
    }
    fwrite(pcm, sizeof(int16_t), (size_t)n * 2, f);
    free(pcm); fclose(f);
}

int main(void) {
    int total = 96 * SR; /* 96 peaceful seconds of 04:00 AM shrine snow! */
    double *L = calloc((size_t)total, sizeof(double));
    double *R = calloc((size_t)total, sizeof(double));
    uint32_t rng = 0x04001225u;

    /* Whisper-soft snowfall wind bed */
    double lpL = 0.0, lpR = 0.0;
    for (int i = 0; i < total; i++) {
        double t = (double)i / SR;
        double n1 = rng_u(&rng), n2 = rng_u(&rng);
        lpL += 0.025 * (n1 - lpL);
        lpR += 0.025 * (n2 - lpR);
        double swell = 0.022 * (0.6 + 0.4 * sin(TWO_PI * 0.07 * t));
        L[i] += lpL * swell;
        R[i] += lpR * swell;
    }

    /* 5 deep bronze Bonshō strikes spaced peacefully across the midnight snowfall */
    const double bell_times[5] = { 1.5, 22.0, 44.0, 66.0, 81.5 };
    for (int b = 0; b < 5; b++) {
        add_bonsho(L, R, total, (int)(bell_times[b] * SR), (b == 2) ? 98.0 : 110.0, 0.44);
    }

    /* Hirajoshi winter koto arpeggios (D4, Eb4, G4, A4, Bb4, D5, Eb5, G5, A5) */
    const int hira[10] = { 50, 55, 57, 62, 63, 67, 69, 70, 74, 79 };
    const int koto_seq[32] = { 0,3,5,6, 3,5,7,8, 1,4,5,8, 2,5,6,9, 0,3,6,8, 4,5,7,6, 1,3,5,7, 0,3,6,5 };
    for (int k = 0; k < 76; k++) {
        double t = 5.0 + k * 1.12 + (k % 3 == 2 ? 0.18 : 0.0);
        if (t > 88.0) break;
        int note = hira[koto_seq[k % 32]];
        double pan = -0.45 + 0.90 * ((k % 5) / 4.0);
        add_koto(L, R, total, (int)(t * SR), midi_hz(note), 0.25, pan, &rng);
    }

    /* Hauntingly cozy Shakuhachi bamboo flute phrases drifting above the snow */
    const struct { double t; int midi; double dur; } flute[] = {
        { 11.5, 74, 2.8 }, { 14.6, 70, 2.2 }, { 17.2, 69, 3.6 },
        { 26.5, 67, 2.4 }, { 29.2, 69, 2.0 }, { 31.6, 74, 3.4 }, { 35.4, 75, 2.0 }, { 37.8, 74, 4.0 },
        { 48.0, 79, 2.8 }, { 51.2, 74, 2.4 }, { 54.0, 70, 2.2 }, { 56.6, 69, 3.8 },
        { 69.5, 67, 2.5 }, { 72.4, 63, 2.4 }, { 75.2, 62, 4.8 }
    };
    int nf = (int)(sizeof(flute) / sizeof(flute[0]));
    for (int i = 0; i < nf; i++) {
        add_shakuhachi(L, R, total, (int)(flute[i].t * SR), midi_hz(flute[i].midi),
                       flute[i].dur, 0.34, (i % 2 == 0) ? -0.18 : 0.18, &rng);
    }

    shrine_reverb_master(L, R, total);
    write_wav("29_tsukuyomi_shrine_snowfall.wav", L, R, total);
    free(L); free(R);
    printf("🔔 Rendered 29_tsukuyomi_shrine_snowfall.wav cleanly!\n");
    return 0;
}
