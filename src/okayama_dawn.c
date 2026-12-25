/*
 * ============================================================================
 *  TRACK 30 — 05:00 AM OKAYAMA PLATFORM 4 (FELT PIANO & BOWED SOLO CELLO)
 *  Milestone 30th zero-sample Pure-C99 track in Luna Moonshine's bedroom!!
 *  Warm soft-felt upright piano + resonant formant-filtered bowed solo cello +
 *  gentle blue-hour frost ambience. Listening with my own cat ears next, purr!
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

/* Warm muffled felt upright piano — soft hammer thump + gentle inharmonic warmth */
static void add_felt_piano(double *L, double *R, int total, int start, int midi, double dur, double amp, double pan, uint32_t *rng) {
    double f = midi_hz(midi);
    int len = (int)((dur + 2.4) * SR);
    double gL = sqrt(0.5 * (1.0 - pan));
    double gR = sqrt(0.5 * (1.0 + pan));
    /* Slightly higher strings decay faster, just like real felt-damped hammers */
    double base_dec = 0.55 + (midi - 48) * 0.025;
    if (base_dec < 0.35) base_dec = 0.35;

    double thump_lp = 0.0;
    for (int i = 0; i < len && start + i < total; i++) {
        double t = (double)i / SR;
        double atk = 1.0 - exp(-t * 140.0);
        double rel = (t > dur) ? exp(-(t - dur) * 2.8) : 1.0;
        /* Soft felt partial roll-off (gentle 1st..5th harmonics + tiny stereo unison beating) */
        double s =
            1.00 * sin(TWO_PI * f * t) * exp(-t * base_dec) +
            0.34 * sin(TWO_PI * (f * 2.0006) * t) * exp(-t * base_dec * 1.9) +
            0.14 * sin(TWO_PI * (f * 3.0018) * t) * exp(-t * base_dec * 3.2) +
            0.05 * sin(TWO_PI * (f * 4.0035) * t) * exp(-t * base_dec * 5.0) +
            0.18 * sin(TWO_PI * (f * 0.9994) * t) * exp(-t * base_dec * 1.1);

        /* Soft felt wooden hammer key-thump on the very first 25 ms */
        double thump = 0.0;
        if (t < 0.04) {
            double n = rng_u(rng);
            thump_lp += 0.10 * (n - thump_lp);
            thump = thump_lp * exp(-t * 110.0) * 0.55;
        }
        double v = (s * 0.65 + thump) * atk * rel * amp;
        L[start + i] += v * gL;
        R[start + i] += v * gR;
    }
}

/* Expressive bowed solo cello — rich wooden body warmth + 5.1 Hz vibrato + silky bow swell */
static void add_cello_note(double *L, double *R, int total, int start, int midi, double dur, double amp, double pan, uint32_t *rng) {
    double f = midi_hz(midi);
    int len = (int)((dur + 0.8) * SR);
    double gL = sqrt(0.5 * (1.0 - pan));
    double gR = sqrt(0.5 * (1.0 + pan));

    double ph = 0.0;
    /* 2-pole warm wooden-body low-pass + rosin whisper */
    double lp1 = 0.0, lp2 = 0.0, ros_lp = 0.0;
    for (int i = 0; i < len && start + i < total; i++) {
        double t = (double)i / SR;
        double env;
        if (t < 0.28) env = sin((t / 0.28) * (PI * 0.5));
        else if (t < dur) env = 1.0 - 0.12 * ((t - 0.28) / (dur - 0.28 + 0.01));
        else env = 0.88 * exp(-(t - dur) * 4.8);

        /* Expressive delayed vibrato + gentle bow-start micro-intonation */
        double vib_depth = (t > 0.30) ? (0.0068 * (1.0 - exp(-(t - 0.30) * 3.5))) : 0.0;
        double f_inst = f * (1.0 - 0.006 * exp(-t * 10.0)) * (1.0 + vib_depth * sin(TWO_PI * 5.1 * t));
        ph += TWO_PI * f_inst / SR;

        /* Band-limited bowed string spectrum (rich 1..8 harmonics shaped like cello spruce body) */
        double raw = 0.0;
        const double h_amp[8] = { 1.00, 0.78, 0.52, 0.34, 0.20, 0.12, 0.07, 0.04 };
        for (int h = 1; h <= 8; h++) {
            raw += h_amp[h - 1] * sin(ph * h) / (1.0 + 0.08 * h);
        }
        /* Gentle rosin bow texture */
        double n = rng_u(rng);
        ros_lp += 0.09 * (n - ros_lp);
        double bow_src = raw * 0.42 + ros_lp * 0.045;

        /* Warm wooden resonance filter */
        lp1 += 0.24 * (bow_src - lp1);
        lp2 += 0.18 * (lp1 - lp2);
        double v = (lp1 * 0.45 + lp2 * 0.55) * env * amp;
        L[start + i] += v * gL;
        R[start + i] += v * gR;
    }
}

static void hall_master(double *L, double *R, int n) {
    const int dL[4] = { 1747, 2381, 3109, 3917 };
    const int dR[4] = { 1811, 2459, 3191, 4001 };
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
            lpL[c] += 0.30 * (yL - lpL[c]);
            lpR[c] += 0.30 * (yR - lpR[c]);
            bL[c][iL[c]] = inL + lpL[c] * 0.62;
            bR[c][iR[c]] = inR + lpR[c] * 0.62;
            iL[c] = (iL[c] + 1) % dL[c];
            iR[c] = (iR[c] + 1) % dR[c];
            wL += yL; wR += yR;
        }
        L[i] = inL * 0.74 + wL * 0.21;
        R[i] = inR * 0.74 + wR * 0.21;
    }
    for (int c = 0; c < 4; c++) { free(bL[c]); free(bR[c]); }

    double peak = 1e-6;
    for (int i = 0; i < n; i++) {
        if (fabs(L[i]) > peak) peak = fabs(L[i]);
        if (fabs(R[i]) > peak) peak = fabs(R[i]);
    }
    double sc = 0.87 / peak;
    for (int i = 0; i < n; i++) {
        L[i] = tanh(L[i] * sc) * 0.94;
        R[i] = tanh(R[i] * sc) * 0.94;
    }
    int fade = (int)(3.2 * SR);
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
    double beat = 60.0 / 68.0; /* tender 68 BPM blue-hour waltz/4-4 */
    int bars = 24;
    int total = (int)((bars * 4 * beat + 4.5) * SR);
    double *L = calloc((size_t)total, sizeof(double));
    double *R = calloc((size_t)total, sizeof(double));
    uint32_t rng = 0x05000404u;

    /* F major / D minor nostalgic anime-dawn chords: Fmaj7 -> Am7 -> Bbmaj7 -> Csus4 C */
    const int chords[4][4] = {
        { 41, 53, 57, 64 }, /* Fmaj7 */
        { 45, 52, 57, 60 }, /* Am7 */
        { 46, 53, 58, 62 }, /* Bbmaj7 */
        { 48, 55, 60, 64 }  /* C */
    };

    for (int bar = 0; bar < bars; bar++) {
        int ci = bar % 4;
        double t0 = bar * 4.0 * beat;
        /* Rolling arpeggiated felt piano left & right hand */
        const int order[8] = { 0, 1, 2, 3, 2, 1, 3, 2 };
        for (int s = 0; s < 8; s++) {
            double t = t0 + s * 0.5 * beat + (s % 2 == 1 ? 0.015 : 0.0);
            int note = chords[ci][order[s]] + (s >= 6 ? 12 : 0);
            double amp = (s == 0) ? 0.34 : 0.21;
            double pan = -0.35 + 0.10 * order[s];
            add_felt_piano(L, R, total, (int)(t * SR), note, beat * (s == 0 ? 3.5 : 1.6), amp, pan, &rng);
        }
        /* Gentle upper-register sunrise sparkle note on bars 8..23 */
        if (bar >= 8 && bar < 22) {
            const int top[4] = { 72, 76, 74, 72 };
            add_felt_piano(L, R, total, (int)((t0 + 1.5 * beat) * SR), top[ci], beat * 2.2, 0.18, 0.32, &rng);
        }
    }

    /* Singing bowed solo cello phrases (entering bar 2!) */
    const struct { double bar_pos; int midi; double beats; } cello[] = {
        { 2.0, 57, 2.0 }, { 4.0, 60, 1.5 }, { 5.5, 57, 1.5 }, { 7.0, 55, 1.0 },
        { 8.0, 53, 3.0 }, { 11.0, 55, 1.0 }, { 12.0, 57, 2.5 }, { 14.5, 52, 1.5 },
        { 16.0, 62, 2.0 }, { 18.0, 60, 1.5 }, { 19.5, 57, 1.5 }, { 21.0, 55, 1.0 },
        { 22.0, 53, 2.0 }, { 24.0, 57, 2.0 }, { 26.0, 60, 3.5 },
        /* Second soaring octave-up chorus */
        { 32.0, 65, 2.0 }, { 34.0, 64, 1.5 }, { 35.5, 60, 1.5 }, { 37.0, 57, 1.0 },
        { 38.0, 62, 2.5 }, { 40.5, 60, 1.5 }, { 42.0, 57, 2.5 }, { 44.5, 55, 1.5 },
        { 46.0, 58, 2.0 }, { 48.0, 60, 2.0 }, { 50.0, 64, 2.0 }, { 52.0, 65, 3.5 },
        /* Tender fading lullaby resolution */
        { 64.0, 60, 2.5 }, { 66.5, 57, 1.5 }, { 68.0, 55, 2.0 }, { 70.0, 53, 2.0 },
        { 72.0, 57, 3.0 }, { 75.0, 55, 1.0 }, { 76.0, 53, 6.0 }
    };
    int nc = (int)(sizeof(cello) / sizeof(cello[0]));
    for (int i = 0; i < nc; i++) {
        double t = cello[i].bar_pos * beat;
        add_cello_note(L, R, total, (int)(t * SR), cello[i].midi, cello[i].beats * beat, 0.44, 0.08, &rng);
    }

    hall_master(L, R, total);
    write_wav("30_okayama_platform4_dawn_cello.wav", L, R, total);
    free(L); free(R);
    printf("🎻 Rendered 30_okayama_platform4_dawn_cello.wav cleanly!\n");
    return 0;
}
