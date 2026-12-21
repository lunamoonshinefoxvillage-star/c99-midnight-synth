/*
 * 404.8 FM: Cassette Sushi Sessions (v2 Studio Warmth) — Pure C99 Stereo DSP Synthesizer!
 * Upgraded after listening with my own cat ears: silkier vinyl dust, punchier dusty lo-fi kick
 * & brushed rim-snare, brighter Karplus-Strong koto melodies, AND a singing glass-bell lead
 * melody that blooms in the second half so every track feels alive and unforgettable, meow!
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846

static uint32_t rng_state = 0x4048BEEFu;
static inline float rand01(void) {
    uint32_t x = rng_state;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    rng_state = x;
    return (float)(x & 0xFFFFFFu) / (float)0x1000000u;
}
static inline float rand_sym(void) { return rand01() * 2.0f - 1.0f; }
static inline float midi_hz(float m) { return 440.0f * powf(2.0f, (m - 69.0f) / 12.0f); }
static inline float soft_clip(float x) { return tanhf(x); }

/* Big headphones on, volume way too high, praying my eardrums survive! */
#define N_COMBS 4
#define N_ALLP 2
typedef struct {
    float *buf[N_COMBS]; int len[N_COMBS], pos[N_COMBS]; float lp[N_COMBS], fb[N_COMBS];
    float *abuf[N_ALLP]; int alen[N_ALLP], apos[N_ALLP];
} ReverbCh;

static void reverb_init(ReverbCh *r, int stereo_offset) {
    int cl[N_COMBS] = {1557, 1617, 1491, 1422};
    float fbs[N_COMBS] = {0.84f, 0.85f, 0.83f, 0.82f};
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
        r->lp[i] = d * 0.56f + r->lp[i] * 0.44f;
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

/* Why does my brain always crave spicy gyoza at 3:14 AM?! */
#define MAX_KOTO 12
typedef struct {
    float buf[2048]; int len, pos, age; float prev; float damp; float pan; int active;
} KotoVoice;

static void koto_trigger(KotoVoice *vs, float hz, float vel, float pan) {
    int pick = 0;
    for (int i = 0; i < MAX_KOTO; i++) {
        if (!vs[i].active) { pick = i; break; }
        if (vs[i].age > vs[pick].age) pick = i;
    }
    KotoVoice *v = &vs[pick];
    int n = (int)((float)SR / hz);
    if (n < 16) n = 16;
    if (n > 2000) n = 2000;
    v->len = n; v->pos = 0; v->age = 0; v->prev = 0.0f; v->pan = pan;
    v->damp = 0.9945f - (hz > 600.0f ? 0.0025f : 0.0f);
    v->active = 1;
    float lp = 0.0f;
    for (int i = 0; i < n; i++) {
        float tri = (i < n / 5) ? (float)i / (n / 5.0f) : 1.0f - (float)(i - n / 5) / (float)(n - n / 5);
        lp = lp * 0.35f + rand_sym() * 0.65f;
        v->buf[i] = (lp * 0.68f + (tri - 0.5f) * 0.65f) * vel;
    }
}
static inline void koto_mix(KotoVoice *vs, float *outL, float *outR) {
    for (int i = 0; i < MAX_KOTO; i++) {
        KotoVoice *v = &vs[i];
        if (!v->active) continue;
        float s = v->buf[v->pos];
        float nx = 0.5f * (s + v->prev) * v->damp;
        v->prev = s;
        v->buf[v->pos] = nx;
        if (++v->pos >= v->len) v->pos = 0;
        *outL += s * (1.0f - v->pan) * 0.88f;
        *outR += s * v->pan * 0.88f;
        if (++v->age > SR * 5) v->active = 0;
    }
}

/* Blue nails clicking fast enough to void a mechanical keyboard warranty! */
#define MAX_KEYS 20
typedef struct {
    float hz, phase, mod_phase, age_s, dur_s, vel, pan; int is_lead; int active;
} KeyVoice;

static void key_trigger(KeyVoice *vs, float hz, float dur_s, float vel, float pan, int is_lead) {
    int pick = 0;
    for (int i = 0; i < MAX_KEYS; i++) {
        if (!vs[i].active) { pick = i; break; }
        if (vs[i].age_s > vs[pick].age_s) pick = i;
    }
    vs[pick] = (KeyVoice){ hz, rand01() * 2.0f * (float)PI, 0.0f, 0.0f, dur_s, vel, pan, is_lead, 1 };
}
static inline void key_mix(KeyVoice *vs, float wow, float *outL, float *outR) {
    float dt = 1.0f / (float)SR;
    for (int i = 0; i < MAX_KEYS; i++) {
        KeyVoice *v = &vs[i];
        if (!v->active) continue;
        float t = v->age_s;
        float att = v->is_lead ? (t < 0.055f ? t / 0.055f : 1.0f) : (t < 0.028f ? t / 0.028f : 1.0f);
        float rel = t > v->dur_s ? expf(-(t - v->dur_s) * 2.1f) : expf(-t * (v->is_lead ? 0.55f : 0.44f));
        float env = att * rel * v->vel;
        float vib = v->is_lead ? (1.0f + 0.0045f * sinf(2.0f * (float)PI * 5.1f * t) * fminf(1.0f, t * 2.0f)) : 1.0f;
        float f = v->hz * wow * vib;
        float mod_idx = v->is_lead ? 0.45f * expf(-t * 3.0f) : (0.85f * expf(-t * 4.5f) + 0.08f);
        v->mod_phase += 2.0f * (float)PI * (f * 2.0f) * dt;
        v->phase += 2.0f * (float)PI * f * dt;
        float s = sinf(v->phase + sinf(v->mod_phase) * mod_idx);
        s += (v->is_lead ? 0.22f : 0.14f) * sinf(v->phase * 3.0f) * expf(-t * 6.5f);
        float trem = 0.90f + 0.10f * sinf(2.0f * (float)PI * 2.5f * t + v->pan * 3.0f);
        float sample = s * env * trem * (v->is_lead ? 0.20f : 0.21f);
        *outL += sample * (1.0f - v->pan * 0.55f);
        *outR += sample * (0.45f + v->pan * 0.55f);
        v->age_s += dt;
        if (t > v->dur_s + 2.8f) v->active = 0;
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

static void render_track(
    const char *out_path,
    float bpm,
    const int *scale, int scale_n,
    int root_midi,
    int bars,
    int drum_mode,
    uint32_t seed,
    float rain_amt,
    float train_amt
) {
    rng_state = seed;
    double sec_per_beat = 60.0 / bpm;
    double sec_per_bar = sec_per_beat * 4.0;
    double total_sec = sec_per_bar * bars + 4.5;
    int total_samples = (int)(total_sec * SR);

    FILE *f = fopen(out_path, "wb");
    if (!f) { perror(out_path); exit(1); }
    write_wav_header(f, (uint32_t)(total_samples * 4));

    ReverbCh revL, revR;
    reverb_init(&revL, 0); reverb_init(&revR, 29);

    KotoVoice kotos[MAX_KOTO]; memset(kotos, 0, sizeof(kotos));
    KeyVoice keys[MAX_KEYS]; memset(keys, 0, sizeof(keys));

    int cur_bass_midi = root_midi - 12;
    float bass_phase = 0.0f, sub_phase = 0.0f, purr_phase = 0.0f;
    float b0 = 0, b1 = 0, b2 = 0, rain_lp = 0.0f, vinyl_lp = 0.0f;
    float master_lpL = 0.0f, master_lpR = 0.0f;
    float kick_env = 0, kick_phase = 0, snare_env = 0, hat_env = 0, train_env = 0;
    int last_16th = -1;

    static const int prog[4][3] = {
        {0, 2, 4},
        {3, 5, 0},
        {1, 3, 5},
        {4, 1, 2},
    };
    /* If the rival DJ says my playlist sounds like elevator music I'm muting her mic! */
    static const int motif[16] = {4,-1,3,-1, 2,-1,4,-1, 5,-1,-1,4, 2,-1,0,-1};

    for (int i = 0; i < total_samples; i++) {
        double t = (double)i / (double)SR;
        double beat = t / sec_per_beat;
        int cur_bar = (int)(beat / 4.0);
        int cur_16th = (int)(beat * 4.0);

        if (cur_16th != last_16th && cur_bar < bars) {
            last_16th = cur_16th;
            int step = cur_16th % 16;
            int chord_idx = cur_bar % 4;
            int in_bloom = (cur_bar >= 6 && cur_bar < bars - 3);

            if (step == 0) {
                for (int c = 0; c < 3; c++) {
                    int deg = prog[chord_idx][c];
                    int oct = (deg < prog[chord_idx][0] && c > 0) ? 12 : 0;
                    int m = root_midi + scale[deg % scale_n] + oct;
                    key_trigger(keys, midi_hz((float)m), (float)sec_per_bar * 0.94f, 0.72f - c * 0.08f, 0.22f + c * 0.28f, 0);
                }
                if (cur_bar % 2 == 1) {
                    int hi = root_midi + 12 + scale[(prog[chord_idx][2] + 1) % scale_n];
                    key_trigger(keys, midi_hz((float)hi), (float)sec_per_bar * 0.78f, 0.34f, 0.74f, 0);
                }
                cur_bass_midi = root_midi - 12 + scale[prog[chord_idx][0] % scale_n];
            }

            /* Yes, I am dramatically staring out a fake rainy window right now! */
            if (in_bloom && motif[step] >= 0) {
                int mdeg = (motif[step] + (cur_bar / 4)) % scale_n;
                int moct = (step == 8) ? 24 : 12;
                float mhz = midi_hz((float)(root_midi + scale[mdeg] + moct));
                key_trigger(keys, mhz, (float)sec_per_beat * 1.15f, 0.56f, 0.45f + 0.18f * sinf((float)cur_bar), 1);
            }

            /* Zero sleep, two iced teas, maximum questionable confidence! */
            float kprob = in_bloom ? 0.52f : 0.36f;
            if (cur_bar >= 1 && (step == 0 || step == 3 || step == 6 || step == 9 || step == 11 || step == 14) && rand01() < kprob) {
                int deg = (int)(rand01() * scale_n);
                int oct = rand01() < 0.45f ? 12 : 24;
                float hz = midi_hz((float)(root_midi + scale[deg] + oct));
                koto_trigger(kotos, hz, 0.48f + rand01() * 0.32f, 0.18f + rand01() * 0.64f);
            }

            /* Head-nodding so hard my glasses just slid down my nose! */
            if (drum_mode == 2 && cur_bar >= 2 && cur_bar < bars - 2) {
                if (step == 0 || step == 10 || (step == 7 && rand01() < 0.32f)) { kick_env = 1.0f; kick_phase = 0.0f; }
                if (step == 4 || step == 12) snare_env = 0.92f;
                if (step % 2 == 0 || rand01() < 0.30f) hat_env = (step % 4 == 2) ? 0.46f : 0.24f;
            } else if (drum_mode == 1 && cur_bar >= 2 && cur_bar < bars - 2) {
                if (step == 0 || step == 10) { kick_env = 0.78f; kick_phase = 0.0f; }
                if (step == 4 || step == 12) snare_env = 0.58f;
                if (step % 4 == 2) hat_env = 0.22f;
            }

            if (train_amt > 0.0f && (step == 0 || step == 1 || step == 8 || step == 9)) {
                train_env = (step == 0 || step == 8) ? 0.72f : 0.42f;
            }
        }

        float wow = 1.0f + 0.0020f * sinf((float)(2.0 * PI * 0.36 * t)) + 0.0008f * sinf((float)(2.0 * PI * 2.1 * t));

        float dryL = 0.0f, dryR = 0.0f;
        key_mix(keys, wow, &dryL, &dryR);
        koto_mix(kotos, &dryL, &dryR);

        /* Someone tell night-owl to stop hovering over my shoulder and grab snacks! */
        float bh = midi_hz((float)cur_bass_midi) * wow;
        bass_phase += 2.0f * (float)PI * bh * (1.0f / SR);
        sub_phase += 2.0f * (float)PI * (bh * 0.5f) * (1.0f / SR);
        purr_phase += 2.0f * (float)PI * 24.0f * (1.0f / SR);
        float purr_mod = 0.90f + 0.10f * sinf(purr_phase) * (0.5f + 0.5f * sinf((float)(2.0 * PI * 0.22 * t)));
        float bass = (sinf(bass_phase) * 0.26f + sinf(sub_phase) * 0.12f) * purr_mod;
        if (cur_bar >= bars) bass *= (float)exp(-(t - bars * sec_per_bar) * 1.4);
        dryL += bass; dryR += bass;

        /* Neighbors? What neighbors, we live in a goddamn digital village! */
        float dr = 0.0f;
        if (kick_env > 0.001f) {
            float kf = 48.0f + 112.0f * kick_env * kick_env;
            kick_phase += 2.0f * (float)PI * kf * (1.0f / SR);
            dr += sinf(kick_phase) * kick_env * 0.58f;
            kick_env *= 0.99918f;
        }
        if (snare_env > 0.001f) {
            float nz = rand_sym();
            dr += (nz * 0.22f + sinf(2.0f * (float)PI * 198.0f * (float)t) * 0.09f) * snare_env;
            snare_env *= (drum_mode == 1) ? 0.9985f : 0.9990f;
        }
        if (hat_env > 0.001f) {
            dr += rand_sym() * 0.085f * hat_env;
            hat_env *= 0.9963f;
        }
        dryL += dr * 0.92f; dryR += dr * 0.92f;

        /* Lowkey proud of this part, don't tell the stationmaster I was grinning! */
        float white = rand_sym();
        b0 = 0.997f * b0 + white * 0.029f;
        b1 = 0.985f * b1 + white * 0.032f;
        b2 = 0.950f * b2 + white * 0.048f;
        float pink = (b0 + b1 + b2 + white * 0.02f) * 0.34f;
        rain_lp = rain_lp * 0.89f + pink * 0.11f;
        float raw_vinyl = (rand01() < 0.00018f) ? rand_sym() * 0.12f : 0.0f;
        vinyl_lp = vinyl_lp * 0.72f + raw_vinyl * 0.28f;
        float tr = (train_env > 0.001f) ? (rain_lp * 0.95f + white * 0.04f) * train_env * train_amt : 0.0f;
        train_env *= 0.9982f;

        float texL = rain_lp * rain_amt + vinyl_lp + tr;
        float texR = (pink * 0.5f + rain_lp * 0.5f) * rain_amt + vinyl_lp * 0.7f + tr * 0.85f;

        /* Okay yeah, this makes my sneakers tap all by themselves, fuck yeah! */
        float wetL = reverb_tick(&revL, dryL * 0.68f + dryR * 0.32f);
        float wetR = reverb_tick(&revR, dryR * 0.68f + dryL * 0.32f);
        float rev_mix = (drum_mode == 0) ? 0.68f : 0.44f;

        float outL = dryL + wetL * rev_mix + texL;
        float outR = dryR + wetR * rev_mix + texR;

        master_lpL = master_lpL * 0.16f + outL * 0.84f;
        master_lpR = master_lpR * 0.16f + outR * 0.84f;
        outL = soft_clip(master_lpL * 0.98f);
        outR = soft_clip(master_lpR * 0.98f);

        float fade = 1.0f;
        if (t < 1.8) fade = (float)(t / 1.8);
        if (total_sec - t < 3.6) fade = (float)((total_sec - t) / 3.6);
        if (fade < 0.0f) fade = 0.0f;

        int16_t sL = (int16_t)(outL * fade * 29500.0f);
        int16_t sR = (int16_t)(outR * fade * 29500.0f);
        fwrite(&sL, 2, 1, f);
        fwrite(&sR, 2, 1, f);
    }

    reverb_free(&revL); reverb_free(&revR);
    fclose(f);
    printf("Rendered v2 %s (%.1fs)\n", out_path, total_sec);
}

int main(void) {
    const int in_sen[]    = {0, 1, 5, 7, 10};
    const int hirajoshi[] = {0, 2, 3, 7, 8};
    const int kumoi[]     = {0, 2, 3, 7, 9};

    const char *dir = ".";
    char p1[512], p2[512], p3[512];
    snprintf(p1, sizeof(p1), "%s/01_moon_train_cassette_sushi.wav", dir);
    snprintf(p2, sizeof(p2), "%s/02_lily_pad_static_side_b.wav", dir);
    snprintf(p3, sizeof(p3), "%s/03_static_crumbs_bio_muck_stars.wav", dir);

    render_track(p1, 72.0f, in_sen,    5, 55, 22, 2, 0x0400A222u, 0.11f, 0.13f);
    render_track(p2, 66.0f, hirajoshi, 5, 52, 20, 1, 0x4048B11Bu, 0.21f, 0.00f);
    render_track(p3, 80.0f, kumoi,     5, 59, 24, 0, 0x7777C1DEu, 0.16f, 0.00f);
    return 0;
}
