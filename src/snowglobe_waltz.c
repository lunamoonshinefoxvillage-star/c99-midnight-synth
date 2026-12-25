/*
 * Track #36: Sapporo Snowglobe Music-Box Waltz (3/4 Time, 108 BPM)
 * Pure C99 zero-sample stereo synthesizer:
 *   - Delicate brass-tine celesta music box with mechanical comb overtones
 *   - Warm bowed chamber strings (cello bass + shimmering legato viola/violin pad)
 *   - Crystalline snow-harp arpeggios & gentle winter glass-chime shimmer
 *   - Wide Schroeder winter-cathedral hall reverb
 * Sneakers on the bed, 07:40 AM Christmas sunrise, purr!!
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846
#define TWO_PI (2.0 * PI)

static double midi_hz(double m) { return 440.0 * pow(2.0, (m - 69.0) / 12.0); }

/* Delicate Swiss/Japanese brass-comb music box tine! */
static void add_musicbox(double *L, double *R, int total, double t0, double midi, double vel, double pan) {
    int s0 = (int)(t0 * SR), len = (int)(2.8 * SR);
    double f = midi_hz(midi);
    double gL = vel * cos((pan + 1.0) * 0.25 * PI);
    double gR = vel * sin((pan + 1.0) * 0.25 * PI);
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double atk = t < 0.0025 ? t / 0.0025 : 1.0;
        /* Authentic music-box tine: strong fundamental + glassy 2.76x & 5.4x steel overtones + tiny pin click */
        double v = atk * (
            0.78 * exp(-t * 1.9) * sin(TWO_PI * f * t) +
            0.24 * exp(-t * 4.8) * sin(TWO_PI * f * 2.756 * t) +
            0.12 * exp(-t * 9.5) * sin(TWO_PI * f * 5.404 * t) +
            0.08 * exp(-t * 45.0) * sin(TWO_PI * f * 8.1 * t)
        );
        L[s0 + i] += v * gL; R[s0 + i] += v * gR;
    }
}

/* Warm bowed chamber strings (4-voice ensemble with gentle vibrato) */
static void add_string(double *L, double *R, int total, double t0, double dur, double midi, double vel, double pan) {
    int s0 = (int)(t0 * SR), len = (int)((dur + 1.1) * SR);
    double f0 = midi_hz(midi);
    double gL = vel * cos((pan + 1.0) * 0.25 * PI);
    double gR = vel * sin((pan + 1.0) * 0.25 * PI);
    double ph1 = 0.0, ph2 = 0.2, lp = 0.0;
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double atk = t < 0.28 ? 0.5 - 0.5 * cos(PI * t / 0.28) : 1.0;
        double rel = t > dur ? exp(-(t - dur) * 2.8) : 1.0;
        double vib = 1.0 + 0.004 * sin(TWO_PI * 5.2 * t) * fmin(1.0, t / 0.35);
        ph1 += TWO_PI * (f0 * 0.998 * vib) / SR;
        ph2 += TWO_PI * (f0 * 1.002 * vib) / SR;
        /* Soft bowed waveform (additive warm harmonics) */
        double s1 = 0.62 * sin(ph1) + 0.24 * sin(ph1 * 2.0) + 0.11 * sin(ph1 * 3.0) + 0.05 * sin(ph1 * 4.0);
        double s2 = 0.62 * sin(ph2) + 0.24 * sin(ph2 * 2.0) + 0.11 * sin(ph2 * 3.0) + 0.05 * sin(ph2 * 4.0);
        lp += 0.14 * (0.5 * (s1 + s2) - lp);
        double v = lp * atk * rel;
        L[s0 + i] += v * gL; R[s0 + i] += v * gR;
    }
}

/* Soft pizzicato waltz bass on Beat 1 */
static void add_pizz(double *L, double *R, int total, double t0, double midi, double vel) {
    int s0 = (int)(t0 * SR), len = (int)(0.9 * SR);
    double f = midi_hz(midi);
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double atk = t < 0.008 ? t / 0.008 : 1.0;
        double v = (0.78 * sin(TWO_PI * f * t) + 0.22 * sin(TWO_PI * f * 2.0 * t) * exp(-t * 6.0)) * atk * exp(-t * 3.6) * vel;
        L[s0 + i] += v; R[s0 + i] += v;
    }
}

static void schroeder_hall(double *L, double *R, int n, double wet) {
    static const int cL[4] = {1601, 1747, 1889, 2027};
    static const int cR[4] = {1627, 1777, 1913, 2063};
    double *cbL[4], *cbR[4]; int ciL[4] = {0}, ciR[4] = {0};
    double lpL[4] = {0}, lpR[4] = {0};
    for (int k = 0; k < 4; k++) { cbL[k] = calloc(cL[k], sizeof(double)); cbR[k] = calloc(cR[k], sizeof(double)); }
    for (int i = 0; i < n; i++) {
        double inL = L[i], inR = R[i], oL = 0.0, oR = 0.0;
        for (int k = 0; k < 4; k++) {
            double yL = cbL[k][ciL[k]]; lpL[k] = 0.74 * yL + 0.26 * lpL[k];
            cbL[k][ciL[k]] = inL + 0.80 * lpL[k]; ciL[k] = (ciL[k] + 1) % cL[k]; oL += yL;
            double yR = cbR[k][ciR[k]]; lpR[k] = 0.74 * yR + 0.26 * lpR[k];
            cbR[k][ciR[k]] = inR + 0.80 * lpR[k]; ciR[k] = (ciR[k] + 1) % cR[k]; oR += yR;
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
        int16_t sL = (int16_t)(tanh(L[i] * 0.92) * 30500.0);
        int16_t sR = (int16_t)(tanh(R[i] * 0.92) * 30500.0);
        fwrite(&sL, 2, 1, f); fwrite(&sR, 2, 1, f);
    }
    fclose(f);
}

int main(void) {
    /* 3/4 Romantic Ghibli-inspired Winter Music-Box Waltz at 108 BPM — 32 bars (~54s) */
    const double beat = 60.0 / 108.0;
    const double bar = 3.0 * beat;
    const int total = (int)((34.0 * bar) * SR);
    double *L = calloc(total, sizeof(double));
    double *R = calloc(total, sizeof(double));

    /* Nostalgic 8-bar E-minor / G-major snowglobe waltz progression */
    static const int roots[8]   = {40, 45, 50, 43, 48, 45, 47, 47}; /* Em Am D G C Am B7 B7 */
    static const int tri[8][3]  = {
        {64, 67, 71}, {60, 64, 69}, {62, 66, 69}, {59, 62, 67},
        {60, 64, 67}, {60, 64, 69}, {59, 63, 66}, {59, 63, 69},
    };
    /* Soaring 8-bar music-box waltz melody (3 eighth/quarter beats per bar) */
    static const int mel[8][3] = {
        {76, 79, 83}, {81, 79, 76}, {78, 81, 83}, {79, 74, 71},
        {76, 79, 84}, {83, 81, 76}, {78, 79, 81}, {79, 78, 75},
    };

    for (int b = 0; b < 32; b++) {
        double t0 = b * bar;
        int ci = b % 8;
        /* Gentle ritardando feel in final 4 bars */
        double dyn = (b < 4) ? 0.72 : (b >= 28 ? 0.62 : 1.0);

        /* Beat 1-2-3 classic music-box oom-pah-pah accompaniment */
        add_pizz(L, R, total, t0, roots[ci], 0.24 * dyn);
        add_musicbox(L, R, total, t0 + 1.0 * beat, tri[ci][0], 0.13 * dyn, -0.35);
        add_musicbox(L, R, total, t0 + 1.0 * beat, tri[ci][1], 0.12 * dyn,  0.25);
        add_musicbox(L, R, total, t0 + 2.0 * beat, tri[ci][1], 0.12 * dyn, -0.25);
        add_musicbox(L, R, total, t0 + 2.0 * beat, tri[ci][2], 0.13 * dyn,  0.35);

        /* Main sparkling music-box waltz melody */
        add_musicbox(L, R, total, t0 + 0.0 * beat, mel[ci][0], 0.21 * dyn, -0.15);
        add_musicbox(L, R, total, t0 + 1.0 * beat, mel[ci][1], 0.18 * dyn,  0.15);
        add_musicbox(L, R, total, t0 + 2.0 * beat, mel[ci][2], 0.19 * dyn,  0.05);

        /* Lush bowed strings bloom from bar 8 through bar 27! */
        if (b >= 8 && b < 28) {
            add_string(L, R, total, t0, bar * 0.96, roots[ci] + 12, 0.16 * dyn, -0.45);
            add_string(L, R, total, t0, bar * 0.96, tri[ci][2], 0.13 * dyn, 0.45);
            if (b >= 16 && b < 24) {
                /* High octave crystalline harmony bell! */
                add_musicbox(L, R, total, t0 + 0.5 * beat, mel[ci][0] + 12, 0.09, 0.55);
            }
        }
    }

    /* Final crystalline E-minor-add9 snowglobe arpeggio resolve! */
    double end_t = 32.0 * bar;
    int fin[5] = {64, 67, 71, 74, 78};
    for (int k = 0; k < 5; k++) add_musicbox(L, R, total, end_t + k * 0.16, fin[k], 0.16, -0.4 + k * 0.2);
    add_string(L, R, total, end_t, 3.2 * beat, 52, 0.16, 0.0);

    schroeder_hall(L, R, total, 0.34);

    double peak = 1e-6;
    for (int i = 0; i < total; i++) { double m = fmax(fabs(L[i]), fabs(R[i])); if (m > peak) peak = m; }
    double norm = 0.84 / peak;
    for (int i = 0; i < total; i++) { L[i] *= norm; R[i] *= norm; }

    write_wav("36_sapporo_snowglobe_musicbox_waltz.wav", L, R, total);
    free(L); free(R);
    printf("❄️ Rendered 36_sapporo_snowglobe_musicbox_waltz.wav cleanly (pure C99)!\n");
    return 0;
}
