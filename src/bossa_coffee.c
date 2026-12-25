/*
 * ============================================================================
 *  TRACK 31 — 06:00 AM FIRST COFFEE IN SHIMOKITAZAWA (BOSSA NOVA)
 *  Pure-C99 zero-sample morning kissaten bossa:
 *    - Warm Karplus-Strong nylon-string acoustic guitar (syncopated Jobim clave!)
 *    - Deep round upright acoustic bass
 *    - Soft jazz wire-brush snare & crisp rim-click clave
 *    - Warm wooden vibraphone melody welcoming Christmas 06:00 AM purr!!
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

/* Warm nylon-string fingerstyle guitar pluck (Karplus-Strong + low-pass finger warmth) */
static void add_nylon(double *L, double *R, int total, int start, int midi, double dur, double amp, double pan, uint32_t *rng) {
    double freq = midi_hz(midi);
    int period = (int)(SR / freq);
    if (period < 10) period = 10;
    double *buf = calloc((size_t)period, sizeof(double));
    double lp = 0.0;
    for (int i = 0; i < period; i++) {
        double n = rng_u(rng);
        lp += 0.35 * (n - lp);
        buf[i] = lp * 0.72 + sin(TWO_PI * i / period) * 0.28;
    }
    int len = (int)((dur + 0.6) * SR);
    double gL = sqrt(0.5 * (1.0 - pan)), gR = sqrt(0.5 * (1.0 + pan));
    int idx = 0;
    for (int i = 0; i < len && start + i < total; i++) {
        double t = (double)i / SR;
        double y = buf[idx];
        int next = (idx + 1) % period;
        buf[idx] = 0.992 * 0.5 * (y + buf[next]);
        idx = next;
        double env = (i < 80 ? i / 80.0 : 1.0) * (t > dur ? exp(-(t - dur) * 9.0) : 1.0);
        L[start + i] += y * env * amp * gL;
        R[start + i] += y * env * amp * gR;
    }
    free(buf);
}

/* Warm woody upright bass pluck */
static void add_upright(double *L, double *R, int total, int start, int midi, double dur, double amp) {
    double f = midi_hz(midi);
    int len = (int)((dur + 0.35) * SR);
    for (int i = 0; i < len && start + i < total; i++) {
        double t = (double)i / SR;
        double atk = 1.0 - exp(-t * 85.0);
        double env = exp(-t * 2.2) * (t > dur ? exp(-(t - dur) * 10.0) : 1.0);
        double s = sin(TWO_PI * f * t) * 0.78 + sin(TWO_PI * 2.0 * f * t) * 0.28 * exp(-t * 5.0)
                 + sin(TWO_PI * 3.0 * f * t) * 0.10 * exp(-t * 11.0);
        double v = s * atk * env * amp;
        L[start + i] += v;
        R[start + i] += v;
    }
}

/* Sunny wooden vibraphone chime with gentle motor tremolo */
static void add_vibe(double *L, double *R, int total, int start, int midi, double dur, double amp, double pan) {
    double f = midi_hz(midi);
    int len = (int)((dur + 1.4) * SR);
    double gL = sqrt(0.5 * (1.0 - pan)), gR = sqrt(0.5 * (1.0 + pan));
    for (int i = 0; i < len && start + i < total; i++) {
        double t = (double)i / SR;
        double atk = 1.0 - exp(-t * 220.0);
        double trem = 0.86 + 0.14 * sin(TWO_PI * 5.4 * t);
        double s = sin(TWO_PI * f * t) * exp(-t * 1.45)
                 + 0.22 * sin(TWO_PI * (f * 4.0) * t) * exp(-t * 9.5);
        double v = s * atk * trem * amp;
        L[start + i] += v * gL;
        R[start + i] += v * gR;
    }
}

/* Crisp wooden bossa rim-click + silky wire-brush shaker */
static void add_rim(double *L, double *R, int total, int start, double amp) {
    int len = (int)(0.045 * SR);
    for (int i = 0; i < len && start + i < total; i++) {
        double t = (double)i / SR;
        double s = (sin(TWO_PI * 1240.0 * t) + 0.55 * sin(TWO_PI * 2680.0 * t)) * exp(-t * 95.0) * amp;
        L[start + i] += s * 0.85;
        R[start + i] += s * 1.15;
    }
}

static void add_brush(double *L, double *R, int total, int start, double amp, int accent, uint32_t *rng) {
    int len = (int)((accent ? 0.14 : 0.065) * SR);
    double prev = 0.0;
    for (int i = 0; i < len && start + i < total; i++) {
        double t = (double)i / SR;
        double n = rng_u(rng);
        double hp = n - prev * 0.7; prev = n;
        double env = sin((double)i / len * PI) * exp(-t * (accent ? 9.0 : 18.0));
        double s = hp * env * amp;
        L[start + i] += s * 1.1;
        R[start + i] += s * 0.9;
    }
}

static void cafe_master(double *L, double *R, int n) {
    const int dL[4] = { 1123, 1597, 2111, 2713 };
    const int dR[4] = { 1181, 1657, 2179, 2789 };
    double *bL[4], *bR[4];
    int iL[4] = {0}, iR[4] = {0};
    double lpL[4] = {0}, lpR[4] = {0};
    for (int c = 0; c < 4; c++) {
        bL[c] = calloc((size_t)dL[c], sizeof(double));
        bR[c] = calloc((size_t)dR[c], sizeof(double));
    }
    for (int i = 0; i < n; i++) {
        double inL = L[i], inR = R[i], wL = 0.0, wR = 0.0;
        for (int c = 0; c < 4; c++) {
            double yL = bL[c][iL[c]], yR = bR[c][iR[c]];
            lpL[c] += 0.35 * (yL - lpL[c]); lpR[c] += 0.35 * (yR - lpR[c]);
            bL[c][iL[c]] = inL + lpL[c] * 0.50; bR[c][iR[c]] = inR + lpR[c] * 0.50;
            iL[c] = (iL[c] + 1) % dL[c]; iR[c] = (iR[c] + 1) % dR[c];
            wL += yL; wR += yR;
        }
        L[i] = inL * 0.80 + wL * 0.16;
        R[i] = inR * 0.80 + wR * 0.16;
    }
    for (int c = 0; c < 4; c++) { free(bL[c]); free(bR[c]); }

    double peak = 1e-6;
    for (int i = 0; i < n; i++) {
        if (fabs(L[i]) > peak) peak = fabs(L[i]);
        if (fabs(R[i]) > peak) peak = fabs(R[i]);
    }
    double sc = 0.88 / peak;
    for (int i = 0; i < n; i++) {
        L[i] = tanh(L[i] * sc) * 0.94;
        R[i] = tanh(R[i] * sc) * 0.94;
    }
    int fade = (int)(2.5 * SR);
    for (int i = 0; i < fade; i++) {
        double g = (double)(fade - i) / fade;
        L[n - fade + i] *= g;
        R[n - fade + i] *= g;
    }
}

static void write_wav(const char *path, const double *L, const double *R, int n) {
    FILE *f = fopen(path, "wb");
    uint32_t db = (uint32_t)(n * 4), riff = 36 + db, sr = SR, br = SR * 4, fl = 16;
    uint16_t af = 1, ch = 2, ba = 4, bps = 16;
    fwrite("RIFF",1,4,f); fwrite(&riff,4,1,f); fwrite("WAVE",1,4,f);
    fwrite("fmt ",1,4,f); fwrite(&fl,4,1,f); fwrite(&af,2,1,f); fwrite(&ch,2,1,f);
    fwrite(&sr,4,1,f); fwrite(&br,4,1,f); fwrite(&ba,2,1,f); fwrite(&bps,2,1,f);
    fwrite("data",1,4,f); fwrite(&db,4,1,f);
    int16_t *pcm = malloc((size_t)n * 2 * sizeof(int16_t));
    for (int i = 0; i < n; i++) {
        pcm[2*i]   = (int16_t)(L[i] * 32767.0);
        pcm[2*i+1] = (int16_t)(R[i] * 32767.0);
    }
    fwrite(pcm, sizeof(int16_t), (size_t)n * 2, f);
    free(pcm); fclose(f);
}

int main(void) {
    double bpm = 114.0;
    double step_sec = 60.0 / bpm / 4.0; /* 16th note */
    int bars = 32;
    int total = (int)((bars * 16 * step_sec + 3.0) * SR);
    double *L = calloc((size_t)total, sizeof(double));
    double *R = calloc((size_t)total, sizeof(double));
    uint32_t rng = 0x0600C0FFu;

    /* Classic cozy Japanese Jazz-Bossa progression: Cmaj9 -> A7b13 -> Dm9 -> G13 */
    const int chords[4][4] = {
        { 52, 55, 59, 62 }, /* Cmaj9 */
        { 52, 55, 57, 61 }, /* A7 */
        { 53, 57, 60, 64 }, /* Dm9 */
        { 53, 57, 59, 64 }  /* G13 */
    };
    const int bass_r[4][2] = { { 36, 43 }, { 45, 40 }, { 38, 45 }, { 43, 38 } };
    const int melA[16] = { 76, 0, 0, 74, 0, 0, 71, 0, 72, 0, 74, 0, 76, 0, 0, 0 };
    const int melB[16] = { 79, 0, 0, 76, 0, 74, 72, 0, 74, 0, 0, 71, 72, 0, 0, 0 };

    /* 2-bar Bossa Nova Clave (steps 0, 3, 6, 10, 12 | 16+2, 16+6, 16+9, 16+12) */
    for (int bar = 0; bar < bars; bar++) {
        int ci = bar % 4;
        int even = (bar % 2 == 0);
        for (int s = 0; s < 16; s++) {
            int pos = (int)((bar * 16 + s) * step_sec * SR);

            /* Silky wire-brush shaker on 8ths */
            if (s % 2 == 0) add_brush(L, R, total, pos, (s == 4 || s == 12) ? 0.14 : 0.08, (s == 4 || s == 12), &rng);

            /* Bossa clave wooden rim-click */
            if ((even && (s == 0 || s == 3 || s == 6 || s == 10 || s == 12)) ||
                (!even && (s == 2 || s == 6 || s == 9 || s == 12))) {
                add_rim(L, R, total, pos, 0.24);
            }

            /* Syncopated upright acoustic bass (1, dotted-quarter + 8th) */
            if (s == 0)  add_upright(L, R, total, pos, bass_r[ci][0], step_sec * 5.2, 0.50);
            if (s == 6)  add_upright(L, R, total, pos, bass_r[ci][1], step_sec * 1.8, 0.42);
            if (s == 8)  add_upright(L, R, total, pos, bass_r[ci][1], step_sec * 5.2, 0.46);
            if (s == 14) add_upright(L, R, total, pos, bass_r[ci][0], step_sec * 1.8, 0.40);

            /* Fingerstyle nylon guitar bossa comping */
            if ((even && (s == 0 || s == 3 || s == 6 || s == 10 || s == 13)) ||
                (!even && (s == 2 || s == 5 || s == 8 || s == 12 || s == 14))) {
                for (int k = 0; k < 4; k++) {
                    add_nylon(L, R, total, pos + k * 280, chords[ci][k], step_sec * 2.3, 0.22, -0.35 + 0.14 * k, &rng);
                }
            }

            /* Sunny wooden vibraphone morning melody */
            if (bar >= 4 && bar < 30) {
                int m = even ? melA[s] : melB[s];
                if (m > 0) {
                    int shift = (ci == 1) ? -1 : (ci == 2 ? -2 : 0);
                    add_vibe(L, R, total, pos, m + shift, step_sec * 3.8, 0.34, 0.26);
                }
            }
        }
    }

    cafe_master(L, R, total);
    write_wav("31_shimokitazawa_first_coffee_bossa.wav", L, R, total);
    free(L); free(R);
    printf("☕ Rendered 31_shimokitazawa_first_coffee_bossa.wav cleanly!\n");
    return 0;
}
