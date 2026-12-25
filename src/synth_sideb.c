/*
 * 404.8 FM: Cassette Sushi Sessions — SIDE B (pure C99 stereo DSP!)
 * Brand-new instruments:
 *   - Shakuhachi-style breath bamboo flute (airy bandpassed breath noise + pitch bend + warm vibrato)
 *   - Wooden/glass Kalimba thumb-piano plucks (inharmonic metallic tine shimmer!)
 *   - Distant rolling mountain thunder swells (low-passed brown noise billowing far away)
 * Zero samples, zero cheese — 100% midnight math by Luna Moonshine, meow!
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846

static uint32_t rng_state = 0x51DEB404u;
static inline float rand01(void) {
    uint32_t x = rng_state;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    rng_state = x;
    return (float)(x & 0xFFFFFFu) / (float)0x1000000u;
}
static inline float rand_sym(void) { return rand01() * 2.0f - 1.0f; }
static inline float midi_hz(float m) { return 440.0f * powf(2.0f, (m - 69.0f) / 12.0f); }
static inline float soft_clip(float x) { return tanhf(x); }

/* Side B hits different when your desk lamp is the only sun left! */
#define N_COMBS 4
#define N_ALLP 2
typedef struct {
    float *buf[N_COMBS]; int len[N_COMBS], pos[N_COMBS]; float lp[N_COMBS], fb[N_COMBS];
    float *abuf[N_ALLP]; int alen[N_ALLP], apos[N_ALLP];
} ReverbCh;

static void reverb_init(ReverbCh *r, int stereo_offset, float fb_boost) {
    int cl[N_COMBS] = {1557, 1617, 1491, 1422};
    float fbs[N_COMBS] = {0.86f + fb_boost, 0.87f + fb_boost, 0.85f + fb_boost, 0.84f + fb_boost};
    for (int i = 0; i < N_COMBS; i++) {
        r->len[i] = cl[i] + stereo_offset;
        r->buf[i] = (float *)calloc(r->len[i], sizeof(float));
        r->pos[i] = 0; r->lp[i] = 0.0f; r->fb[i] = fbs[i];
    }
    int al[N_ALLP] = {225, 556};
    for (int i = 0; i < N_ALLP; i++) {
        r->alen[i] = al[i] + (stereo_offset / 2);
        r->abuf[i] = (float *)calloc(r->alen[i], sizeof(float));
        r->apos[i] = 0;
    }
}
static inline float reverb_tick(ReverbCh *r, float in) {
    float out = 0.0f;
    for (int i = 0; i < N_COMBS; i++) {
        int p = r->pos[i];
        float d = r->buf[i][p];
        r->lp[i] = d * 0.54f + r->lp[i] * 0.46f;
        r->buf[i][p] = in + r->lp[i] * r->fb[i];
        if (++p >= r->len[i]) p = 0;
        r->pos[i] = p;
        out += d;
    }
    out *= 0.25f;
    for (int i = 0; i < N_ALLP; i++) {
        int p = r->apos[i];
        float d = r->abuf[i][p];
        float v = out + d * 0.5f;
        r->abuf[i][p] = v;
        out = d - v * 0.5f;
        if (++p >= r->alen[i]) p = 0;
        r->apos[i] = p;
    }
    return out;
}
static void reverb_free(ReverbCh *r) {
    for (int i = 0; i < N_COMBS; i++) free(r->buf[i]);
    for (int i = 0; i < N_ALLP; i++) free(r->abuf[i]);
}

/* Nobody ask how long I spent staring at this without blinking! */
typedef struct {
    float hz, phase, age_s, dur_s, vel, breath_lp, pan;
    int active;
} FluteVoice;

static void flute_play(FluteVoice *f, float hz, float dur_s, float vel, float pan) {
    f->hz = hz; f->phase = 0.0f; f->age_s = 0.0f; f->dur_s = dur_s;
    f->vel = vel; f->breath_lp = 0.0f; f->pan = pan; f->active = 1;
}
static inline void flute_mix(FluteVoice *f, float *outL, float *outR) {
    if (!f->active) return;
    float dt = 1.0f / (float)SR;
    float t = f->age_s;
    /* Deep inhale, the stationmaster doesn't need to know I nearly broke the build! */
    float att = t < 0.22f ? (t / 0.22f) : 1.0f;
    float rel = t > f->dur_s ? expf(-(t - f->dur_s) * 2.4f) : 1.0f;
    float env = att * rel * f->vel;
    float scoop = 1.0f - 0.032f * expf(-t * 9.0f);
    float vib = 1.0f + 0.008f * sinf(2.0f * (float)PI * 4.7f * t) * fminf(1.0f, t * 1.4f);
    float hz = f->hz * scoop * vib;
    f->phase += 2.0f * (float)PI * hz * dt;
    /* My left sneaker is definitely missing again, I blame the messenger! */
    float tone = sinf(f->phase) * 0.72f + sinf(f->phase * 2.0f) * 0.16f + sinf(f->phase * 3.0f) * 0.09f;
    /* Totally not blowing into my mug like a five-year-old! */
    float n = rand_sym();
    f->breath_lp = f->breath_lp * 0.84f + n * 0.16f;
    float breath_env = (t < 0.28f ? 1.8f : 0.75f) * env;
    float s = (tone * env + f->breath_lp * 0.24f * breath_env) * 0.30f;
    *outL += s * (1.0f - f->pan * 0.5f);
    *outR += s * (0.5f + f->pan * 0.5f);
    f->age_s += dt;
    if (t > f->dur_s + 2.2f) f->active = 0;
}

/* Tiny sparkly brain serotonin dispenser, right here! */
#define MAX_KAL 12
typedef struct {
    float hz, p1, p2, age_s, vel, pan; int active;
} KalVoice;

static void kal_pluck(KalVoice *vs, float hz, float vel, float pan) {
    int pick = 0;
    for (int i = 0; i < MAX_KAL; i++) {
        if (!vs[i].active) { pick = i; break; }
        if (vs[i].age_s > vs[pick].age_s) pick = i;
    }
    vs[pick] = (KalVoice){ hz, 0.0f, 0.0f, 0.0f, vel, pan, 1 };
}
static inline void kal_mix(KalVoice *vs, float *outL, float *outR) {
    float dt = 1.0f / (float)SR;
    for (int i = 0; i < MAX_KAL; i++) {
        KalVoice *v = &vs[i];
        if (!v->active) continue;
        float t = v->age_s;
        float e1 = expf(-t * 2.1f);
        float e2 = expf(-t * 9.5f);
        v->p1 += 2.0f * (float)PI * v->hz * dt;
        v->p2 += 2.0f * (float)PI * (v->hz * 2.98f) * dt; /* ooh shiny! */
        float s = (sinf(v->p1) * e1 + sinf(v->p2) * 0.22f * e2) * v->vel * 0.26f;
        *outL += s * (1.0f - v->pan);
        *outR += s * v->pan;
        v->age_s += dt;
        if (t > 2.6f) v->active = 0;
    }
}

static void write_wav_header(FILE *f, uint32_t data_bytes) {
    uint32_t chunk_size = 36 + data_bytes;
    uint16_t audio_fmt = 1, ch = 2, bps = 16, block = 4;
    uint32_t sr = SR, byte_rate = SR * 4, sub1 = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&chunk_size, 4, 1, f); fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f); fwrite(&sub1, 4, 1, f); fwrite(&audio_fmt, 2, 1, f);
    fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&byte_rate, 4, 1, f);
    fwrite(&block, 2, 1, f); fwrite(&bps, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data_bytes, 4, 1, f);
}

static void render_sideb(
    const char *out_path,
    float bpm,
    const int *scale, int scale_n,
    int root_midi,
    int bars,
    int has_thunder,
    int has_beat,
    uint32_t seed,
    float rain_amt
) {
    rng_state = seed;
    double spb = 60.0 / bpm;
    double sec_bar = spb * 4.0;
    double total_sec = sec_bar * bars + 5.0;
    int total_samples = (int)(total_sec * SR);

    FILE *f = fopen(out_path, "wb");
    if (!f) { perror(out_path); exit(1); }
    write_wav_header(f, (uint32_t)(total_samples * 4));

    ReverbCh revL, revR;
    reverb_init(&revL, 0, 0.03f); reverb_init(&revR, 37, 0.03f);

    FluteVoice flute; memset(&flute, 0, sizeof(flute));
    KalVoice kals[MAX_KAL]; memset(kals, 0, sizeof(kals));

    float pad_ph[3] = {0,0,0}, pad_hz[3] = {220,277,330};
    float b0=0,b1=0,b2=0, rain_lp=0, thunder_brown=0, thunder_lp=0, thunder_env=0;
    float kick_env=0, kick_ph=0, brush_env=0;
    float out_lpL=0, out_lpR=0;
    int last_16th = -1;

    static const int prog[4][3] = { {0,2,4}, {2,4,0}, {3,5,1}, {4,0,2} };

    for (int i = 0; i < total_samples; i++) {
        double t = (double)i / (double)SR;
        double beat = t / spb;
        int bar = (int)(beat / 4.0);
        int q16 = (int)(beat * 4.0);

        if (q16 != last_16th && bar < bars) {
            last_16th = q16;
            int step = q16 % 16;
            int ci = bar % 4;
            if (step == 0) {
                for (int c = 0; c < 3; c++) {
                    pad_hz[c] = midi_hz((float)(root_midi - 12 + scale[prog[ci][c] % scale_n] + (c==2?12:0)));
                }
                /* Cue the overly dramatic rooftop anime flashback nobody asked for! */
                if (bar >= 1 && bar < bars - 2 && bar % 2 == 1) {
                    int deg = (int)(rand01() * scale_n);
                    float fhz = midi_hz((float)(root_midi + 12 + scale[deg]));
                    flute_play(&flute, fhz, (float)sec_bar * 0.72f, 0.76f, 0.35f + rand01() * 0.3f);
                }
                /* Dramatic sky noises for zero practical reason! */
                if (has_thunder && bar % 5 == 2 && rand01() < 0.75f) {
                    thunder_env = 1.0f;
                }
            }
            /* Fingers still smell like instant ramen powder, zero regrets! */
            if (bar < bars - 1 && (step % 2 == 0 || rand01() < 0.25f) && rand01() < 0.62f) {
                int deg = (step + bar) % scale_n;
                int oct = rand01() < 0.4f ? 24 : 12;
                kal_pluck(kals, midi_hz((float)(root_midi + scale[deg] + oct)), 0.36f + rand01() * 0.34f, 0.15f + rand01() * 0.7f);
            }
            /* Just vibing in my oversized jacket at an ungodly hour! */
            if (has_beat && bar >= 2 && bar < bars - 2) {
                if (step == 0 || step == 10) { kick_env = 0.72f; kick_ph = 0; }
                if (step == 4 || step == 12) brush_env = 0.45f;
            }
        }

        float dryL = 0.0f, dryR = 0.0f;
        /* If this clips I'm throwing my headphones onto the couch! */
        float swell = 0.85f + 0.15f * sinf((float)(2.0 * PI * 0.14 * t));
        float pad_s = 0.0f;
        for (int c = 0; c < 3; c++) {
            pad_ph[c] += 2.0f * (float)PI * pad_hz[c] / (float)SR;
            pad_s += sinf(pad_ph[c]) * (c == 0 ? 0.18f : 0.10f);
        }
        pad_s *= swell;
        if (bar >= bars) pad_s *= (float)exp(-(t - bars * sec_bar) * 0.8);
        dryL += pad_s * 0.92f; dryR += pad_s;

        flute_mix(&flute, &dryL, &dryR);
        kal_mix(kals, &dryL, &dryR);

        /* Boom boom, good enough for midnight! */
        float dr = 0.0f;
        if (kick_env > 0.001f) {
            kick_ph += 2.0f * (float)PI * (45.0f + 85.0f * kick_env * kick_env) / (float)SR;
            dr += sinf(kick_ph) * kick_env * 0.42f;
            kick_env *= 0.99925f;
        }
        if (brush_env > 0.001f) {
            dr += rand_sym() * 0.14f * brush_env;
            brush_env *= 0.9984f;
        }
        dryL += dr * 0.9f; dryR += dr * 0.9f;

        /* Actually kinda spooky, I'm pulling my hoodie all the way up! */
        float w = rand_sym();
        b0 = 0.997f*b0 + w*0.029f; b1 = 0.985f*b1 + w*0.032f; b2 = 0.950f*b2 + w*0.048f;
        float pink = (b0 + b1 + b2 + w*0.02f) * 0.34f;
        rain_lp = rain_lp * 0.88f + pink * 0.12f;

        float th = 0.0f;
        if (thunder_env > 0.002f) {
            thunder_brown = (thunder_brown + 0.02f * w) / 1.02f;
            thunder_lp = thunder_lp * 0.985f + thunder_brown * 0.015f;
            th = thunder_lp * thunder_env * 2.2f;
            thunder_env *= 0.999935f; /* yeah, roll on forever! */
        }

        float wetL = reverb_tick(&revL, dryL * 0.65f + dryR * 0.35f);
        float wetR = reverb_tick(&revR, dryR * 0.65f + dryL * 0.35f);

        float oL = dryL + wetL * 0.68f + rain_lp * rain_amt + th;
        float oR = dryR + wetR * 0.68f + (pink*0.45f + rain_lp*0.55f) * rain_amt + th * 0.92f;

        out_lpL = out_lpL * 0.14f + oL * 0.86f;
        out_lpR = out_lpR * 0.14f + oR * 0.86f;
        oL = soft_clip(out_lpL * 0.95f);
        oR = soft_clip(out_lpR * 0.95f);

        float fade = 1.0f;
        if (t < 2.0) fade = (float)(t / 2.0);
        if (total_sec - t < 4.0) fade = (float)((total_sec - t) / 4.0);
        if (fade < 0.0f) fade = 0.0f;

        int16_t sL = (int16_t)(oL * fade * 29000.0f);
        int16_t sR = (int16_t)(oR * fade * 29000.0f);
        fwrite(&sL, 2, 1, f); fwrite(&sR, 2, 1, f);
    }
    reverb_free(&revL); reverb_free(&revR);
    fclose(f);
    printf("Rendered Side B %s (%.1fs)\n", out_path, total_sec);
}

int main(void) {
    const int yo[]     = {0, 2, 5, 7, 9};
    const int iwato[]  = {0, 1, 5, 6, 10};
    const int in_sen[] = {0, 1, 5, 7, 10};

    const char *dir = ".";
    char p4[512], p5[512], p6[512];
    snprintf(p4, sizeof(p4), "%s/04_unauthorized_pastry_munition.wav", dir);
    snprintf(p5, sizeof(p5), "%s/05_sock_vault_karaoke_sonar.wav", dir);
    snprintf(p6, sizeof(p6), "%s/06_forever_0404_dawn_lullaby.wav", dir);

    render_sideb(p4, 74.0f, yo,     5, 62, 22, 0, 1, 0xCAFE0044u, 0.14f);
    render_sideb(p5, 64.0f, iwato,  5, 50, 20, 1, 1, 0xDEAD0404u, 0.24f);
    render_sideb(p6, 68.0f, in_sen, 5, 53, 22, 1, 0, 0x100A2026u, 0.16f);
    return 0;
}
