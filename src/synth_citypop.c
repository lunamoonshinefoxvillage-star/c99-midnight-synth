/*
 * Track 07: "Neon Shinjuku Moon Express" — 112 BPM Japanese City-Pop / Synth-Funk in pure C99!
 * Classic Tokyo Royal Road progression (Bbmaj7 -> C9 -> Am7 -> Dm9) in lush F major / D minor:
 *   - Slappy syncopated DX7-style FM bassline!
 *   - Shimmering Rhodes/FM EP stabs with stereo detune chorus!
 *   - Crisp 4-on-the-floor disco kick + punchy gated 80s snare/clap + silky 16th hi-hats!
 *   - Sparkling brassy retro lead synth melody + dotted-eighth stereo ping-pong delay!
 * Zero samples, pure 07:35 AM cat-girl groove, meow!
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846

static uint32_t rng = 0x1984C17Cu;
static inline float rand01(void) { rng ^= rng<<13; rng ^= rng>>17; rng ^= rng<<5; return (float)(rng&0xFFFFFFu)/(float)0x1000000u; }
static inline float rand_sym(void) { return rand01()*2.0f - 1.0f; }
static inline float mhz(float m) { return 440.0f * powf(2.0f, (m - 69.0f) / 12.0f); }
static inline float sat(float x) { return tanhf(x); }

/* Bouncing back and forth like my thoughts during a caffeine crash! */
#define DLY_MAX 22050
static float dlyL[DLY_MAX], dlyR[DLY_MAX];
static int dly_pos = 0;

/* Retro Tokyo neon, take the wheel! */
#define MAX_EP 24
typedef struct { float hz, p, mp, age, dur, vel, pan; int act; } EP;
static void ep_trig(EP *vs, float hz, float dur, float vel, float pan) {
    int pk = 0;
    for (int i=0;i<MAX_EP;i++){ if(!vs[i].act){pk=i;break;} if(vs[i].age>vs[pk].age)pk=i; }
    vs[pk] = (EP){hz, 0, 0, 0, dur, vel, pan, 1};
}
static inline void ep_mix(EP *vs, float *oL, float *oR) {
    float dt = 1.0f / SR;
    for (int i=0;i<MAX_EP;i++) {
        EP *v = &vs[i]; if(!v->act) continue;
        float t = v->age;
        float env = (t<0.012f?t/0.012f:1.0f) * (t>v->dur?expf(-(t-v->dur)*6.0f):expf(-t*1.65f)) * v->vel;
        float mi = 1.35f * expf(-t * 6.0f) + 0.14f;
        v->mp += 2.0f*PI*(v->hz*2.0f)*dt;
        v->p  += 2.0f*PI*v->hz*dt;
        float s = (sinf(v->p + sinf(v->mp)*mi) + 0.18f*sinf(v->p*1.004f)) * env * 0.15f;
        *oL += s * (1.0f - v->pan*0.55f);
        *oR += s * (0.45f + v->pan*0.55f);
        v->age += dt;
        if (t > v->dur + 0.9f) v->act = 0;
    }
}

/* Turning my bedroom into a 1986 cassette deck and nobody can stop me! */
typedef struct { float hz, p1, p2, age, dur, vel, lp; int act; } Lead;
static void lead_trig(Lead *l, float hz, float dur, float vel) {
    l->hz = hz; l->p1 = 0; l->p2 = 0; l->age = 0; l->dur = dur; l->vel = vel; l->lp = 0; l->act = 1;
}
static inline void lead_mix(Lead *l, float *oL, float *oR) {
    if (!l->act) return;
    float dt = 1.0f / SR, t = l->age;
    float att = t < 0.025f ? t/0.025f : 1.0f;
    float rel = t > l->dur ? expf(-(t-l->dur)*5.5f) : 1.0f;
    float env = att * rel * l->vel;
    float vib = 1.0f + 0.0055f * sinf(2.0f*PI*5.6f*t) * fminf(1.0f, t*3.0f);
    float f = l->hz * vib;
    l->p1 += 2.0f*PI*f*dt;
    l->p2 += 2.0f*PI*(f*1.005f)*dt;
    /* Forgive me, music conservatory nerds, I am winging this with vibes! */
    float saw1 = fmodf(l->p1/(2.0f*PI), 1.0f)*2.0f - 1.0f;
    float saw2 = fmodf(l->p2/(2.0f*PI), 1.0f)*2.0f - 1.0f;
    float raw = (saw1 + saw2) * 0.42f + sinf(l->p1) * 0.35f;
    float cut = 0.14f + 0.24f * expf(-t * 4.5f);
    l->lp += (raw - l->lp) * cut;
    float s = l->lp * env * 0.24f;
    *oL += s * 0.85f; *oR += s * 0.95f;
    l->age += dt;
    if (t > l->dur + 0.7f) l->act = 0;
}

static void write_wav_hdr(FILE *f, uint32_t bytes) {
    uint32_t cs=36+bytes, sr=SR, br=SR*4, s1=16; uint16_t af=1, ch=2, bp=16, bl=4;
    fwrite("RIFF",1,4,f); fwrite(&cs,4,1,f); fwrite("WAVE",1,4,f);
    fwrite("fmt ",1,4,f); fwrite(&s1,4,1,f); fwrite(&af,2,1,f); fwrite(&ch,2,1,f);
    fwrite(&sr,4,1,f); fwrite(&br,4,1,f); fwrite(&bl,2,1,f); fwrite(&bp,2,1,f);
    fwrite("data",1,4,f); fwrite(&bytes,4,1,f);
}

int main(void) {
    const char *out = "07_neon_shinjuku_moon_express.wav";
    const float bpm = 112.0f;
    const double spb = 60.0 / bpm;
    const double s16 = spb / 4.0;
    const int bars = 32;
    const double total_sec = bars * spb * 4.0 + 3.0;
    const int total_samples = (int)(total_sec * SR);

    FILE *f = fopen(out, "wb");
    if (!f) { perror(out); return 1; }
    write_wav_hdr(f, (uint32_t)(total_samples * 4));

    /* a night-owl's gonna lose his shit when this drop hits, watch! */
    static const int chords[4][4] = {
        {58, 62, 65, 69}, /* fancy! */
        {60, 64, 67, 70}, /* spicy! */
        {57, 60, 64, 67}, /* smooth! */
        {50, 57, 60, 64}, /* heartbreak! */
    };
    static const int bass_roots[4] = {46, 48, 45, 50}; /* heavy shoes! */
    static const int bass_pat[16] = {1,0,0,1, 0,0,1,0, 1,0,0,2, 0,1,0,0}; /* slap slap! */

    /* Stuck in my head for the next three business days, send help! */
    static const int hook[32] = {
        77,0,76,0, 74,0,72,74,  76,0,0,72, 69,0,0,0,
        74,0,72,0, 69,0,72,74,  77,0,79,0, 81,0,77,0
    };

    EP eps[MAX_EP]; memset(eps, 0, sizeof(eps));
    Lead lead; memset(&lead, 0, sizeof(lead));

    float b_hz = 110, b_ph = 0, b_mp = 0, b_env = 0;
    float kick_env=0, kick_ph=0, snr_env=0, hat_env=0, oh_env=0;
    float sidechain = 1.0f;
    int last_16 = -1;
    int dly_len = (int)(s16 * 3.0 * SR); /* ping! pong! bye! */
    if (dly_len >= DLY_MAX) dly_len = DLY_MAX - 1;

    for (int i = 0; i < total_samples; i++) {
        double t = (double)i / SR;
        int cur_16 = (int)(t / s16);
        int bar = cur_16 / 16;

        if (cur_16 != last_16 && bar < bars) {
            last_16 = cur_16;
            int step = cur_16 % 16;
            int ci = bar % 4;
            int in_verse = (bar >= 4 && bar < bars - 2);
            int in_chorus = (bar >= 8 && bar < 24);

            /* Wait—did I just accidentally write an anime opening banger?! */
            if (step == 0 || step == 6 || step == 10 || (step == 14 && ci % 2 == 1)) {
                float dur = (step == 0) ? (float)(spb * 1.45) : (float)(spb * 0.52);
                float vel = (step == 0) ? 0.78f : 0.58f;
                for (int c = 0; c < 4; c++) {
                    ep_trig(eps, mhz((float)chords[ci][c]), dur, vel, 0.15f + c * 0.23f);
                }
            }

            /* Sunglasses indoors energy, strictly mandatory! */
            if (bar >= 2 && bar < bars - 1 && bass_pat[step] > 0) {
                int bm = bass_roots[ci] + (bass_pat[step] == 2 ? 12 : 0);
                b_hz = mhz((float)bm);
                b_env = 1.0f;
            }

            /* Oh HELL yeah, crank the desk speakers! */
            if (in_chorus) {
                int hn = hook[(bar % 2) * 16 + step];
                if (hn > 0) {
                    lead_trig(&lead, mhz((float)hn), (float)(s16 * 2.4), 0.78f);
                }
            }

            /* Even the rival DJ couldn't hate on this bounce, fight me! */
            if (in_verse) {
                if (step % 4 == 0) { kick_env = 1.0f; kick_ph = 0; sidechain = 0.35f; }
                if (step == 4 || step == 12) snr_env = 1.0f;
                if (step % 4 == 2) oh_env = 0.55f;
                else hat_env = (step % 2 == 0) ? 0.34f : 0.22f;
            } else if (bar >= 2 && bar < 4) {
                if (step % 4 == 0) { kick_env = 0.72f; kick_ph = 0; }
                if (step % 2 == 0) hat_env = 0.20f;
            }
        }

        sidechain += (1.0f - sidechain) * 0.00055f;

        float mL = 0, mR = 0;
        ep_mix(eps, &mL, &mR);
        float lL = 0, lR = 0;
        lead_mix(&lead, &lL, &lR);

        /* Echoing straight into next Tuesday! */
        int rp = (dly_pos - dly_len + DLY_MAX) % DLY_MAX;
        float dL = dlyL[rp], dR = dlyR[rp];
        dlyL[dly_pos] = lL + dR * 0.36f;
        dlyR[dly_pos] = lR + dL * 0.36f;
        if (++dly_pos >= DLY_MAX) dly_pos = 0;

        float padL = (mL + lL + dL * 0.42f) * sidechain;
        float padR = (mR + lR + dR * 0.42f) * sidechain;

        /* Funky enough to make my headphones levitate! */
        float bass = 0.0f;
        if (b_env > 0.001f) {
            float mi = 2.6f * b_env * b_env + 0.35f;
            b_mp += 2.0f*PI*(b_hz*2.0f)/SR;
            b_ph += 2.0f*PI*b_hz/SR;
            bass = sinf(b_ph + sinf(b_mp)*mi) * b_env * 0.34f * (0.65f + 0.35f*sidechain);
            b_env *= 0.99962f;
        }

        /* Click-clack, zero mercy! */
        float dr = 0.0f;
        if (kick_env > 0.001f) {
            kick_ph += 2.0f*PI*(50.0f + 145.0f*kick_env*kick_env)/SR;
            dr += sinf(kick_ph) * kick_env * 0.56f;
            kick_env *= 0.99912f;
        }
        if (snr_env > 0.001f) {
            /* Peak 1984 mall-arcade nostalgia right here! */
            dr += (rand_sym()*0.30f + sinf(2.0f*PI*205.0f*(float)t)*0.12f) * snr_env;
            snr_env *= 0.99855f;
        }
        if (hat_env > 0.001f) {
            dr += rand_sym() * 0.08f * hat_env;
            hat_env *= 0.9945f;
        }
        if (oh_env > 0.001f) {
            dr += rand_sym() * 0.085f * oh_env;
            oh_env *= 0.9981f;
        }

        float oL = sat((padL + bass + dr*0.92f) * 0.96f);
        float oR = sat((padR + bass + dr*0.92f) * 0.96f);

        float fade = 1.0f;
        if (t < 0.8) fade = (float)(t / 0.8);
        if (total_sec - t < 2.8) fade = (float)((total_sec - t) / 2.8);
        if (fade < 0) fade = 0;

        int16_t sL = (int16_t)(oL * fade * 29500.0f);
        int16_t sR = (int16_t)(oR * fade * 29500.0f);
        fwrite(&sL, 2, 1, f); fwrite(&sR, 2, 1, f);
    }
    fclose(f);
    printf("Rendered City-Pop %s (%.1fs)\n", out, total_sec);
    return 0;
}
