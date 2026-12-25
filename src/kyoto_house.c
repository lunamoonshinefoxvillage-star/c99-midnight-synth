/*
 * Track #35: Kyoto Winter Koto Deep House (122 BPM)
 * Pure C99 zero-sample stereo synthesizer:
 *   - Warm four-on-the-floor lo-fi deep house kick + sidechain-pumping lush Rhodes chords
 *   - Physical-modeling Karplus-Strong Hirajoshi koto arpeggio plucks bouncing in stereo
 *   - Crisp off-beat 909 open hi-hat, tight house clap & warm rolling sub-bass
 *   - Shimmering temple bells & Schroeder stereo hall reverb
 * Sneakers on the bed, 07:24 AM Christmas sunrise glow, purr!!
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846
#define TWO_PI (2.0 * PI)

static uint32_t rng_s = 0x7240C0DEu;
static double rnd(void) {
    rng_s ^= rng_s << 13; rng_s ^= rng_s >> 17; rng_s ^= rng_s << 5;
    return (double)(rng_s & 0xFFFFFFu) / 16777216.0 * 2.0 - 1.0;
}
static double midi_hz(double m) { return 440.0 * pow(2.0, (m - 69.0) / 12.0); }

/* Karplus-Strong plucked silk Japanese Koto string! */
static void add_koto(double *L, double *R, int total, double t0, double midi, double vel, double pan) {
    int s0 = (int)(t0 * SR);
    double f = midi_hz(midi);
    int N = (int)(SR / f);
    if (N < 4) N = 4;
    int len = (int)(1.5 * SR);
    double *buf = calloc(N, sizeof(double));
    for (int i = 0; i < N; i++) {
        /* Picked silk excitation: blend bright noise burst with gentle triangle pluck */
        buf[i] = 0.65 * rnd() + 0.35 * sin(TWO_PI * (double)i / N);
    }
    double gL = vel * cos((pan + 1.0) * 0.25 * PI);
    double gR = vel * sin((pan + 1.0) * 0.25 * PI);
    int idx = 0;
    for (int i = 0; i < len && s0 + i < total; i++) {
        int next = (idx + 1) % N;
        double y = 0.4965 * (buf[idx] + buf[next]);
        buf[idx] = y;
        idx = next;
        double env = (i < 90) ? (double)i / 90.0 : exp(-(double)i / (SR * 0.85));
        L[s0 + i] += y * env * gL;
        R[s0 + i] += y * env * gR;
    }
    free(buf);
}

/* Warm sidechained deep-house Rhodes pad chord (ducks cleanly on every quarter-note kick!) */
static void add_house_pad(double *L, double *R, int total, double t0, double dur, double beat, const int *notes, int n, double vel) {
    int s0 = (int)(t0 * SR);
    int len = (int)((dur + 0.4) * SR);
    double lpL = 0.0, lpR = 0.0;
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double bpos = fmod(t, beat) / beat;
        /* Classic warm French/Japanese deep-house sidechain pump! */
        double duck = 0.28 + 0.72 * pow(bpos, 0.55);
        double env = (t < 0.04 ? t / 0.04 : 1.0) * (t > dur ? exp(-(t - dur) * 8.0) : 1.0) * duck * vel / n;
        double sL = 0.0, sR = 0.0;
        for (int k = 0; k < n; k++) {
            double f = midi_hz(notes[k]);
            double v1 = sin(TWO_PI * (f * 0.998) * t + 0.7 * sin(TWO_PI * f * 2.0 * t));
            double v2 = sin(TWO_PI * (f * 1.002) * t + 0.7 * sin(TWO_PI * f * 2.0 * t));
            sL += v1; sR += v2;
        }
        double cut = 0.065 + 0.045 * sin(TWO_PI * 0.25 * t);
        lpL += cut * (sL - lpL);
        lpR += cut * (sR - lpR);
        L[s0 + i] += lpL * env;
        R[s0 + i] += lpR * env;
    }
}

/* Rolling deep-house sub-bass */
static void add_house_bass(double *L, double *R, int total, double t0, double dur, double midi, double vel) {
    int s0 = (int)(t0 * SR), len = (int)((dur + 0.12) * SR);
    double f = midi_hz(midi);
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double atk = t < 0.01 ? t / 0.01 : 1.0;
        double rel = t > dur ? exp(-(t - dur) * 18.0) : exp(-t * 2.0);
        double v = (0.82 * sin(TWO_PI * f * t) + 0.18 * sin(TWO_PI * f * 2.0 * t)) * atk * rel * vel;
        L[s0 + i] += v; R[s0 + i] += v;
    }
}

/* Punchy 909 House Kit */
static void add_kick(double *L, double *R, int total, double t0, double vel) {
    int s0 = (int)(t0 * SR), len = (int)(0.24 * SR);
    double ph = 0.0;
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double f = 46.0 + 130.0 * exp(-t * 44.0);
        ph += TWO_PI * f / SR;
        double v = (sin(ph) * exp(-t * 12.0) + 0.18 * rnd() * exp(-t * 200.0)) * vel;
        L[s0 + i] += v; R[s0 + i] += v;
    }
}

static void add_clap(double *L, double *R, int total, double t0, double vel) {
    int s0 = (int)(t0 * SR), len = (int)(0.18 * SR);
    double bp = 0.0, prev = 0.0;
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double n = rnd(); bp = 0.80 * (bp + n - prev); prev = n;
        /* Triple micro-flame handclap transient! */
        double burst = (t < 0.010 ? 1.0 : (t < 0.022 ? 0.85 : (t < 0.034 ? 0.95 : exp(-(t - 0.034) * 22.0))));
        double v = bp * burst * vel;
        L[s0 + i] += v * 0.92; R[s0 + i] += v * 1.08;
    }
}

static void add_hat(double *L, double *R, int total, double t0, double vel, int open) {
    int s0 = (int)(t0 * SR), len = (int)((open ? 0.24 : 0.05) * SR);
    double hp = 0.0, prev = 0.0;
    for (int i = 0; i < len && s0 + i < total; i++) {
        double t = (double)i / SR;
        double n = rnd(); hp = 0.91 * (hp + n - prev); prev = n;
        double v = hp * exp(-t * (open ? 12.5 : 70.0)) * vel;
        L[s0 + i] += v * 0.85; R[s0 + i] += v * 1.15;
    }
}

static void schroeder_hall(double *L, double *R, int n, double wet) {
    static const int cL[4] = {1481, 1601, 1723, 1871};
    static const int cR[4] = {1511, 1627, 1747, 1901};
    double *cbL[4], *cbR[4]; int ciL[4] = {0}, ciR[4] = {0};
    double lpL[4] = {0}, lpR[4] = {0};
    for (int k = 0; k < 4; k++) { cbL[k] = calloc(cL[k], sizeof(double)); cbR[k] = calloc(cR[k], sizeof(double)); }
    for (int i = 0; i < n; i++) {
        double inL = L[i], inR = R[i], oL = 0.0, oR = 0.0;
        for (int k = 0; k < 4; k++) {
            double yL = cbL[k][ciL[k]]; lpL[k] = 0.72 * yL + 0.28 * lpL[k];
            cbL[k][ciL[k]] = inL + 0.74 * lpL[k]; ciL[k] = (ciL[k] + 1) % cL[k]; oL += yL;
            double yR = cbR[k][ciR[k]]; lpR[k] = 0.72 * yR + 0.28 * lpR[k];
            cbR[k][ciR[k]] = inR + 0.74 * lpR[k]; ciR[k] = (ciR[k] + 1) % cR[k]; oR += yR;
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
    /* 122 BPM Warm Kyoto Winter Deep House — 32 bars (~63 seconds) */
    const double beat = 60.0 / 122.0;
    const double s16 = beat * 0.25;
    const double bar = 4.0 * beat;
    const int total = (int)((33.0 * bar) * SR);
    double *L = calloc(total, sizeof(double));
    double *R = calloc(total, sizeof(double));

    /* Lush A-minor Hirajoshi deep-house progression: Am9 -> Fmaj7 -> Dm9 -> Em7 */
    static const int ch[4][4] = {
        {57, 60, 64, 71},
        {53, 57, 60, 64},
        {50, 53, 57, 64},
        {52, 55, 59, 64},
    };
    static const int bass_r[4] = {33, 29, 38, 40};
    /* Japanese Hirajoshi scale on A: A B C E F (69, 71, 72, 76, 77, 81, 83, 84) */
    static const int koto_arp[8] = {69, 72, 76, 81, 77, 76, 72, 71};

    for (int b = 0; b < 32; b++) {
        double t0 = b * bar;
        int ci = (b / 2) % 4;
        double fade = (b >= 28) ? (1.0 - (b - 28) * 0.18) : 1.0;

        /* Lush sidechain-pumping deep-house Rhodes pad */
        add_house_pad(L, R, total, t0, bar * 0.99, beat, ch[ci], 4, 0.34 * fade);

        /* Four-on-the-floor kick from bar 4 through bar 28 */
        if (b >= 4 && b < 28) {
            for (int q = 0; q < 4; q++) add_kick(L, R, total, t0 + q * beat, 0.46);
            add_clap(L, R, total, t0 + 1 * beat, 0.24);
            add_clap(L, R, total, t0 + 3 * beat, 0.26);
            for (int q = 0; q < 4; q++) {
                add_hat(L, R, total, t0 + (q + 0.5) * beat, 0.15, 1);
                add_hat(L, R, total, t0 + (q + 0.75) * beat, 0.06, 0);
            }
            /* Rolling syncopated sub-bass */
            add_house_bass(L, R, total, t0 + 0 * s16, 2.5 * s16, bass_r[ci] + 12, 0.30);
            add_house_bass(L, R, total, t0 + 3 * s16, 2.5 * s16, bass_r[ci] + 12, 0.28);
            add_house_bass(L, R, total, t0 + 6 * s16, 2.0 * s16, bass_r[ci] + 19, 0.24);
            add_house_bass(L, R, total, t0 + 10 * s16, 2.5 * s16, bass_r[ci] + 12, 0.28);
            add_house_bass(L, R, total, t0 + 14 * s16, 1.8 * s16, bass_r[ci] + 15, 0.24);
        }

        /* Sparkling stereo Karplus-Strong Hirajoshi Koto plucks! */
        if (b >= 2 && b < 31) {
            for (int s = 0; s < 16; s++) {
                if (s == 0 || s == 3 || s == 6 || s == 8 || s == 11 || s == 14) {
                    int ni = (b * 3 + s) % 8;
                    double pan = (s % 2 == 0) ? -0.52 : 0.52;
                    add_koto(L, R, total, t0 + s * s16, koto_arp[ni], 0.24 * fade, pan);
                }
            }
        }
    }

    schroeder_hall(L, R, total, 0.26);

    double peak = 1e-6;
    for (int i = 0; i < total; i++) { double m = fmax(fabs(L[i]), fabs(R[i])); if (m > peak) peak = m; }
    double norm = 0.86 / peak;
    for (int i = 0; i < total; i++) { L[i] *= norm; R[i] *= norm; }

    write_wav("35_kyoto_winter_koto_house.wav", L, R, total);
    free(L); free(R);
    printf("❄️ Rendered 35_kyoto_winter_koto_house.wav cleanly (pure C99)!\n");
    return 0;
}
