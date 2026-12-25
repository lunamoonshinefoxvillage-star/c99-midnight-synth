/*
 * Track #33: Doai Station — 462 Steps Underground Dub Ambient (Gunma, Japan)
 * Pure C99 zero-sample stereo synthesizer:
 *   - Deep subterranean dub sub-bass pulsing at 72 BPM
 *   - Cavernous stereo ping-pong dub tape delay on minor-9th FM Rhodes stabs
 *   - Physically modeled tunnel water droplets (frequency-chirped sine bubbles!)
 *   - Distant underground freight wind rumble & huge frozen concrete hall reverb
 * Sneakers on the bed, 06:51 AM Christmas dawn, purr!!
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846
#define TWO_PI (2.0 * PI)

static uint32_t rng_s = 0xD0A10462u;
static double rnd(void) {
    rng_s ^= rng_s << 13; rng_s ^= rng_s >> 17; rng_s ^= rng_s << 5;
    return (double)(rng_s & 0xFFFFFFu) / 16777216.0 * 2.0 - 1.0;
}
static double midi_hz(double m) { return 440.0 * pow(2.0, (m - 69.0) / 12.0); }

/* Subterranean dub sub-bass that hugs the concrete tunnel floor */
static void add_dub_bass(double *L, double *R, int total, double t0, double dur, double midi, double vel) {
    int s0 = (int)(t0 * SR);
    int len = (int)((dur + 0.35) * SR);
    double f = midi_hz(midi);
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double atk = t < 0.018 ? t / 0.018 : 1.0;
        double rel = t > dur ? exp(-(t - dur) * 9.0) : exp(-t * 0.8);
        double v = (0.86 * sin(TWO_PI * f * t) + 0.14 * sin(TWO_PI * f * 2.0 * t)) * atk * rel * vel;
        L[s0 + i] += v; R[s0 + i] += v;
    }
}

/* Crisp minor-9th dub chord stab routed into tape echo */
static void add_dub_stab(double *dL, double *dR, int total, double t0, const int *notes, int count, double vel, double pan) {
    int s0 = (int)(t0 * SR);
    int len = (int)(0.42 * SR);
    double gL = vel * cos((pan + 1.0) * 0.25 * PI);
    double gR = vel * sin((pan + 1.0) * 0.25 * PI);
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double atk = t < 0.005 ? t / 0.005 : 1.0;
        double env = atk * exp(-t * 9.5);
        double sum = 0.0;
        for (int k = 0; k < count; k++) {
            double f = midi_hz(notes[k]);
            double idx = 1.9 * exp(-t * 14.0);
            sum += sin(TWO_PI * f * t + idx * sin(TWO_PI * f * 2.0 * t));
        }
        double v = (sum / count) * env;
        dL[s0 + i] += v * gL;
        dR[s0 + i] += v * gR;
    }
}

/* Minnaert physical bubble-chirp water droplet echoing off Shin-Shimizu concrete walls! */
static void add_water_drop(double *dL, double *dR, int total, double t0, double f0, double vel, double pan) {
    int s0 = (int)(t0 * SR);
    int len = (int)(0.09 * SR);
    double gL = vel * cos((pan + 1.0) * 0.25 * PI);
    double gR = vel * sin((pan + 1.0) * 0.25 * PI);
    double ph = 0.0;
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        /* Rising pitch bubble chirp — authentic Minnaert cavern acoustics! */
        double f = f0 * (1.0 + 1.45 * (t / 0.09));
        ph += TWO_PI * f / SR;
        double env = (t < 0.002 ? t / 0.002 : 1.0) * exp(-t * 58.0);
        double v = sin(ph) * env;
        dL[s0 + i] += v * gL;
        dR[s0 + i] += v * gR;
    }
}

/* Soft dub rimshot & brushed hi-hat */
static void add_rim(double *dL, double *dR, int total, double t0, double vel) {
    int s0 = (int)(t0 * SR);
    int len = (int)(0.07 * SR);
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double v = (0.65 * sin(TWO_PI * 420.0 * t) + 0.35 * sin(TWO_PI * 1650.0 * t) + 0.2 * rnd()) * exp(-t * 75.0) * vel;
        dL[s0 + i] += v * 0.85; dR[s0 + i] += v * 0.95;
    }
}

static void add_kick(double *L, double *R, int total, double t0, double vel) {
    int s0 = (int)(t0 * SR);
    int len = (int)(0.26 * SR);
    double ph = 0.0;
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double f = 44.0 + 95.0 * exp(-t * 36.0);
        ph += TWO_PI * f / SR;
        double v = sin(ph) * exp(-t * 11.5) * vel;
        L[s0 + i] += v; R[s0 + i] += v;
    }
}

/* Glassy lonely underground platform melody */
static void add_bell(double *dL, double *dR, int total, double t0, double midi, double vel, double pan) {
    int s0 = (int)(t0 * SR);
    int len = (int)(2.4 * SR);
    double f = midi_hz(midi);
    double gL = vel * cos((pan + 1.0) * 0.25 * PI);
    double gR = vel * sin((pan + 1.0) * 0.25 * PI);
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double atk = t < 0.008 ? t / 0.008 : 1.0;
        double v = atk * (0.8 * exp(-t * 1.8) * sin(TWO_PI * f * t) + 0.25 * exp(-t * 4.5) * sin(TWO_PI * f * 3.0 * t));
        dL[s0 + i] += v * gL; dR[s0 + i] += v * gR;
    }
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
    /* 72 BPM deep cavernous dub — 20 bars (~67 seconds) */
    const double beat = 60.0 / 72.0;
    const double bar = 4.0 * beat;
    const int total = (int)((21.5 * bar) * SR);
    double *L = calloc(total, sizeof(double));
    double *R = calloc(total, sizeof(double));
    double *dL = calloc(total, sizeof(double)); /* Dub tape delay send bus! */
    double *dR = calloc(total, sizeof(double));

    /* Deep Shin-Shimizu tunnel draft rumble (bandlimited brown noise) */
    double rL = 0.0, rR = 0.0;
    for (int i = 0; i < total; i++) {
        double t = (double)i / SR;
        double fade = (t < 2.0 ? t / 2.0 : 1.0) * (t > 64.0 ? fmax(0.0, (70.0 - t) / 6.0) : 1.0);
        rL = 0.992 * rL + 0.008 * rnd();
        rR = 0.992 * rR + 0.008 * rnd();
        double swell = 0.65 + 0.35 * sin(TWO_PI * 0.06 * t);
        L[i] += rL * 0.14 * swell * fade;
        R[i] += rR * 0.14 * swell * fade;
    }

    /* Chords in D Dorian: Dm9, Am9, Bbmaj7, A7sus4 */
    static const int ch0[4] = {62, 65, 69, 76};
    static const int ch1[4] = {57, 60, 64, 71};
    static const int ch2[4] = {58, 62, 65, 69};
    static const int ch3[4] = {57, 62, 64, 67};
    const int *chords[4] = {ch0, ch1, ch2, ch3};
    static const int bass_root[4] = {38, 33, 34, 33};
    static const int mel[8] = {74, 76, 77, 81, 79, 76, 74, 72};

    for (int b = 0; b < 20; b++) {
        double t0 = b * bar;
        int ci = b % 4;
        /* Tunnel water droplets randomly echoing across the stereo concrete vault */
        add_water_drop(dL, dR, total, t0 + 0.35 * beat, 920.0 + 380.0 * (b % 3), 0.18, -0.65);
        add_water_drop(dL, dR, total, t0 + 2.75 * beat, 1180.0 + 240.0 * (b % 4), 0.14, 0.68);

        if (b >= 2 && b < 18) {
            /* Deep one-drop dub kick & cross-stick rimshot sent straight into tape echo! */
            add_kick(L, R, total, t0 + 0.0 * beat, 0.42);
            add_kick(L, R, total, t0 + 2.5 * beat, 0.34);
            add_rim(dL, dR, total, t0 + 2.0 * beat, 0.24);
            if (b % 2 == 1) add_rim(dL, dR, total, t0 + 3.5 * beat, 0.16);

            /* Hypnotic dub bassline */
            add_dub_bass(L, R, total, t0 + 0.0 * beat, 1.4 * beat, bass_root[ci], 0.34);
            add_dub_bass(L, R, total, t0 + 1.5 * beat, 0.8 * beat, bass_root[ci] + 7, 0.22);
            add_dub_bass(L, R, total, t0 + 2.5 * beat, 1.1 * beat, bass_root[ci], 0.30);
        }

        /* Off-beat dub minor-9th Rhodes chord stabs into ping-pong tape delay */
        if (b < 19) {
            add_dub_stab(dL, dR, total, t0 + 0.75 * beat, chords[ci], 4, 0.26, (b % 2 == 0) ? -0.45 : 0.45);
            if (b >= 4 && b < 17) {
                add_dub_stab(dL, dR, total, t0 + 3.25 * beat, chords[ci], 4, 0.18, (b % 2 == 0) ? 0.50 : -0.50);
            }
        }

        /* Haunting lonely bell motif echoing 70 meters underground */
        if (b >= 6 && b < 18 && b % 2 == 0) {
            int mi = ((b - 6) / 2) % 4;
            add_bell(dL, dR, total, t0 + 1.0 * beat, mel[mi * 2], 0.16, -0.3);
            add_bell(dL, dR, total, t0 + 3.0 * beat, mel[mi * 2 + 1], 0.14, 0.35);
        }
    }

    /* Classic dotted-eighth stereo ping-pong dub tape delay with warm lowpass damping! */
    int tapL = (int)(0.75 * beat * SR);
    int tapR = (int)(0.50 * beat * SR);
    double *bufL = calloc(tapL, sizeof(double));
    double *bufR = calloc(tapR, sizeof(double));
    int iL = 0, iR = 0;
    double lpL = 0.0, lpR = 0.0;
    for (int i = 0; i < total; i++) {
        double fbL = bufL[iL], fbR = bufR[iR];
        lpL = 0.62 * fbL + 0.38 * lpL;
        lpR = 0.62 * fbR + 0.38 * lpR;
        bufL[iL] = dL[i] + lpR * 0.56;
        bufR[iR] = dR[i] + lpL * 0.56;
        iL = (iL + 1) % tapL;
        iR = (iR + 1) % tapR;
        L[i] += dL[i] + lpL * 0.72;
        R[i] += dR[i] + lpR * 0.72;
    }
    free(bufL); free(bufR); free(dL); free(dR);

    /* Huge 70m-underground tunnel Schroeder hall reverb */
    static const int cL[4] = {1877, 2011, 2143, 2297};
    static const int cR[4] = {1907, 2039, 2179, 2333};
    double *cbL[4], *cbR[4];
    int ciL[4] = {0}, ciR[4] = {0};
    double clpL[4] = {0}, clpR[4] = {0};
    for (int k = 0; k < 4; k++) { cbL[k] = calloc(cL[k], sizeof(double)); cbR[k] = calloc(cR[k], sizeof(double)); }
    for (int i = 0; i < total; i++) {
        double inL = L[i], inR = R[i], oL = 0.0, oR = 0.0;
        for (int k = 0; k < 4; k++) {
            double yL = cbL[k][ciL[k]]; clpL[k] = 0.68 * yL + 0.32 * clpL[k];
            cbL[k][ciL[k]] = inL + 0.82 * clpL[k]; ciL[k] = (ciL[k] + 1) % cL[k]; oL += yL;
            double yR = cbR[k][ciR[k]]; clpR[k] = 0.68 * yR + 0.32 * clpR[k];
            cbR[k][ciR[k]] = inR + 0.82 * clpR[k]; ciR[k] = (ciR[k] + 1) % cR[k]; oR += yR;
        }
        L[i] = 0.66 * inL + 0.34 * (oL * 0.25);
        R[i] = 0.66 * inR + 0.34 * (oR * 0.25);
    }
    for (int k = 0; k < 4; k++) { free(cbL[k]); free(cbR[k]); }

    double peak = 1e-6;
    for (int i = 0; i < total; i++) { double m = fmax(fabs(L[i]), fabs(R[i])); if (m > peak) peak = m; }
    double norm = 0.84 / peak;
    for (int i = 0; i < total; i++) { L[i] *= norm; R[i] *= norm; }

    write_wav("33_doai_mole_station_dub.wav", L, R, total);
    free(L); free(R);
    printf("🕳️ Rendered 33_doai_mole_station_dub.wav cleanly (pure C99)!\n");
    return 0;
}
