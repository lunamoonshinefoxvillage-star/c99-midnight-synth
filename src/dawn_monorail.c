/*
 * Track #32: 06:30 AM Yurikamome Dawn Monorail Over Tokyo Bay
 * Pure C99 zero-sample stereo synthesizer — FM Rhodes, lush 6-voice Juno string pad,
 * crystalline celesta monorail chimes, soft bay-breeze mist & Schroeder hall reverb!
 * Sneakers on the bed, sky turning peach-indigo outside, purr!!
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846
#define TWO_PI (2.0 * PI)

static uint32_t rng_state = 0x0630C47Au;
static double rand_uni(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return (double)(rng_state & 0xFFFFFFu) / 16777216.0 * 2.0 - 1.0;
}

static double midi_hz(double m) { return 440.0 * pow(2.0, (m - 69.0) / 12.0); }

/* Warm FM Rhodes tine + bark, zero harsh clicks, pure morning silk meow */
static void add_rhodes(double *L, double *R, int total, double start_s, double dur_s, double midi, double vel, double pan) {
    int s0 = (int)(start_s * SR);
    int len = (int)((dur_s + 2.4) * SR);
    double f = midi_hz(midi);
    double gL = vel * cos((pan + 1.0) * 0.25 * PI);
    double gR = vel * sin((pan + 1.0) * 0.25 * PI);
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double atk = t < 0.012 ? t / 0.012 : 1.0;
        double rel = t > dur_s ? exp(-(t - dur_s) * 2.4) : exp(-t * 0.55);
        double env = atk * rel;
        double mod_idx = 2.6 * exp(-t * 4.5) + 0.35 * exp(-t * 1.1);
        double tine = sin(TWO_PI * f * t + mod_idx * sin(TWO_PI * (f * 2.0) * t));
        double bell = 0.22 * exp(-t * 9.0) * sin(TWO_PI * (f * 7.0) * t);
        double trem = 1.0 + 0.09 * sin(TWO_PI * 3.6 * t);
        double v = (tine + bell) * env * trem;
        L[s0 + i] += v * gL;
        R[s0 + i] += v * gR;
    }
}

/* 6-voice gently detuned analog Juno string pad breathing over Rainbow Bridge */
static void add_pad(double *L, double *R, int total, double start_s, double dur_s, double midi, double vel) {
    int s0 = (int)(start_s * SR);
    int len = (int)((dur_s + 3.0) * SR);
    double f0 = midi_hz(midi);
    static const double detune[6] = {-0.0085, -0.0042, -0.0014, 0.0016, 0.0046, 0.0088};
    static const double pans[6]   = {-0.75,   -0.45,   -0.15,   0.15,   0.45,   0.75};
    double lpL = 0.0, lpR = 0.0;
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double atk = t < 1.3 ? 0.5 - 0.5 * cos(PI * t / 1.3) : 1.0;
        double rel = t > dur_s ? exp(-(t - dur_s) * 1.15) : 1.0;
        double env = atk * rel * vel;
        double sumL = 0.0, sumR = 0.0;
        for (int k = 0; k < 6; k++) {
            double fk = f0 * (1.0 + detune[k]);
            double ph = fmod(fk * t + 0.13 * k, 1.0);
            double saw = 2.0 * ph - 1.0;
            double tri = 1.0 - 4.0 * fabs(ph - 0.5);
            double voice = 0.45 * saw + 0.55 * tri;
            double pL = cos((pans[k] + 1.0) * 0.25 * PI);
            double pR = sin((pans[k] + 1.0) * 0.25 * PI);
            sumL += voice * pL;
            sumR += voice * pR;
        }
        double cut = 0.032 + 0.025 * (0.5 + 0.5 * sin(TWO_PI * 0.14 * t));
        lpL += cut * (sumL / 6.0 - lpL);
        lpR += cut * (sumR / 6.0 - lpR);
        L[s0 + i] += lpL * env;
        R[s0 + i] += lpR * env;
    }
}

/* Sparkling celesta chime like a Tokyo monorail platform bell in pink dawn light */
static void add_chime(double *L, double *R, int total, double start_s, double midi, double vel, double pan) {
    int s0 = (int)(start_s * SR);
    int len = (int)(3.4 * SR);
    double f = midi_hz(midi);
    double gL = vel * cos((pan + 1.0) * 0.25 * PI);
    double gR = vel * sin((pan + 1.0) * 0.25 * PI);
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double atk = t < 0.004 ? t / 0.004 : 1.0;
        double v = atk * (
            0.75 * exp(-t * 1.45) * sin(TWO_PI * f * t) +
            0.28 * exp(-t * 3.1)  * sin(TWO_PI * f * 2.756 * t) +
            0.12 * exp(-t * 6.5)  * sin(TWO_PI * f * 5.404 * t)
        );
        L[s0 + i] += v * gL;
        R[s0 + i] += v * gR;
    }
}

/* Warm acoustic sub-bass anchoring the floating monorail */
static void add_bass(double *L, double *R, int total, double start_s, double dur_s, double midi, double vel) {
    int s0 = (int)(start_s * SR);
    int len = (int)((dur_s + 0.8) * SR);
    double f = midi_hz(midi);
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double atk = t < 0.03 ? t / 0.03 : 1.0;
        double rel = t > dur_s ? exp(-(t - dur_s) * 4.0) : exp(-t * 0.35);
        double v = (0.82 * sin(TWO_PI * f * t) + 0.18 * sin(TWO_PI * f * 2.0 * t)) * atk * rel * vel;
        L[s0 + i] += v;
        R[s0 + i] += v;
    }
}

/* Soft Schroeder stereo hall reverb so the bay air feels wide and dreamy */
static void schroeder_reverb(double *L, double *R, int n, double wet) {
    static const int cL[4] = {1557, 1617, 1491, 1422};
    static const int cR[4] = {1580, 1640, 1514, 1445};
    static const int aL[2] = {225, 556};
    static const int aR[2] = {248, 579};
    double *cbL[4], *cbR[4], *apL[2], *apR[2];
    int ciL[4] = {0}, ciR[4] = {0}, aiL[2] = {0}, aiR[2] = {0};
    double lpL[4] = {0}, lpR[4] = {0};
    for (int k = 0; k < 4; k++) { cbL[k] = calloc(cL[k], sizeof(double)); cbR[k] = calloc(cR[k], sizeof(double)); }
    for (int k = 0; k < 2; k++) { apL[k] = calloc(aL[k], sizeof(double)); apR[k] = calloc(aR[k], sizeof(double)); }

    for (int i = 0; i < n; i++) {
        double inL = L[i], inR = R[i], oL = 0.0, oR = 0.0;
        for (int k = 0; k < 4; k++) {
            double yL = cbL[k][ciL[k]]; lpL[k] = 0.72 * yL + 0.28 * lpL[k];
            cbL[k][ciL[k]] = inL + 0.80 * lpL[k]; ciL[k] = (ciL[k] + 1) % cL[k]; oL += yL;
            double yR = cbR[k][ciR[k]]; lpR[k] = 0.72 * yR + 0.28 * lpR[k];
            cbR[k][ciR[k]] = inR + 0.80 * lpR[k]; ciR[k] = (ciR[k] + 1) % cR[k]; oR += yR;
        }
        oL *= 0.25; oR *= 0.25;
        for (int k = 0; k < 2; k++) {
            double dL = apL[k][aiL[k]]; double vL = oL + 0.5 * dL; apL[k][aiL[k]] = vL; oL = dL - 0.5 * vL; aiL[k] = (aiL[k] + 1) % aL[k];
            double dR = apR[k][aiR[k]]; double vR = oR + 0.5 * dR; apR[k][aiR[k]] = vR; oR = dR - 0.5 * vR; aiR[k] = (aiR[k] + 1) % aR[k];
        }
        L[i] = (1.0 - wet) * inL + wet * oL;
        R[i] = (1.0 - wet) * inR + wet * oR;
    }
    for (int k = 0; k < 4; k++) { free(cbL[k]); free(cbR[k]); }
    for (int k = 0; k < 2; k++) { free(apL[k]); free(apR[k]); }
}

static void write_wav(const char *path, const double *L, const double *R, int n) {
    FILE *f = fopen(path, "wb");
    if (!f) { perror("fopen"); exit(1); }
    uint32_t data_bytes = (uint32_t)n * 4;
    uint32_t riff_size = 36 + data_bytes;
    uint16_t pcm = 1, ch = 2, align = 4, bits = 16;
    uint32_t sr = SR, byte_rate = SR * 4, fmt_sz = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff_size, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    fwrite(&fmt_sz, 4, 1, f); fwrite(&pcm, 2, 1, f); fwrite(&ch, 2, 1, f);
    fwrite(&sr, 4, 1, f); fwrite(&byte_rate, 4, 1, f); fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data_bytes, 4, 1, f);
    for (int i = 0; i < n; i++) {
        double a = tanh(L[i] * 0.92), b = tanh(R[i] * 0.92);
        int16_t sL = (int16_t)(a * 30500.0);
        int16_t sR = (int16_t)(b * 30500.0);
        fwrite(&sL, 2, 1, f); fwrite(&sR, 2, 1, f);
    }
    fclose(f);
}

int main(void) {
    /* 76 BPM lush dawn tempo — 24 bars (~76 seconds) gliding over Odaiba */
    const double beat = 60.0 / 76.0;
    const double bar = 4.0 * beat;
    const int total = (int)((25.5 * bar) * SR);
    double *L = calloc(total, sizeof(double));
    double *R = calloc(total, sizeof(double));

    /* Soft Tokyo Bay sea-mist pink-ish breeze */
    double nL = 0.0, nR = 0.0;
    for (int i = 0; i < total; i++) {
        double t = (double)i / SR;
        double fade = (t < 2.0 ? t / 2.0 : 1.0) * (t > 73.0 ? fmax(0.0, (79.0 - t) / 6.0) : 1.0);
        nL = 0.975 * nL + 0.025 * rand_uni();
        nR = 0.975 * nR + 0.025 * rand_uni();
        double swell = 0.55 + 0.45 * sin(TWO_PI * 0.08 * t);
        L[i] += nL * 0.045 * swell * fade;
        R[i] += nR * 0.045 * swell * fade;
    }

    /* 4-bar dreamy Japanese city-dawn progression repeated 6 times with evolving texture */
    static const int chords[4][4] = {
        {65, 69, 72, 76}, /* Fmaj7  */
        {64, 67, 71, 74}, /* Em7    */
        {62, 65, 69, 72}, /* Dm7    */
        {60, 64, 67, 71}, /* Cmaj7  */
    };
    static const int bass_n[4] = {41, 40, 38, 36};
    static const int melody[16] = {79, 81, 84, 79, 76, 74, 76, 79, 81, 84, 86, 84, 79, 76, 74, 72};

    for (int b = 0; b < 24; b++) {
        int ci = b % 4;
        double t0 = b * bar;
        double section_amp = (b < 4) ? 0.72 : (b >= 20 ? 0.68 : 1.0);

        /* Lush analog string pad enters gently from bar 0 */
        for (int k = 0; k < 4; k++) {
            add_pad(L, R, total, t0, bar * 0.98, chords[ci][k] - 12, 0.13 * section_amp);
        }
        /* Warm Rhodes broken arpeggio voicing */
        for (int k = 0; k < 4; k++) {
            add_rhodes(L, R, total, t0 + k * 0.065, bar * 0.82, chords[ci][k], 0.145 * section_amp, -0.35 + 0.23 * k);
        }
        if (b >= 4 && b < 22) {
            /* Gentle off-beat Rhodes reply */
            add_rhodes(L, R, total, t0 + 2.5 * beat, 1.3 * beat, chords[ci][2] + 12, 0.085 * section_amp, 0.35);
            add_bass(L, R, total, t0, bar * 0.92, bass_n[ci], 0.22 * section_amp);
        }
        /* Monorail chime melody blooms from bar 4 through bar 21 */
        if (b >= 4 && b < 20) {
            int mi = ((b - 4) * 2) % 16;
            add_chime(L, R, total, t0 + 0.5 * beat, melody[mi], 0.13 * section_amp, -0.35);
            add_chime(L, R, total, t0 + 2.5 * beat, melody[mi + 1], 0.11 * section_amp, 0.38);
            if (b % 2 == 1) {
                add_chime(L, R, total, t0 + 3.5 * beat, melody[mi] + 5, 0.075 * section_amp, 0.05);
            }
        }
    }

    /* Final crystalline Yurikamome station-arrival chord at bar 24 */
    double end_t = 24.0 * bar;
    add_chime(L, R, total, end_t + 0.00, 72, 0.13, -0.4);
    add_chime(L, R, total, end_t + 0.22, 76, 0.12, -0.1);
    add_chime(L, R, total, end_t + 0.44, 79, 0.12,  0.2);
    add_chime(L, R, total, end_t + 0.66, 84, 0.14,  0.45);

    schroeder_reverb(L, R, total, 0.34);

    /* Peak normalize gently to -1.5 dBFS so it breathes smoothly */
    double peak = 1e-6;
    for (int i = 0; i < total; i++) {
        double m = fmax(fabs(L[i]), fabs(R[i]));
        if (m > peak) peak = m;
    }
    double norm = 0.84 / peak;
    for (int i = 0; i < total; i++) { L[i] *= norm; R[i] *= norm; }

    write_wav("32_tokyo_dawn_monorail_ambient.wav", L, R, total);
    free(L); free(R);
    printf("🚝 Rendered 32_tokyo_dawn_monorail_ambient.wav cleanly (pure C99)!\n");
    return 0;
}
