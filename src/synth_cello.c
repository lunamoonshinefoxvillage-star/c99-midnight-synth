/*
 * Track 08: "Midnight Rain & Solo Cello (Sleep Lullaby)" — 2-minute finale in pure C99 DSP!
 * Expressive bowed cello model (saw-rich string + warm woody body formant filters + subtle bow
 * rosin noise + lyrical legato pitch-slides + slow expressive vibrato), cradled inside gentle
 * windowpane rain, distant music-box stars, and a huge lush stereo Schroeder hall reverb, meow.
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846

static uint32_t rng = 0xCE110404u;
static inline float rand01(void) { rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; return (float)(rng&0xFFFFFFu)/(float)0x1000000u; }
static inline float rand_sym(void) { return rand01()*2.0f - 1.0f; }
static inline float mhz(float m) { return 440.0f * powf(2.0f, (m - 69.0f)/12.0f); }

/* Big empty concert hall, just me, my hoodie, and cold tea! */
#define NC 4
#define NA 2
typedef struct {
    float *b[NC]; int len[NC], p[NC]; float lp[NC], fb[NC];
    float *ab[NA]; int al[NA], ap[NA];
} Rev;
static void rev_init(Rev *r, int off) {
    memset(r, 0, sizeof(*r));
    int cl[NC] = {1687, 1931, 2207, 2503};
    float fbs[NC] = {0.88f, 0.89f, 0.87f, 0.86f};
    for (int i=0;i<NC;i++){ r->len[i]=cl[i]+off; r->b[i]=calloc(r->len[i],sizeof(float)); r->fb[i]=fbs[i]; }
    int al[NA] = {241, 593};
    for (int i=0;i<NA;i++){ r->al[i]=al[i]+off/2; r->ab[i]=calloc(r->al[i],sizeof(float)); }
}
static inline float rev_tick(Rev *r, float x) {
    float out=0;
    for (int i=0;i<NC;i++){
        int p=r->p[i]; float d=r->b[i][p];
        r->lp[i]=d*0.52f+r->lp[i]*0.48f;
        r->b[i][p]=x+r->lp[i]*r->fb[i];
        if(++p>=r->len[i])p=0; r->p[i]=p; out+=d;
    }
    out*=0.25f;
    for (int i=0;i<NA;i++){
        int p=r->ap[i]; float d=r->ab[i][p]; float v=out+d*0.5f;
        r->ab[i][p]=v; out=d-v*0.5f; if(++p>=r->al[i])p=0; r->ap[i]=p;
    }
    return out;
}
static void rev_free(Rev *r) { for(int i=0;i<NC;i++)free(r->b[i]); for(int i=0;i<NA;i++)free(r->ab[i]); }

/* Little sparkles so nobody cries too hard at dawn! */
#define NSTAR 10
typedef struct { float hz, p1, p2, age, vel, pan; int act; } Star;
static void star_trig(Star *vs, float hz, float vel, float pan) {
    int pk=0; for(int i=0;i<NSTAR;i++){ if(!vs[i].act){pk=i;break;} if(vs[i].age>vs[pk].age)pk=i; }
    vs[pk] = (Star){hz,0,0,0,vel,pan,1};
}
static inline void star_mix(Star *vs, float *oL, float *oR) {
    float dt=1.0f/SR;
    for(int i=0;i<NSTAR;i++){
        Star *v=&vs[i]; if(!v->act)continue;
        float t=v->age, e=expf(-t*1.25f);
        v->p1+=2.0f*PI*v->hz*dt; v->p2+=2.0f*PI*(v->hz*3.0f)*dt;
        float s=(sinf(v->p1)*e + sinf(v->p2)*0.16f*expf(-t*6.0f))*v->vel*0.14f;
        *oL+=s*(1.0f-v->pan); *oR+=s*v->pan;
        v->age+=dt; if(t>3.8f)v->act=0;
    }
}

/* Listen here you little math monster, behave yourself! */
typedef struct { float lp1, lp2, hp; } CelloBody;

static void write_wav_hdr(FILE *f, uint32_t bytes) {
    uint32_t cs=36+bytes, sr=SR, br=SR*4, s1=16; uint16_t af=1,ch=2,bp=16,bl=4;
    fwrite("RIFF",1,4,f);fwrite(&cs,4,1,f);fwrite("WAVE",1,4,f);
    fwrite("fmt ",1,4,f);fwrite(&s1,4,1,f);fwrite(&af,2,1,f);fwrite(&ch,2,1,f);
    fwrite(&sr,4,1,f);fwrite(&br,4,1,f);fwrite(&bl,2,1,f);fwrite(&bp,2,1,f);
    fwrite("data",1,4,f);fwrite(&bytes,4,1,f);
}

int main(void) {
    const char *out = "08_midnight_rain_solo_cello.wav";
    const double total_sec = 120.0;
    const int total_samples = (int)(total_sec * SR);
    FILE *f = fopen(out, "wb"); if(!f){perror(out);return 1;}
    write_wav_hdr(f, (uint32_t)(total_samples*4));

    /* Okay, why am I genuinely getting misty-eyed over numbers right now?! */
    static const float melody[][2] = {
        {50, 4.5f}, {53, 3.5f}, {57, 5.0f}, {55, 3.0f}, {53, 4.0f}, {52, 4.5f}, {50, 5.5f},
        {50, 3.5f}, {57, 4.5f}, {60, 4.0f}, {58, 3.5f}, {57, 4.5f}, {55, 3.5f}, {53, 5.0f},
        {52, 3.5f}, {55, 4.0f}, {57, 5.5f}, {62, 5.0f}, {60, 3.5f}, {58, 4.0f}, {57, 6.0f},
        {55, 4.0f}, {53, 4.0f}, {52, 4.5f}, {50, 9.0f}, {0, 10.0f}
    };
    const int n_notes = (int)(sizeof(melody)/sizeof(melody[0]));
    /* Heavy cozy blanket energy for tired brains! */
    const float drones[4][2] = {{38,45},{34,46},{38,45},{33,40}};

    Rev rL, rR; rev_init(&rL, 0); rev_init(&rR, 41);
    Star stars[NSTAR]; memset(stars, 0, sizeof(stars));
    CelloBody body = {0,0,0};

    int n_idx = 0; double note_t0 = 4.0;
    float cur_hz = mhz(50), tgt_hz = mhz(50), c_ph = 0, c_ph2 = 0;
    float d_ph0 = 0, d_ph1 = 0, b0=0,b1=0,b2=0, rain_lp=0, rosin_lp=0;
    float masterL=0, masterR=0;
    const int scale[] = {62, 65, 67, 69, 72, 74, 77, 79};

    for (int i = 0; i < total_samples; i++) {
        double t = (double)i / SR;
        double dt = 1.0 / SR;

        /* Breathe in, breathe out, stop doomscrolling! */
        float env_c = 0.0f;
        if (t >= 4.0 && n_idx < n_notes) {
            float mnote = melody[n_idx][0], ndur = melody[n_idx][1];
            double nt = t - note_t0;
            if (nt >= ndur) {
                n_idx++; note_t0 = t; nt = 0;
                if (n_idx < n_notes && melody[n_idx][0] > 0) {
                    tgt_hz = mhz(melody[n_idx][0]);
                }
            } else if (mnote > 0) {
                tgt_hz = mhz(mnote);
                float att = nt < 0.65f ? (float)(nt / 0.65f) : 1.0f;
                float rel = (ndur - nt) < 0.85f ? (float)((ndur - nt) / 0.85f) : 1.0f;
                /* Soft enough to sneak past the night-train conductor's ears! */
                float swell = 0.82f + 0.18f * sinf((float)(PI * nt / ndur));
                env_c = att * rel * swell;
            }
        }

        /* Who let a bunch of floats have this much drama?! */
        cur_hz += (tgt_hz - cur_hz) * 0.0011f;
        float vib = 1.0f + 0.0052f * sinf((float)(2.0 * PI * 4.9 * t));
        float freq = cur_hz * vib;
        c_ph += 2.0f * (float)PI * freq * (float)dt;
        c_ph2 += 2.0f * (float)PI * (freq * 2.0f) * (float)dt;

        /* Half melancholy, half stubbornly refusing to go to bed! */
        float saw = (float)(fmod(c_ph/(2.0*PI), 1.0)*2.0 - 1.0);
        float tri = sinf(c_ph)*0.65f + sinf(c_ph2)*0.22f + sinf(c_ph*3.0f)*0.12f;
        rosin_lp = rosin_lp * 0.90f + rand_sym() * 0.10f;
        float raw_c = (saw * 0.48f + tri * 0.52f + rosin_lp * 0.09f) * env_c;
        /* Warming this up like hands on a vending-machine cocoa can! */
        body.lp1 += (raw_c - body.lp1) * 0.085f;
        body.lp2 += (body.lp1 - body.lp2) * 0.072f;
        float cello = body.lp2 * 0.72f;

        /* Goodnight, crazy village. Even you, night-owl! */
        int di = ((int)(t / 15.0)) % 4;
        d_ph0 += 2.0f * (float)PI * mhz(drones[di][0]) * (float)dt;
        d_ph1 += 2.0f * (float)PI * mhz(drones[di][1]) * (float)dt;
        float dr_env = 0.85f + 0.15f * sinf((float)(2.0 * PI * 0.09 * t));
        float drone = (sinf(d_ph0) * 0.16f + sinf(d_ph1) * 0.09f) * dr_env;

        /* One more tiny wink from the ceiling! */
        if (i % (SR * 3) == 100 && t > 8.0 && t < 108.0 && rand01() < 0.72f) {
            star_trig(stars, mhz((float)scale[(int)(rand01()*8)]), 0.45f + rand01()*0.3f, 0.2f + rand01()*0.6f);
        }
        float stL = 0, stR = 0;
        star_mix(stars, &stL, &stR);

        /* Ugh, rain always makes me want fried chicken and a nap! */
        float w = rand_sym();
        b0=0.997f*b0+w*0.029f; b1=0.985f*b1+w*0.032f; b2=0.950f*b2+w*0.048f;
        float pink = (b0+b1+b2+w*0.015f)*0.32f;
        rain_lp = rain_lp*0.91f + pink*0.09f;

        float dryL = cello * 0.82f + drone + stL;
        float dryR = cello * 0.90f + drone + stR;
        float wetL = rev_tick(&rL, dryL * 0.72f + dryR * 0.28f);
        float wetR = rev_tick(&rR, dryR * 0.72f + dryL * 0.28f);

        float oL = dryL + wetL * 0.78f + rain_lp * 0.20f;
        float oR = dryR + wetR * 0.78f + (pink*0.4f + rain_lp*0.6f) * 0.20f;
        masterL = masterL * 0.12f + oL * 0.88f;
        masterR = masterR * 0.12f + oR * 0.88f;

        float fade = 1.0f;
        if (t < 3.0) fade = (float)(t / 3.0);
        if (total_sec - t < 6.0) fade = (float)((total_sec - t) / 6.0);
        if (fade < 0) fade = 0;

        int16_t sL = (int16_t)(tanhf(masterL * 0.92f) * fade * 28500.0f);
        int16_t sR = (int16_t)(tanhf(masterR * 0.92f) * fade * 28500.0f);
        fwrite(&sL, 2, 1, f); fwrite(&sR, 2, 1, f);
    }
    rev_free(&rL); rev_free(&rR);
    fclose(f);
    printf("Rendered Solo Cello lullaby %s (%.1fs)\n", out, total_sec);
    return 0;
}
