/*
 * 404.8 FM — VOLUME 3: MIDNIGHT STARLIGHT (Tracks 17–24)
 * Completes the 24-Track Pure-C99 Zero-Dependency Triple LP Box Set!
 * New pure-math DSP instruments:
 *   - Resonant 2-pole SVF Acid Filter (TB-303 style envelope sweep!)
 *   - Booming O-Daiko Japanese Taiko Membrane Drum + Bamboo Shakuhachi
 *   - Syrupy Detuned DX7 Vaporwave Chorus Pad
 *   - Stereo Sweeping Concert Harp Glissando (Karplus-Strong!)
 *   - Funky FM Slap Bass, Clavinet & Brass Stabs
 *   - Warm Hammered Felt Piano in Snow Wind
 *   - Celtic Pennywhistle + Bodhran + Rail-Clack Groove (for a kiwi bird in North Wales!)
 *   - Bowed Cello + Violin Duet + Suikinkutsu Starlight Finale
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846f

static uint32_t rng_state = 0x57A84048u;
static inline float rand01(void) {
    uint32_t x = rng_state;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    rng_state = x;
    return (float)(x & 0xFFFFFFu) / (float)0x1000000u;
}
static inline float rand_sym(void) { return rand01() * 2.0f - 1.0f; }
static inline float midi_hz(float m) { return 440.0f * powf(2.0f, (m - 69.0f) / 12.0f); }
static inline float soft_clip(float x) { return tanhf(x); }

/* --- State Variable Filter (Resonant Acid LP / Formant BP!) --- */
typedef struct { float low, band; } SVF;
static inline float svf_lp(SVF *f, float x, float cutoff_hz, float q) {
    float g = 2.0f * sinf(PI * fminf(cutoff_hz, 12000.0f) / (float)SR);
    float d = 1.0f / fmaxf(0.55f, q);
    float hp = x - f->low - d * f->band;
    f->band += g * hp;
    f->low += g * f->band;
    if (!isfinite(f->low)) { f->low = 0; f->band = 0; }
    return f->low;
}
static inline float svf_bp(SVF *f, float x, float cutoff_hz, float q) {
    svf_lp(f, x, cutoff_hz, q);
    return f->band;
}

/* --- Stereo Schroeder Hall Reverb --- */
#define N_COMBS 4
#define N_ALLP 2
typedef struct {
    float *buf[N_COMBS]; int len[N_COMBS], pos[N_COMBS]; float lp[N_COMBS], fb[N_COMBS];
    float *abuf[N_ALLP]; int alen[N_ALLP], apos[N_ALLP];
} ReverbCh;

static void reverb_init(ReverbCh *r, int stereo_offset, float decay) {
    memset(r, 0, sizeof(*r));
    int cl[N_COMBS] = {1557, 1617, 1491, 1422};
    float fbs[N_COMBS] = {decay, decay + 0.01f, decay - 0.01f, decay - 0.02f};
    for (int i = 0; i < N_COMBS; i++) {
        r->len[i] = cl[i] + stereo_offset;
        r->buf[i] = (float *)calloc(r->len[i], sizeof(float));
        r->fb[i] = fbs[i];
    }
    int al[N_ALLP] = {225, 556};
    for (int i = 0; i < N_ALLP; i++) {
        r->alen[i] = al[i] + (stereo_offset / 2);
        r->abuf[i] = (float *)calloc(r->alen[i], sizeof(float));
    }
}
static inline float reverb_tick(ReverbCh *r, float in) {
    float out = 0.0f;
    for (int i = 0; i < N_COMBS; i++) {
        int p = r->pos[i];
        float d = r->buf[i][p];
        r->lp[i] = d * 0.58f + r->lp[i] * 0.42f;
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

static void write_wav(const char *path, float *L, float *R, int n) {
    float peak = 0.001f;
    for (int i = 0; i < n; i++) {
        if (!isfinite(L[i])) L[i] = 0;
        if (!isfinite(R[i])) R[i] = 0;
        float a = fabsf(L[i]), b = fabsf(R[i]);
        if (a > peak) peak = a;
        if (b > peak) peak = b;
    }
    float gain = 0.88f / peak;
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(1); }
    uint32_t data_bytes = (uint32_t)n * 4u, riff_size = 36u + data_bytes;
    uint16_t fmt = 1, ch = 2, align = 4, bits = 16;
    uint32_t sr = SR, br = SR * 4u, fmt_len = 16u;
    fwrite("RIFF", 1, 4, f); fwrite(&riff_size, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    fwrite(&fmt_len, 4, 1, f); fwrite(&fmt, 2, 1, f); fwrite(&ch, 2, 1, f);
    fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data_bytes, 4, 1, f);
    int16_t *pcm = (int16_t *)malloc((size_t)n * 2 * sizeof(int16_t));
    for (int i = 0; i < n; i++) {
        float env = 1.0f;
        if (i < SR / 30) env = (float)i / (float)(SR / 30);
        if (i > n - SR * 2) env = (float)(n - i) / (float)(SR * 2);
        if (env < 0.0f) env = 0.0f;
        pcm[i * 2] = (int16_t)(soft_clip(L[i] * gain * env) * 32000.0f);
        pcm[i * 2 + 1] = (int16_t)(soft_clip(R[i] * gain * env) * 32000.0f);
    }
    fwrite(pcm, sizeof(int16_t), (size_t)n * 2, f);
    free(pcm); fclose(f);
    printf("  [OK] %s (%.1fs)\n", path, (float)n / (float)SR);
}

/* --- Pluck Waveguide (Harp, Koto, Clavinet, Slap Bass) --- */
#define MAX_PLUCK 24
typedef struct {
    float buf[2400]; int len, pos, age; float prev, damp, pan; int active;
} PluckVoice;

static void pluck_go(PluckVoice *vs, float hz, float vel, float pan, float damp, float bright) {
    int pick = 0;
    for (int i = 0; i < MAX_PLUCK; i++) {
        if (!vs[i].active) { pick = i; break; }
        if (vs[i].age > vs[pick].age) pick = i;
    }
    PluckVoice *v = &vs[pick];
    int n = (int)((float)SR / hz);
    if (n < 16) n = 16;
    if (n > 2380) n = 2380;
    v->len = n; v->pos = 0; v->age = 0; v->prev = 0; v->damp = damp; v->pan = pan; v->active = 1;
    float lp = 0;
    for (int i = 0; i < n; i++) {
        lp = lp * (1.0f - bright) + rand_sym() * bright;
        float tri = sinf(PI * (float)i / (float)n);
        v->buf[i] = (lp * 0.6f + (tri - 0.5f) * 0.65f) * vel;
    }
}
static inline void pluck_mix(PluckVoice *vs, float *L, float *R, float g) {
    for (int i = 0; i < MAX_PLUCK; i++) {
        PluckVoice *v = &vs[i];
        if (!v->active) continue;
        float s = v->buf[v->pos];
        float nx = 0.5f * (s + v->prev) * v->damp;
        v->prev = s; v->buf[v->pos] = nx;
        if (++v->pos >= v->len) v->pos = 0;
        *L += s * (1.0f - v->pan) * g; *R += s * v->pan * g;
        if (++v->age > SR * 5) v->active = 0;
    }
}

/* --- FM Voice (DX7 EP, Felt Piano, Bells, Brass Stabs) --- */
#define MAX_FM 28
typedef struct {
    float hz, vel, pan, mrat, midx, dec, age, ph, mph; int active;
} FMVoice;

static void fm_go(FMVoice *vs, float hz, float vel, float pan, float mrat, float midx, float dec) {
    int pick = 0;
    for (int i = 0; i < MAX_FM; i++) {
        if (!vs[i].active) { pick = i; break; }
        if (vs[i].age > vs[pick].age) pick = i;
    }
    FMVoice *v = &vs[pick];
    v->hz = hz; v->vel = vel; v->pan = pan; v->mrat = mrat; v->midx = midx; v->dec = dec;
    v->age = 0; v->ph = 0; v->mph = 0; v->active = 1;
}
static inline void fm_mix(FMVoice *vs, float *L, float *R, float g) {
    for (int i = 0; i < MAX_FM; i++) {
        FMVoice *v = &vs[i];
        if (!v->active) continue;
        float t = v->age;
        float env = (t < 0.008f ? t / 0.008f : 1.0f) * expf(-t * v->dec);
        float me = expf(-t * (v->dec * 2.2f + 1.2f));
        float s = sinf(v->ph + sinf(v->mph) * v->midx * me) * env * v->vel;
        v->ph += 2.0f * PI * v->hz / (float)SR;
        v->mph += 2.0f * PI * v->hz * v->mrat / (float)SR;
        *L += s * (1.0f - v->pan) * g; *R += s * v->pan * g;
        v->age += 1.0f / (float)SR;
        if (env < 0.0007f && t > 0.05f) v->active = 0;
    }
}

/* ============================================================================
 * TRACK 17: CYBER-KOTO ACID ARP (126 BPM TB-303 Resonant SVF + Koto)
 * ============================================================================ */
static void render_track17(const char *path) {
    const float bpm = 126.0f; const int bars = 36;
    const float step_s = 60.0f / bpm / 4.0f;
    const int N = (int)((float)bars * 16.0f * step_s * SR) + SR * 2;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    PluckVoice koto[MAX_PLUCK] = {0};
    SVF acid_f = {0};
    ReverbCh rL, rR; reverb_init(&rL, 0, 0.82f); reverb_init(&rR, 29, 0.82f);

    const float acid_seq[16] = {38, 38, 50, 38, 45, 38, 41, 43, 38, 50, 38, 46, 45, 38, 41, 50};
    const float koto_seq[16] = {62, 0, 69, 0, 70, 69, 65, 0, 62, 0, 74, 0, 70, 69, 64, 0};
    float saw_ph = 0, acid_hz = 73.4f, acid_env = 0, kick_t = -1, hat_t = -1, sn_t = -1;
    int last_st = -1;

    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)SR;
        int st = (int)(t / step_s); int bar = st / 16, bs = st % 16;
        if (st > last_st && bar < bars) {
            last_st = st;
            acid_hz = midi_hz(acid_seq[bs] + ((bar / 4) % 2 == 1 ? 5 : 0));
            acid_env = (bs % 4 == 0 || bs == 11) ? 1.0f : 0.62f;
            if (bar >= 4 && koto_seq[bs] > 0)
                pluck_go(koto, midi_hz(koto_seq[bs]), 0.58f, 0.25f + 0.5f * (bs % 2), 0.994f, 0.6f);
            if (bar >= 2 && bar < bars - 2) {
                if (bs % 4 == 0) kick_t = 0;
                if (bs == 4 || bs == 12) sn_t = 0;
                if (bs % 2 == 1) hat_t = 0;
            }
        }
        /* Squelchy resonant TB-303 acid line! */
        acid_env *= 0.9996f;
        saw_ph += acid_hz / (float)SR; if (saw_ph >= 1.0f) saw_ph -= 1.0f;
        float cut = 220.0f + 2800.0f * acid_env * (0.6f + 0.4f * sinf(t * 0.45f));
        float acid = soft_clip(svf_lp(&acid_f, (saw_ph * 2.0f - 1.0f) * 0.6f, cut, 3.8f) * 1.6f) * 0.48f;

        float dL = acid, dR = acid;
        pluck_mix(koto, &dL, &dR, 0.85f);
        if (kick_t >= 0) {
            float s = sinf(2*PI*(48 + 130*expf(-kick_t*42))*kick_t) * expf(-kick_t*11) * 0.72f;
            dL += s; dR += s; kick_t += 1.0f/SR; if (kick_t > 0.35f) kick_t = -1;
        }
        if (sn_t >= 0) {
            float s = rand_sym() * expf(-sn_t*20) * 0.38f;
            dL += s; dR += s; sn_t += 1.0f/SR; if (sn_t > 0.2f) sn_t = -1;
        }
        if (hat_t >= 0) {
            float s = rand_sym() * expf(-hat_t*55) * 0.18f;
            dL += s*0.7f; dR += s*1.2f; hat_t += 1.0f/SR; if (hat_t > 0.08f) hat_t = -1;
        }
        L[i] = dL * 0.78f + reverb_tick(&rL, dL) * 0.24f;
        R[i] = dR * 0.78f + reverb_tick(&rR, dR) * 0.24f;
    }
    reverb_free(&rL); reverb_free(&rR);
    write_wav(path, L, R, N); free(L); free(R);
}

/* ============================================================================
 * TRACK 18: KYOTO RAIN & TAIKO THUNDER (O-Daiko Membrane + Shakuhachi Flute)
 * ============================================================================ */
static void render_track18(const char *path) {
    const float bpm = 86.0f; const int bars = 24;
    const float step_s = 60.0f / bpm / 4.0f;
    const int N = (int)((float)bars * 16.0f * step_s * SR) + SR * 3;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    ReverbCh rL, rR; reverb_init(&rL, 0, 0.89f); reverb_init(&rR, 37, 0.89f);
    SVF flute_f = {0};

    const float scale[8] = {62, 65, 67, 69, 72, 74, 77, 79};
    float taiko_t = -1, taiko_v = 0, rim_t = -1, fl_ph = 0, fl_hz = 293.66f, fl_env = 0, rain_lp = 0;
    int last_st = -1;
    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)SR;
        int st = (int)(t / step_s); int bar = st / 16, bs = st % 16;
        if (st > last_st && bar < bars) {
            last_st = st;
            /* Booming O-Daiko ritual pattern */
            if (bs == 0 || (bs == 6 && bar % 2 == 1) || (bs == 10 && bar >= 4) || (bs == 14 && bar % 4 == 3)) {
                taiko_t = 0; taiko_v = (bs == 0) ? 0.92f : 0.62f;
            }
            if (bar >= 2 && (bs == 4 || bs == 12 || bs == 15)) rim_t = 0;
            if (bar >= 2 && bar < bars - 2 && (bs == 0 || bs == 8 || bs == 12)) {
                fl_hz = midi_hz(scale[(bar * 3 + bs / 4) % 8]);
                fl_env = 0.42f;
            }
        }
        float dL = 0, dR = 0;
        if (taiko_t >= 0) {
            float f0 = 58.0f + 46.0f * expf(-taiko_t * 14.0f);
            float skin = (sinf(2*PI*f0*taiko_t) + 0.35f*sinf(2*PI*f0*1.59f*taiko_t) + rand_sym()*0.15f*expf(-taiko_t*40.0f))
                         * expf(-taiko_t * 4.2f) * taiko_v;
            dL += skin * 0.95f; dR += skin * 1.05f;
            taiko_t += 1.0f/SR; if (taiko_t > 1.2f) taiko_t = -1;
        }
        if (rim_t >= 0) {
            float w = sinf(2*PI*740.0f*rim_t) * expf(-rim_t * 60.0f) * 0.32f;
            dL += w * 1.2f; dR += w * 0.7f;
            rim_t += 1.0f/SR; if (rim_t > 0.08f) rim_t = -1;
        }
        /* Breathy bamboo shakuhachi */
        fl_env *= 0.999935f;
        float vib = 1.0f + 0.008f * sinf(2*PI*4.8f*t);
        fl_ph += 2*PI*fl_hz*vib / SR;
        float breath = svf_bp(&flute_f, rand_sym(), fl_hz * 1.8f, 3.0f) * 0.25f;
        float fl = (sinf(fl_ph) + 0.22f*sinf(fl_ph*2.0f) + breath) * fl_env;
        dL += fl * 0.55f; dR += fl * 0.45f;
        rain_lp = rain_lp * 0.80f + rand_sym() * 0.20f;
        float wL = reverb_tick(&rL, dL), wR = reverb_tick(&rR, dR);
        L[i] = dL * 0.58f + wL * 0.46f + rain_lp * 0.045f;
        R[i] = dR * 0.58f + wR * 0.46f + rain_lp * 0.042f;
    }
    reverb_free(&rL); reverb_free(&rR);
    write_wav(path, L, R, N); free(L); free(R);
}

/* ============================================================================
 * TRACK 19: 04:04 AM VAPORWAVE MALLSOFT (72 BPM Slowed DX7 Chorus Hall)
 * ============================================================================ */
static void render_track19(const char *path) {
    const float bpm = 72.0f; const int bars = 22;
    const float step_s = 60.0f / bpm / 4.0f;
    const int N = (int)((float)bars * 16.0f * step_s * SR) + SR * 3;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    FMVoice dx[MAX_FM] = {0};
    ReverbCh rL, rR; reverb_init(&rL, 0, 0.91f); reverb_init(&rR, 43, 0.91f);

    /* Dreamy slowed 80s Maj9 vaporwave chords: EbMaj9 -> Cm9 -> AbMaj9 -> Bb13 */
    const float ch[4][5] = {
        {51, 55, 58, 62, 65}, {48, 55, 58, 62, 63},
        {44, 51, 55, 58, 60}, {46, 53, 56, 60, 62},
    };
    float kick_t = -1, sn_t = -1, bass_ph = 0, bass_hz = 77.8f;
    int last_st = -1;
    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)SR;
        int st = (int)(t / step_s); int bar = st / 16, bs = st % 16;
        int ci = bar % 4;
        if (st > last_st && bar < bars) {
            last_st = st;
            if (bs == 0 || bs == 8) {
                /* Syrupy dual-detuned DX7 chorus trigger */
                for (int k = 0; k < 5; k++) {
                    float hz = midi_hz(ch[ci][k]);
                    fm_go(dx, hz * 0.997f, 0.20f, 0.25f, 14.0f, 0.7f, 0.72f);
                    fm_go(dx, hz * 1.003f, 0.20f, 0.75f, 14.0f, 0.7f, 0.72f);
                }
                bass_hz = midi_hz(ch[ci][0] - 12);
            }
            if (bar >= 2 && bar < bars - 2) {
                if (bs == 0 || bs == 10) kick_t = 0;
                if (bs == 4 || bs == 12) sn_t = 0;
            }
        }
        float dL = 0, dR = 0;
        fm_mix(dx, &dL, &dR, 0.85f);
        /* Tape wow & flutter bass */
        float wow = 1.0f + 0.004f * sinf(2*PI*0.7f*t);
        bass_ph += 2*PI*bass_hz*wow / SR;
        float b = sinf(bass_ph) * 0.28f;
        dL += b; dR += b;
        if (kick_t >= 0) { float s = sinf(2*PI*(42+90*expf(-kick_t*24))*kick_t)*expf(-kick_t*8)*0.55f; dL+=s; dR+=s; kick_t+=1.0f/SR; if(kick_t>0.4f)kick_t=-1; }
        if (sn_t >= 0) { float s = rand_sym()*expf(-sn_t*9)*0.32f; dL+=s; dR+=s; sn_t+=1.0f/SR; if(sn_t>0.35f)sn_t=-1; }
        float wL = reverb_tick(&rL, dL), wR = reverb_tick(&rR, dR);
        L[i] = dL * 0.44f + wL * 0.62f;
        R[i] = dR * 0.44f + wR * 0.62f;
    }
    reverb_free(&rL); reverb_free(&rR);
    write_wav(path, L, R, N); free(L); free(R);
}

/* ============================================================================
 * TRACK 20: STARLIGHT HARP & MUSIC BOX DUET (Stereo Harp Glissando Lullaby)
 * ============================================================================ */
static void render_track20(const char *path) {
    const int N = SR * 74;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    PluckVoice harp[MAX_PLUCK] = {0};
    FMVoice box[MAX_FM] = {0};
    ReverbCh rL, rR; reverb_init(&rL, 0, 0.88f); reverb_init(&rR, 39, 0.88f);

    const float scale[12] = {55, 57, 60, 62, 64, 67, 69, 72, 74, 76, 79, 84};
    int next_h = 0, h_idx = 0, next_b = SR * 2, b_idx = 0;
    for (int i = 0; i < N; i++) {
        if (i >= next_h && i < N - SR * 5) {
            int p = h_idx % 12;
            float pan = 0.15f + 0.70f * ((float)p / 11.0f);
            pluck_go(harp, midi_hz(scale[p]), 0.42f, pan, 0.9965f, 0.35f);
            h_idx++;
            next_h = i + (int)(SR * ((h_idx % 12 == 0) ? 0.65f : 0.14f));
        }
        if (i >= next_b && i < N - SR * 6) {
            float m = scale[5 + ((b_idx * 3) % 7)];
            fm_go(box, midi_hz(m + 12), 0.28f, 0.5f + 0.3f * sinf((float)b_idx), 3.0f, 0.8f, 1.4f);
            b_idx++;
            next_b = i + (int)(SR * 0.52f);
        }
        float dL = 0, dR = 0;
        pluck_mix(harp, &dL, &dR, 0.85f);
        fm_mix(box, &dL, &dR, 0.75f);
        L[i] = dL * 0.55f + reverb_tick(&rL, dL) * 0.50f;
        R[i] = dR * 0.55f + reverb_tick(&rR, dR) * 0.50f;
    }
    reverb_free(&rL); reverb_free(&rR);
    write_wav(path, L, R, N); free(L); free(R);
}

/* ============================================================================
 * TRACK 21: AKIHABARA PINBALL FUNK (Slap Bass + Clavinet + FM Brass, 114 BPM)
 * ============================================================================ */
static void render_track21(const char *path) {
    const float bpm = 114.0f; const int bars = 34;
    const float step_s = 60.0f / bpm / 4.0f;
    const int N = (int)((float)bars * 16.0f * step_s * SR) + SR * 2;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    PluckVoice funk[MAX_PLUCK] = {0};
    FMVoice brass[MAX_FM] = {0};
    ReverbCh rL, rR; reverb_init(&rL, 0, 0.78f); reverb_init(&rR, 23, 0.78f);

    const float slap[16] = {40, 0, 52, 0, 43, 45, 0, 47, 40, 0, 52, 50, 47, 0, 43, 45};
    const float clav[16] = {64, 67, 0, 71, 0, 67, 64, 0, 62, 64, 0, 67, 71, 0, 67, 0};
    float kick_t = -1, sn_t = -1, hat_t = -1;
    int last_st = -1;
    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)SR;
        int st = (int)(t / step_s); int bar = st / 16, bs = st % 16;
        if (st > last_st && bar < bars) {
            last_st = st;
            if (slap[bs] > 0) pluck_go(funk, midi_hz(slap[bs]), 0.78f, 0.5f, 0.990f, 0.85f);
            if (bar >= 2 && clav[bs] > 0) pluck_go(funk, midi_hz(clav[bs]), 0.45f, 0.3f + 0.4f*(bs%2), 0.992f, 0.78f);
            if (bar >= 6 && (bs == 0 || bs == 6 || bs == 14) && bar % 2 == 0) {
                fm_go(brass, midi_hz(64), 0.25f, 0.35f, 1.0f, 3.2f, 3.8f);
                fm_go(brass, midi_hz(67), 0.24f, 0.65f, 1.0f, 3.2f, 3.8f);
                fm_go(brass, midi_hz(71), 0.22f, 0.50f, 1.0f, 3.2f, 3.8f);
            }
            if (bar >= 2 && bar < bars - 2) {
                if (bs == 0 || bs == 7 || bs == 10) kick_t = 0;
                if (bs == 4 || bs == 12) sn_t = 0;
                hat_t = 0;
            }
        }
        float dL = 0, dR = 0;
        pluck_mix(funk, &dL, &dR, 0.9f);
        fm_mix(brass, &dL, &dR, 0.75f);
        if (kick_t >= 0) { float s = sinf(2*PI*(50+140*expf(-kick_t*45))*kick_t)*expf(-kick_t*11)*0.72f; dL+=s; dR+=s; kick_t+=1.0f/SR; if(kick_t>0.3f)kick_t=-1; }
        if (sn_t >= 0) { float s = rand_sym()*expf(-sn_t*20)*0.48f; dL+=s; dR+=s; sn_t+=1.0f/SR; if(sn_t>0.2f)sn_t=-1; }
        if (hat_t >= 0) { float s = rand_sym()*expf(-hat_t*65)*0.16f; dL+=s*0.8f; dR+=s*1.2f; hat_t+=1.0f/SR; if(hat_t>0.06f)hat_t=-1; }
        L[i] = dL * 0.80f + reverb_tick(&rL, dL) * 0.22f;
        R[i] = dR * 0.80f + reverb_tick(&rR, dR) * 0.22f;
    }
    reverb_free(&rL); reverb_free(&rR);
    write_wav(path, L, R, N); free(L); free(R);
}

/* ============================================================================
 * TRACK 22: SAPPORO BLIZZARD FELT PIANO (Warm Hammered Solo Felt Piano & Snow)
 * ============================================================================ */
static void render_track22(const char *path) {
    const float bpm = 68.0f; const int bars = 22;
    const float step_s = 60.0f / bpm / 2.0f;
    const int N = (int)((float)bars * 8.0f * step_s * SR) + SR * 4;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    FMVoice piano[MAX_FM] = {0};
    ReverbCh rL, rR; reverb_init(&rL, 0, 0.89f); reverb_init(&rR, 35, 0.89f);
    SVF wind_f = {0};

    /* Tender Nordic/Sapporo minor progression: Am9 -> Fmaj7 -> Cmaj7 -> G6 */
    const float arp[4][8] = {
        {45, 52, 57, 60, 64, 71, 64, 60},
        {41, 48, 53, 57, 60, 64, 60, 57},
        {48, 55, 60, 64, 67, 71, 67, 64},
        {43, 50, 55, 59, 64, 67, 62, 59},
    };
    int last_st = -1;
    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)SR;
        int st = (int)(t / step_s); int bar = st / 8, bs = st % 8;
        if (st > last_st && bar < bars) {
            last_st = st;
            int ci = bar % 4;
            float n = arp[ci][bs];
            /* Warm muted felt piano: low mod index + subtle stereo hammer position */
            fm_go(piano, midi_hz(n), (bs == 0 ? 0.52f : 0.34f), 0.25f + 0.5f * ((n - 40.0f) / 36.0f), 2.0f, 0.55f, 0.78f);
            if (bar >= 4 && (bs == 0 || bs == 5))
                fm_go(piano, midi_hz(n + 12), 0.26f, 0.6f, 2.0f, 0.45f, 0.92f);
        }
        float dL = 0, dR = 0;
        fm_mix(piano, &dL, &dR, 0.9f);
        float wcut = 280.0f + 190.0f * sinf(t * 0.25f);
        float snow = svf_bp(&wind_f, rand_sym(), wcut, 2.5f) * 0.045f;
        L[i] = dL * 0.55f + reverb_tick(&rL, dL) * 0.48f + snow;
        R[i] = dR * 0.55f + reverb_tick(&rR, dR) * 0.48f + snow * 0.9f;
    }
    reverb_free(&rL); reverb_free(&rR);
    write_wav(path, L, R, N); free(L); free(R);
}

/* ============================================================================
 * TRACK 23: THE KIWI BIRD'S TRAIN ACROSS WALES (Celtic Whistle + Bodhran + Rail!)
 * ============================================================================ */
static void render_track23(const char *path) {
    const float bpm = 108.0f; const int bars = 32;
    const float step_s = 60.0f / bpm / 4.0f;
    const int N = (int)((float)bars * 16.0f * step_s * SR) + SR * 2;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    PluckVoice gtr[MAX_PLUCK] = {0};
    ReverbCh rL, rR; reverb_init(&rL, 0, 0.83f); reverb_init(&rR, 27, 0.83f);

    /* Joyful D-major / B-minor Welsh-Celtic railway reel! */
    const float reelA[16] = {74, 76, 78, 81, 78, 76, 74, 71, 69, 71, 74, 76, 78, 76, 74, 0};
    const float reelB[16] = {81, 0, 78, 81, 83, 81, 78, 76, 74, 76, 78, 74, 71, 69, 74, 0};
    const float chords[4][3] = {{50, 57, 62}, {47, 54, 59}, {43, 50, 55}, {45, 52, 57}};
    float wh_ph = 0, wh_hz = 587.33f, wh_env = 0, bod_t = -1, bod_v = 0, clack_t = -1;
    int last_st = -1;
    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)SR;
        int st = (int)(t / step_s); int bar = st / 16, bs = st % 16;
        if (st > last_st && bar < bars) {
            last_st = st;
            int ci = bar % 4;
            if (bs == 0 || bs == 6 || bs == 12) {
                for (int k = 0; k < 3; k++) pluck_go(gtr, midi_hz(chords[ci][k]), 0.36f, 0.3f + 0.2f*k, 0.993f, 0.45f);
            }
            /* Authentic ga-tan go-ton Welsh coastal rail clack + bodhran frame drum! */
            if (bs == 0 || bs == 3 || bs == 8 || bs == 11) { bod_t = 0; bod_v = (bs % 8 == 0) ? 0.72f : 0.44f; }
            if (bs == 2 || bs == 10) clack_t = 0;
            const float *rl = (bar % 4 < 2) ? reelA : reelB;
            if (bar >= 2 && rl[bs] > 0) { wh_hz = midi_hz(rl[bs]); wh_env = 0.34f; }
        }
        float dL = 0, dR = 0;
        pluck_mix(gtr, &dL, &dR, 0.85f);
        wh_env *= 0.99988f;
        float vib = 1.0f + 0.007f * sinf(2*PI*6.2f*t);
        wh_ph += 2*PI*wh_hz*vib / SR;
        float wh = (sinf(wh_ph) + 0.24f*sinf(wh_ph*2.0f) + rand_sym()*0.06f) * wh_env;
        dL += wh * 0.55f; dR += wh * 0.45f;
        if (bod_t >= 0) {
            float b = sinf(2*PI*(78 + 50*expf(-bod_t*22))*bod_t) * expf(-bod_t*10) * bod_v;
            dL += b; dR += b; bod_t += 1.0f/SR; if (bod_t > 0.3f) bod_t = -1;
        }
        if (clack_t >= 0) {
            float cl = rand_sym() * expf(-clack_t*45) * 0.22f;
            dL += cl; dR += cl; clack_t += 1.0f/SR; if (clack_t > 0.09f) clack_t = -1;
        }
        L[i] = dL * 0.76f + reverb_tick(&rL, dL) * 0.28f;
        R[i] = dR * 0.76f + reverb_tick(&rR, dR) * 0.28f;
    }
    reverb_free(&rL); reverb_free(&rR);
    write_wav(path, L, R, N); free(L); free(R);
}

/* ============================================================================
 * TRACK 24: TSUKUYOMI'S LULLABY (Bowed Cello + Violin Duet & Suikinkutsu Finale)
 * ============================================================================ */
static void render_track24(const char *path) {
    const int N = SR * 96;
    float *L = (float *)calloc(N, sizeof(float)), *R = (float *)calloc(N, sizeof(float));
    FMVoice bells[MAX_FM] = {0};
    ReverbCh rL, rR; reverb_init(&rL, 0, 0.91f); reverb_init(&rR, 45, 0.91f);
    SVF cBody = {0}, vBody = {0};

    const float cello_n[8] = {45, 48, 43, 41, 45, 50, 48, 45};
    const float vio_n[16]  = {69, 72, 76, 74, 72, 71, 69, 67, 69, 72, 76, 79, 76, 74, 72, 69};
    float c_ph = 0, c_hz = 110.0f, v_ph = 0, v_hz = 440.0f;
    int next_bell = SR * 2;
    for (int i = 0; i < N; i++) {
        float t = (float)i / (float)SR;
        float ctgt = midi_hz(cello_n[((int)(t / 6.0f)) % 8]);
        float vtgt = midi_hz(vio_n[((int)(t / 3.0f)) % 16]);
        c_hz += (ctgt - c_hz) * 0.0012f;
        v_hz += (vtgt - v_hz) * 0.0018f;
        float cvib = 1.0f + 0.005f * sinf(2*PI*4.6f*t);
        float vvib = 1.0f + 0.006f * sinf(2*PI*5.4f*t);
        c_ph += c_hz * cvib / SR; if (c_ph >= 1.0f) c_ph -= 1.0f;
        v_ph += v_hz * vvib / SR; if (v_ph >= 1.0f) v_ph -= 1.0f;
        float cello = svf_bp(&cBody, (c_ph*2.0f - 1.0f)*0.6f + sinf(2*PI*c_ph)*0.4f, 260.0f, 1.4f) * 0.42f;
        float v_in = (t > 12.0f && t < 84.0f) ? 0.30f : 0.0f;
        float violin = svf_bp(&vBody, (v_ph*2.0f - 1.0f)*0.55f + sinf(2*PI*v_ph)*0.45f, 880.0f, 1.8f) * v_in;
        if (i >= next_bell && i < N - SR * 6) {
            float m = vio_n[(int)(rand01() * 16) % 16] + 12;
            fm_go(bells, midi_hz(m), 0.22f, 0.2f + rand01()*0.6f, 2.756f, 1.6f, 1.2f);
            next_bell = i + (int)(SR * (1.2f + rand01() * 2.0f));
        }
        float dL = cello * 0.65f + violin * 0.38f;
        float dR = cello * 0.38f + violin * 0.65f;
        fm_mix(bells, &dL, &dR, 0.85f);
        L[i] = dL * 0.48f + reverb_tick(&rL, dL) * 0.56f;
        R[i] = dR * 0.48f + reverb_tick(&rR, dR) * 0.56f;
    }
    reverb_free(&rL); reverb_free(&rR);
    write_wav(path, L, R, N); free(L); free(R);
}

int main(void) {
    printf("=== 404.8 FM VOLUME 3: MIDNIGHT STARLIGHT (Pure C99 DSP) ===\n");
    render_track17("17_cyber_koto_acid_arp.wav");
    render_track18("18_kyoto_rain_taiko_thunder.wav");
    render_track19("19_vaporwave_mallsoft_0404.wav");
    render_track20("20_starlight_harp_music_box.wav");
    render_track21("21_akihabara_pinball_funk.wav");
    render_track22("22_sapporo_blizzard_felt_piano.wav");
    render_track23("23_kiwi_bird_train_across_wales.wav");
    render_track24("24_tsukuyomi_starlight_lullaby.wav");
    printf("=== ALL 8 VOLUME 3 TRACKS RENDERED! (24-TRACK TRIPLE LP COMPLETE!) ===\n");
    return 0;
}
