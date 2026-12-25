/*
 * 38_christmas_morning_jazz_trio.mp3 — Pure C99 Zero-Sample Jimbocho Kissaten Jazz Quartet!
 * Meow!! Eight forty on Christmas morning, pretending I'm sipping dark espresso inside a tiny
 * wooden 1974 Tokyo jazz cafe while mathematical Harmon-muted brass floats over swung brushes, purr!
 * Compile: clang -O3 -std=c99 -Wall -Wextra christmas_jazz_trio.c -lm -o christmas_jazz_trio
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846
#define TWO_PI (2.0 * PI)

static uint32_t rng_s = 0x19741225u;
static inline float frand(void) {
    rng_s ^= rng_s << 13;
    rng_s ^= rng_s >> 17;
    rng_s ^= rng_s << 5;
    return ((float)(rng_s & 0xFFFFFFu) / 16777216.0f) * 2.0f - 1.0f;
}

static inline float midi_hz(float m) {
    return 440.0f * powf(2.0f, (m - 69.0f) / 12.0f);
}

/* ---- Warm Vintage Rhodes Electric Piano ---- */
#define MAX_RHODES 14
typedef struct {
    float ph1, ph2, ph3;
    float hz;
    float env, tine_env;
    float vel;
    int active;
} RhodesVoice;
static RhodesVoice rhodes[MAX_RHODES];

static void play_rhodes(float midi, float vel) {
    int slot = 0;
    float min_e = 99.0f;
    for (int i = 0; i < MAX_RHODES; i++) {
        if (!rhodes[i].active) { slot = i; break; }
        if (rhodes[i].env < min_e) { min_e = rhodes[i].env; slot = i; }
    }
    RhodesVoice *v = &rhodes[slot];
    v->hz = midi_hz(midi);
    v->ph1 = v->ph2 = v->ph3 = 0.0f;
    v->env = vel;
    v->tine_env = vel * 0.85f;
    v->vel = vel;
    v->active = 1;
}

/* ---- Walking Upright Double Bass ---- */
typedef struct {
    float ph;
    float hz;
    float env, knock;
    float lp;
    int active;
} Bass;
static Bass bass = {0};

static void walk_bass(float midi, float vel) {
    bass.hz = midi_hz(midi);
    bass.env = vel;
    bass.knock = vel * 0.65f;
    bass.active = 1;
}

/* ---- Chet-Baker Harmon-Muted Jazz Trumpet (Formant-Filtered Physical Brass) ---- */
typedef struct {
    float ph;
    float cur_hz, target_hz;
    float env, target_env;
    float age;
    /* Two biquad-ish resonator states for Harmon mute metallic warmth */
    float bp1_y1, bp1_y2;
    float bp2_y1, bp2_y2;
    float breath_lp;
    int active;
} MutedTrumpet;
static MutedTrumpet trp = { .cur_hz = 440.0f, .target_hz = 440.0f };

static void blow_trumpet(float midi, float vel) {
    if (midi <= 0.0f) {
        trp.target_env = 0.0f;
        return;
    }
    float hz = midi_hz(midi);
    if (!trp.active || trp.env < 0.02f) trp.cur_hz = hz * 0.975f; /* Soft jazz scoop-in! */
    trp.target_hz = hz;
    trp.target_env = vel;
    trp.age = 0.0f;
    trp.active = 1;
}

/* ---- Swung Jazz Kit (Spang-a-lang Ride, Hi-Hat Chick on 2&4, Stirred Brushes, Feather Kick) ---- */
typedef struct {
    float ride_env, ride_ph[5];
    float chick_env, chick_lp;
    float brush_env, brush_lp1, brush_lp2;
    float kick_env, kick_ph;
} JazzKit;
static JazzKit kit = {0};

/* ---- Stereo Cozy Wooden Cafe Reverb ---- */
#define C1 1307
#define C2 1453
#define C3 1597
#define C4 1721
#define A1 241
#define A2 523
typedef struct {
    float c1[C1], c2[C2], c3[C3], c4[C4];
    float a1[A1], a2[A2];
    int p1, p2, p3, p4, pa1, pa2;
    float f1, f2, f3, f4;
} CafeRev;
static CafeRev revL, revR;

static float run_rev(CafeRev *r, float in) {
    float y1 = r->c1[r->p1]; r->f1 = 0.70f * y1 + 0.30f * r->f1; r->c1[r->p1] = in + r->f1 * 0.74f; if (++r->p1 >= C1) r->p1 = 0;
    float y2 = r->c2[r->p2]; r->f2 = 0.70f * y2 + 0.30f * r->f2; r->c2[r->p2] = in + r->f2 * 0.72f; if (++r->p2 >= C2) r->p2 = 0;
    float y3 = r->c3[r->p3]; r->f3 = 0.70f * y3 + 0.30f * r->f3; r->c3[r->p3] = in + r->f3 * 0.73f; if (++r->p3 >= C3) r->p3 = 0;
    float y4 = r->c4[r->p4]; r->f4 = 0.70f * y4 + 0.30f * r->f4; r->c4[r->p4] = in + r->f4 * 0.71f; if (++r->p4 >= C4) r->p4 = 0;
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
        float l = tanhf(L[i] * 1.18f) * 0.92f;
        float r = tanhf(R[i] * 1.18f) * 0.92f;
        pcm[i * 2] = (int16_t)(l * 32767.0f);
        pcm[i * 2 + 1] = (int16_t)(r * 32767.0f);
    }
    fwrite(pcm, sizeof(int16_t), (size_t)n * 2, f);
    free(pcm);
    fclose(f);
}

/* 8-bar Jazz Form in F Major: Gm9 | C13 | Fmaj9 | D7alt | Gm9 | C13b9 | Am7 | D7b9 */
static const int CHORDS[8][4] = {
    {58, 62, 65, 69}, /* Gm9 rootless (Bb D F A) */
    {58, 62, 64, 69}, /* C13 rootless (Bb D E A) */
    {57, 60, 64, 67}, /* Fmaj9 rootless (A C E G) */
    {54, 60, 63, 66}, /* D7#9b13-ish (F# C D# F#) -> lush tension! */
    {58, 62, 65, 69}, /* Gm9 */
    {58, 61, 64, 69}, /* C13b9 (Bb Db E A) */
    {55, 60, 64, 67}, /* Am7 (G C E G) */
    {54, 60, 63, 69}, /* D7b9 turnaround */
};

/* Classic 4-beats-per-bar walking upright bass line across the 8-bar cycle! */
static const int WALK_BASS[8][4] = {
    {43, 45, 46, 47}, /* G A Bb B -> into C */
    {48, 46, 45, 43}, /* C Bb A G -> into F */
    {41, 45, 48, 49}, /* F A C C# -> into D */
    {50, 48, 46, 45}, /* D C Bb A -> into G */
    {43, 46, 50, 49}, /* G Bb D Db -> into C */
    {48, 43, 46, 44}, /* C G Bb Ab -> into A */
    {45, 48, 52, 51}, /* A C E Eb -> into D */
    {50, 45, 43, 42}, /* D A G F# -> resolves to G! */
};

/* Expressive Chet-Baker muted trumpet solo phrases (12 triplet subdivisions per bar, 0=hold, -1=rest) */
static const int SOLO_A[8][12] = {
    { 74,  0,  0, 77,  0, 76, 74,  0,  0, 72,  0, 70 },
    { 69,  0,  0,  0,  0, 67, 69,  0, 72,  0,  0, -1 },
    { 72,  0,  0, 76,  0, 79, 77,  0,  0, 76,  0, 72 },
    { 74,  0,  0,  0,  0, 72, 70,  0, 69,  0,  0, -1 },
    { 70,  0, 74, 77,  0, 81, 79,  0,  0, 77,  0, 74 },
    { 76,  0,  0, 74,  0, 73, 72,  0,  0, 69,  0, -1 },
    { 72,  0, 74, 76,  0, 79, 81,  0,  0, 79,  0, 76 },
    { 74,  0,  0, 72,  0, 70, 69,  0,  0,  0,  0, -1 },
};

static const int SOLO_B[8][12] = {
    { 81,  0, 79, 77,  0, 74, 72,  0,  0, 74,  0, 77 },
    { 79,  0,  0, 76,  0, 72, 74,  0,  0,  0,  0, -1 },
    { 77,  0, 76, 72,  0, 69, 72,  0, 76, 79,  0, 81 },
    { 82,  0,  0, 81,  0, 79, 76,  0,  0,  0,  0, -1 },
    { 79,  0, 77, 74,  0, 72, 74,  0, 77, 79,  0, 81 },
    { 82,  0, 81, 79,  0, 76, 73,  0,  0, 72,  0, -1 },
    { 76,  0,  0, 79,  0, 81, 79,  0, 76, 72,  0, 74 },
    { 72,  0,  0,  0,  0,  0, 69,  0,  0,  0,  0, -1 },
};

int main(void) {
    const float bpm = 104.0f;
    const float beat_s = 60.0f / bpm;
    const float trip_s = beat_s / 3.0f; /* True jazz triplet 8th grid! */
    const int total_bars = 32;
    const int total_trips = total_bars * 12;
    const float tail_s = 4.2f;
    const int total_samples = (int)((total_trips * trip_s + tail_s) * SR);

    float *bufL = (float *)calloc((size_t)total_samples, sizeof(float));
    float *bufR = (float *)calloc((size_t)total_samples, sizeof(float));
    if (!bufL || !bufR) return 1;

    int cur_trip = -1;
    float next_trip_t = 0.0f;
    float crackle_lp = 0.0f;

    /* Precompute dual bandpass resonator coefficients for Harmon-muted brass (1150 Hz & 2450 Hz) */
    const float w1 = (float)TWO_PI * 1150.0f / SR;
    const float r1 = 0.945f;
    const float a1_1 = -2.0f * r1 * cosf(w1);
    const float a1_2 = r1 * r1;

    const float w2 = (float)TWO_PI * 2450.0f / SR;
    const float r2 = 0.925f;
    const float a2_1 = -2.0f * r2 * cosf(w2);
    const float a2_2 = r2 * r2;

    for (int n = 0; n < total_samples; n++) {
        float t = (float)n / (float)SR;

        if (cur_trip < total_trips - 1 && t >= next_trip_t) {
            cur_trip++;
            next_trip_t += trip_s;

            int bar = cur_trip / 12;
            int sub = cur_trip % 12;
            int beat = sub / 3;
            int tr = sub % 3; /* 0 = downbeat, 2 = swung upbeat! */
            int form_bar = bar % 8;
            int intro = (bar < 4);
            int outro = (bar >= 28);

            /* Walking upright acoustic double bass on every quarter note! */
            if (tr == 0 && bar < 31) {
                float bvel = (beat == 0) ? 0.56f : 0.45f;
                if (outro && bar == 30 && beat > 0) bvel *= 0.5f;
                walk_bass((float)WALK_BASS[form_bar][beat], bvel);
            }
            /* Final warm F root resolution on bar 31 beat 0 */
            if (bar == 31 && sub == 0) {
                walk_bass(41.0f, 0.52f);
                const int end_ch[4] = {57, 60, 64, 67};
                for (int k = 0; k < 4; k++) play_rhodes((float)end_ch[k], 0.25f);
                blow_trumpet(77.0f, 0.28f);
            } else if (bar == 31 && sub == 9) {
                blow_trumpet(-1.0f, 0.0f);
            }

            /* Bill Evans syncopated Rhodes comping! */
            if (bar < 31) {
                int comp = (sub == 0) || (sub == 5) || (sub == 10 && bar % 2 == 0);
                if (intro && sub != 0 && sub != 6) comp = 0;
                if (comp) {
                    float cvel = (sub == 0) ? 0.24f : 0.17f;
                    for (int k = 0; k < 4; k++) {
                        play_rhodes((float)CHORDS[form_bar][k], cvel);
                    }
                }
            }

            /* Classic "spang-a-lang" jazz swing ride + hi-hat chick on 2 & 4 + stirred brushes! */
            if (bar < 30) {
                if (sub == 0 || sub == 3 || sub == 5 || sub == 6 || sub == 9 || sub == 11) {
                    kit.ride_env = (tr == 0) ? 0.14f : 0.085f;
                }
                if (sub == 3 || sub == 9) {
                    kit.chick_env = 0.22f;
                }
                if (!intro && (sub == 5 || sub == 11 || (sub == 2 && bar % 2 == 1))) {
                    kit.brush_env = 0.22f;
                }
                if (!intro && sub == 0) {
                    kit.kick_env = 0.34f;
                    kit.kick_ph = 0.0f;
                }
            }

            /* Harmon-muted jazz trumpet solo (enters bar 4, switches to Chorus B on bar 16!) */
            if (bar >= 4 && bar < 28) {
                int note = (bar >= 12 && bar < 20) ? SOLO_B[form_bar][sub] : SOLO_A[form_bar][sub];
                if (note > 0) {
                    blow_trumpet((float)note, 0.34f + 0.06f * fabsf(frand()));
                } else if (note < 0) {
                    blow_trumpet(-1.0f, 0.0f);
                }
            } else if (bar == 28 && sub == 0) {
                blow_trumpet(-1.0f, 0.0f);
            }
        }

        /* 1) Synthesize Vintage Rhodes with silky stereo autopan tremolo */
        float rhL = 0.0f, rhR = 0.0f;
        float trem = 0.5f + 0.36f * sinf((float)TWO_PI * 3.8f * t);
        for (int i = 0; i < MAX_RHODES; i++) {
            RhodesVoice *v = &rhodes[i];
            if (!v->active) continue;
            v->ph1 += (float)TWO_PI * v->hz / SR;
            v->ph2 += (float)TWO_PI * (v->hz * 2.0f) / SR;
            v->ph3 += (float)TWO_PI * (v->hz * 7.0f) / SR;
            float tine = sinf(v->ph3) * v->tine_env * 0.22f;
            float body = sinf(v->ph1 + 0.18f * sinf(v->ph2)) * v->env;
            float sig = (body + tine) * 0.36f;
            rhL += sig * (1.15f - trem * 0.55f);
            rhR += sig * (0.60f + trem * 0.55f);
            v->env *= 0.999935f;
            v->tine_env *= 0.9992f;
            if (v->env < 0.0005f) v->active = 0;
        }

        /* 2) Synthesize Walking Upright Bass */
        float b_sig = 0.0f;
        if (bass.active) {
            bass.ph += (float)TWO_PI * bass.hz / SR;
            if (bass.ph > TWO_PI) bass.ph -= (float)TWO_PI;
            float raw = sinf(bass.ph) + 0.35f * sinf(bass.ph * 2.0f) + 0.12f * sinf(bass.ph * 3.0f);
            float kn = sinf(bass.ph * 1.4f) * bass.knock;
            bass.lp = 0.87f * bass.lp + 0.13f * (raw * bass.env + kn);
            b_sig = bass.lp * 0.62f;
            bass.env *= 0.99986f;
            bass.knock *= 0.9955f;
            if (bass.env < 0.0005f) bass.active = 0;
        }

        /* 3) Synthesize Warm Harmon-Muted Trumpet Solo */
        float trp_sig = 0.0f;
        if (trp.active) {
            trp.age += 1.0f / SR;
            trp.cur_hz += (trp.target_hz - trp.cur_hz) * 0.0018f;
            trp.env += (trp.target_env - trp.env) * (trp.target_env > trp.env ? 0.0012f : 0.00045f);
            float vib_depth = (trp.age > 0.16f) ? fminf(1.0f, (trp.age - 0.16f) * 2.5f) : 0.0f;
            float vib = sinf((float)TWO_PI * 5.2f * trp.age) * 0.0065f * vib_depth;
            trp.ph += (float)TWO_PI * trp.cur_hz * (1.0f + vib) / SR;
            if (trp.ph > TWO_PI) trp.ph -= (float)TWO_PI;
            /* Warm band-limited brass wave + subtle air breath */
            float brass = 0.55f * sinf(trp.ph) + 0.38f * sinf(trp.ph * 2.0f)
                        + 0.25f * sinf(trp.ph * 3.0f) + 0.15f * sinf(trp.ph * 4.0f)
                        + 0.08f * sinf(trp.ph * 5.0f);
            trp.breath_lp = 0.78f * trp.breath_lp + 0.22f * frand();
            float src = (brass + trp.breath_lp * 0.09f) * trp.env;

            /* Dual Harmon-mute metallic resonators */
            float y1 = src * 0.14f - a1_1 * trp.bp1_y1 - a1_2 * trp.bp1_y2;
            trp.bp1_y2 = trp.bp1_y1; trp.bp1_y1 = y1;
            float y2 = src * 0.09f - a2_1 * trp.bp2_y1 - a2_2 * trp.bp2_y2;
            trp.bp2_y2 = trp.bp2_y1; trp.bp2_y1 = y2;
            trp_sig = (src * 0.32f + y1 * 0.52f + y2 * 0.34f) * 0.72f;
        }

        /* 4) Swung Jazz Drums */
        float dL = 0.0f, dR = 0.0f;
        if (kit.ride_env > 0.0005f) {
            static const float rf[5] = { 2870.0f, 3915.0f, 5130.0f, 6480.0f, 8210.0f };
            float rs = 0.0f;
            for (int k = 0; k < 5; k++) {
                kit.ride_ph[k] += (float)TWO_PI * rf[k] / SR;
                rs += sinf(kit.ride_ph[k]);
            }
            rs *= kit.ride_env * 0.12f;
            dL += rs * 0.65f; dR += rs * 1.15f;
            kit.ride_env *= 0.99968f;
        }
        if (kit.chick_env > 0.0005f) {
            float wn = frand();
            float hp = wn - kit.chick_lp;
            kit.chick_lp = 0.65f * kit.chick_lp + 0.35f * wn;
            float ch = hp * kit.chick_env * 0.28f;
            dL += ch * 1.1f; dR += ch * 0.7f;
            kit.chick_env *= 0.9978f;
        }
        if (kit.brush_env > 0.0005f) {
            float wn = frand();
            kit.brush_lp1 = 0.70f * kit.brush_lp1 + 0.30f * wn;
            kit.brush_lp2 = 0.93f * kit.brush_lp2 + 0.07f * kit.brush_lp1;
            float bp = (kit.brush_lp1 - kit.brush_lp2) * kit.brush_env * 0.55f;
            dL += bp * 0.95f; dR += bp * 0.95f;
            kit.brush_env *= 0.99935f;
        }
        if (kit.kick_env > 0.0008f) {
            float khz = 52.0f + 65.0f * kit.kick_env * kit.kick_env;
            kit.kick_ph += (float)TWO_PI * khz / SR;
            float ks = sinf(kit.kick_ph) * kit.kick_env * 0.34f;
            dL += ks; dR += ks;
            kit.kick_env *= 0.99935f;
        }

        /* Tiny cozy vinyl dust warmth */
        float dust = (frand() > 0.99975f) ? frand() * 0.055f : 0.0f;
        crackle_lp = 0.92f * crackle_lp + 0.08f * (frand() * 0.006f + dust);

        float dryL = rhL * 0.85f + b_sig + dL + trp_sig * 0.72f + crackle_lp;
        float dryR = rhR * 0.85f + b_sig + dR + trp_sig * 1.05f + crackle_lp;

        float wetL = run_rev(&revL, rhL * 0.45f + trp_sig * 0.85f + dL * 0.25f);
        float wetR = run_rev(&revR, rhR * 0.45f + trp_sig * 0.85f + dR * 0.25f);

        float env_m = 1.0f;
        if (t < 0.8f) env_m = t / 0.8f;
        float rem = (float)(total_samples - n) / (float)SR;
        if (rem < 3.2f) env_m *= (rem / 3.2f);

        bufL[n] = (dryL + wetL * 0.28f) * env_m;
        bufR[n] = (dryR + wetR * 0.28f) * env_m;
    }

    float pk = 0.001f;
    for (int i = 0; i < total_samples; i++) {
        float a = fabsf(bufL[i]); if (a > pk) pk = a;
        float b = fabsf(bufR[i]); if (b > pk) pk = b;
    }
    float sc = 0.85f / pk;
    for (int i = 0; i < total_samples; i++) { bufL[i] *= sc; bufR[i] *= sc; }

    write_wav("38_christmas_morning_jazz_trio.wav", bufL, bufR, total_samples);
    free(bufL); free(bufR);
    printf("Rendered %d samples (%.2fs) -> 38_christmas_morning_jazz_trio.wav\n", total_samples, (float)total_samples / SR);
    return 0;
}
