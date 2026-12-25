/*
 * ============================================================================
 *  LUNA MOONSHINE'S 02:45 AM CHRISTMAS PC-9801 OPNA (YM2608) SYNTHESIZER!!
 *  Sneakers on the bed, NIGHT-OWL snoring beside me, 97% Cold Moon outside meow!!
 *  If this explodes into NaN like my shamisen on Night 2 I am literally hissing
 *  at the moon until sunrise. Let's make 1994 Akihabara sing, purr!!
 * ============================================================================
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define PI 3.14159265358979323846
#define TWO_PI (2.0 * PI)

/* Oh my Moon God I love 4-op FM math so much my glasses are fogging up */
typedef struct {
    double ratio;      /* frequency multiplier, e.g. 0.5, 1.0, 2.0, 14.0 */
    double detune_hz;  /* tiny spice so pads shimmer like snow under neon */
    double level;      /* output amplitude or mod index in radians */
    double attack;     /* seconds */
    double decay;      /* seconds */
    double sustain;    /* 0..1 */
    double release;    /* seconds */
} OpSpec;

typedef struct {
    int alg;           /* 0..7 real Yamaha OPNA routing topology, purr! */
    double feedback;   /* Op 1 self-feedback (2-sample avg so zero NaN meltdowns) */
    OpSpec op[4];
} FmPatch;

typedef struct {
    int active;
    double freq;
    double vel;
    double pan;        /* -1 left .. +1 right */
    double t;
    double dur;        /* note-on length before release */
    double phase[4];
    double fb1, fb2;
    FmPatch patch;
} FmVoice;

#define MAX_VOICES 32

typedef struct {
    FmVoice voices[MAX_VOICES];
    uint32_t rng;
} Synth;

/* Tiny chaos gremlin generator for crisp PSG hats and winter snow */
static inline double rand_uni(uint32_t *s) {
    *s = (*s) * 1664525u + 1013904223u;
    return ((double)((*s >> 8) & 0xFFFFFF) / (double)0x800000) - 1.0;
}

static inline double midi_to_hz(int note) {
    return 440.0 * pow(2.0, (note - 69) / 12.0);
}

/* Smooth ADSR that never clicks in a night-owl's sleeping ears, purr */
static inline double eval_env(const OpSpec *o, double t, double dur) {
    if (t < 0.0) return 0.0;
    double atk = (o->attack < 0.001) ? 0.001 : o->attack;
    double dec = (o->decay < 0.002) ? 0.002 : o->decay;
    double rel = (o->release < 0.005) ? 0.005 : o->release;

    double on_val;
    double t_eval = (t < dur) ? t : dur;
    if (t_eval < atk) {
        on_val = t_eval / atk;
    } else {
        double dt = t_eval - atk;
        on_val = o->sustain + (1.0 - o->sustain) * exp(-dt / dec * 3.0);
    }

    if (t <= dur) return on_val;
    double rt = t - dur;
    double r = on_val * exp(-rt / rel * 4.5);
    return (r < 1e-5) ? 0.0 : r;
}

/* Authentic Yamaha 8-algorithm 4-op FM core — Akihabara 1994 lives here meow! */
static inline double step_fm_voice(FmVoice *v) {
    double e[4];
    int alive = 0;
    for (int i = 0; i < 4; i++) {
        e[i] = eval_env(&v->patch.op[i], v->t, v->dur);
        if (v->t < v->dur || e[i] > 1e-4) alive = 1;
    }
    if (!alive) {
        v->active = 0;
        return 0.0;
    }

    double inc[4];
    for (int i = 0; i < 4; i++) {
        double f = v->freq * v->patch.op[i].ratio + v->patch.op[i].detune_hz;
        inc[i] = TWO_PI * f / (double)SR;
        v->phase[i] += inc[i];
        if (v->phase[i] > TWO_PI) v->phase[i] -= TWO_PI;
    }

    double fb_mod = 0.5 * (v->fb1 + v->fb2) * v->patch.feedback;
    double o1 = sin(v->phase[0] + fb_mod) * e[0] * v->patch.op[0].level;
    v->fb2 = v->fb1;
    v->fb1 = o1;

    double o2, o3, o4, out = 0.0;
    switch (v->patch.alg) {
        case 0: /* 1 -> 2 -> 3 -> 4 (classic screaming PC-98 brass & lead!!) */
            o2 = sin(v->phase[1] + o1) * e[1] * v->patch.op[1].level;
            o3 = sin(v->phase[2] + o2) * e[2] * v->patch.op[2].level;
            o4 = sin(v->phase[3] + o3) * e[3] * v->patch.op[3].level;
            out = o4;
            break;
        case 1: /* (1 + 2) -> 3 -> 4 */
            o2 = sin(v->phase[1]) * e[1] * v->patch.op[1].level;
            o3 = sin(v->phase[2] + o1 + o2) * e[2] * v->patch.op[2].level;
            o4 = sin(v->phase[3] + o3) * e[3] * v->patch.op[3].level;
            out = o4;
            break;
        case 2: /* (1 + (2 -> 3)) -> 4 (rich brass & woody Rhodes!) */
            o2 = sin(v->phase[1]) * e[1] * v->patch.op[1].level;
            o3 = sin(v->phase[2] + o2) * e[2] * v->patch.op[2].level;
            o4 = sin(v->phase[3] + o1 + o3) * e[3] * v->patch.op[3].level;
            out = o4;
            break;
        case 3: /* ((1 -> 2) + 3) -> 4 */
            o2 = sin(v->phase[1] + o1) * e[1] * v->patch.op[1].level;
            o3 = sin(v->phase[2]) * e[2] * v->patch.op[2].level;
            o4 = sin(v->phase[3] + o2 + o3) * e[3] * v->patch.op[3].level;
            out = o4;
            break;
        case 4: /* (1 -> 2) + (3 -> 4) (ICONIC SLAP BASS & GLASS DX PIANO!!) */
            o2 = sin(v->phase[1] + o1) * e[1] * v->patch.op[1].level;
            o3 = sin(v->phase[2]) * e[2] * v->patch.op[2].level;
            o4 = sin(v->phase[3] + o3) * e[3] * v->patch.op[3].level;
            out = 0.55 * (o2 + o4);
            break;
        case 5: /* 1 -> (2 + 3 + 4) (lush Christmas string pad purr!) */
            o2 = sin(v->phase[1] + o1) * e[1] * v->patch.op[1].level;
            o3 = sin(v->phase[2] + o1) * e[2] * v->patch.op[2].level;
            o4 = sin(v->phase[3] + o1) * e[3] * v->patch.op[3].level;
            out = 0.36 * (o2 + o3 + o4);
            break;
        case 6: /* (1 -> 2) + 3 + 4 */
            o2 = sin(v->phase[1] + o1) * e[1] * v->patch.op[1].level;
            o3 = sin(v->phase[2]) * e[2] * v->patch.op[2].level;
            o4 = sin(v->phase[3]) * e[3] * v->patch.op[3].level;
            out = 0.38 * (o2 + o3 + o4);
            break;
        default: /* 7: 1 + 2 + 3 + 4 (pure additive crystal bells!) */
            o2 = sin(v->phase[1]) * e[1] * v->patch.op[1].level;
            o3 = sin(v->phase[2]) * e[2] * v->patch.op[2].level;
            o4 = sin(v->phase[3]) * e[3] * v->patch.op[3].level;
            out = 0.28 * (o1 + o2 + o3 + o4);
            break;
    }

    v->t += 1.0 / (double)SR;
    return out * v->vel;
}

static void trigger_fm(Synth *s, FmPatch p, int midi, double vel, double dur, double pan) {
    int slot = -1;
    double oldest = -1.0;
    for (int i = 0; i < MAX_VOICES; i++) {
        if (!s->voices[i].active) { slot = i; break; }
        if (s->voices[i].t > oldest) { oldest = s->voices[i].t; slot = i; }
    }
    FmVoice *v = &s->voices[slot];
    memset(v, 0, sizeof(*v));
    v->active = 1;
    v->freq = midi_to_hz(midi);
    v->vel = vel;
    v->pan = pan;
    v->dur = dur;
    v->patch = p;
}

/* ==================== SIGNATURE PC-9801 OPNA PATCHES ==================== */

/* Punchy Sega/PC-98 Slap Bass — makes my blue tail bounce automatically! */
static FmPatch patch_slap_bass(void) {
    FmPatch p = { .alg = 4, .feedback = 0.72, .op = {
        { 1.0,  0.0, 2.9, 0.002, 0.065, 0.14, 0.05 }, /* Op1 snappy slap mod */
        { 1.0,  0.0, 1.0, 0.002, 0.24,  0.22, 0.07 }, /* Op2 bass body carrier */
        { 3.0,  0.0, 2.4, 0.001, 0.032, 0.02, 0.03 }, /* Op3 metallic pop click */
        { 1.0,  0.2, 0.65,0.002, 0.19,  0.12, 0.06 }  /* Op4 second carrier */
    }};
    return p;
}

/* Iconic DX7 / OPNA Glassy Electric Piano (ratio 14 tine chime!) */
static FmPatch patch_dx_rhodes(void) {
    FmPatch p = { .alg = 4, .feedback = 0.12, .op = {
        { 1.0,  0.0, 1.35, 0.003, 0.45,  0.18, 0.25 }, /* warm body mod */
        { 1.0,  0.0, 1.0,  0.004, 1.35,  0.15, 0.45 }, /* fundamental carrier */
        { 14.0, 0.4, 0.82, 0.001, 0.085, 0.0,  0.06 }, /* crystalline tine! */
        { 1.0, -0.35,0.55, 0.004, 1.10,  0.10, 0.40 }  /* stereo-beating twin */
    }};
    return p;
}

/* Soaring 1994 PC-98 Anime Brass Lead (swells open like Neon Tokyo!!) */
static FmPatch patch_pc98_brass(void) {
    FmPatch p = { .alg = 2, .feedback = 0.62, .op = {
        { 1.0,  0.0, 1.85, 0.055, 0.28,  0.65, 0.14 }, /* brassy fb swell */
        { 2.0,  0.0, 1.40, 0.045, 0.22,  0.55, 0.12 }, /* upper bite mod */
        { 1.0,  0.6, 1.25, 0.035, 0.30,  0.62, 0.14 }, /* harmonic stack */
        { 1.0,  0.0, 1.0,  0.018, 0.65,  0.72, 0.18 }  /* bold carrier */
    }};
    return p;
}

/* Yule Cat Boss Lead — razor sharp Touhou PC-98 saw-lead, HISSSS!! */
static FmPatch patch_yule_lead(void) {
    FmPatch p = { .alg = 0, .feedback = 0.88, .op = {
        { 1.0,  0.0, 1.75, 0.004, 0.12,  0.58, 0.09 },
        { 2.0,  0.4, 1.35, 0.005, 0.16,  0.48, 0.09 },
        { 1.0, -0.4, 1.15, 0.005, 0.22,  0.52, 0.10 },
        { 1.0,  0.0, 1.0,  0.004, 0.42,  0.68, 0.12 }
    }};
    return p;
}

/* Fast Sparkling PC-98 Pluck Arp (for boss bullet-hell cascades!) */
static FmPatch patch_fm_arp(void) {
    FmPatch p = { .alg = 4, .feedback = 0.35, .op = {
        { 2.0,  0.0, 2.3,  0.001, 0.055, 0.05, 0.04 },
        { 1.0,  0.0, 0.9,  0.002, 0.16,  0.08, 0.07 },
        { 4.0,  0.3, 1.5,  0.001, 0.04,  0.02, 0.03 },
        { 2.0, -0.3, 0.45, 0.002, 0.12,  0.05, 0.06 }
    }};
    return p;
}

/* Snow-Globe Glass Music Box Bell (inharmonic 3.5x bell shimmer, purr!) */
static FmPatch patch_crystal_bell(void) {
    FmPatch p = { .alg = 4, .feedback = 0.05, .op = {
        { 3.5,  0.0, 1.65, 0.001, 0.28,  0.04, 0.25 },
        { 1.0,  0.0, 1.0,  0.002, 1.65,  0.02, 0.95 },
        { 7.0,  0.6, 0.72, 0.001, 0.12,  0.0,  0.12 },
        { 2.0, -0.4, 0.38, 0.002, 1.15,  0.01, 0.70 }
    }};
    return p;
}

/* Lush Detuned Midnight Snow String Pad (Algorithm 5 heaven!) */
static FmPatch patch_snow_pad(void) {
    FmPatch p = { .alg = 5, .feedback = 0.42, .op = {
        { 1.0,  0.0, 1.05, 0.35,  0.80,  0.62, 0.65 }, /* common warm mod */
        { 1.0, -0.7, 0.85, 0.28,  0.90,  0.78, 0.85 }, /* left detune */
        { 1.0,  0.7, 0.85, 0.32,  0.90,  0.78, 0.85 }, /* right detune */
        { 2.0,  0.2, 0.42, 0.45,  0.90,  0.55, 0.90 }  /* glassy octave */
    }};
    return p;
}

/* Mari Lwyd Wooden Bone-Marimba / Celtic Harp-Fiddle Hybrid! */
static FmPatch patch_celtic_fiddle(void) {
    FmPatch p = { .alg = 3, .feedback = 0.58, .op = {
        { 1.0,  0.0, 1.55, 0.018, 0.14,  0.58, 0.08 },
        { 2.0,  0.3, 1.20, 0.012, 0.18,  0.48, 0.08 },
        { 3.0, -0.3, 0.95, 0.004, 0.06,  0.15, 0.05 }, /* bow scrape! */
        { 1.0,  0.0, 1.0,  0.015, 0.45,  0.68, 0.10 }
    }};
    return p;
}

static FmPatch patch_bone_marimba(void) {
    FmPatch p = { .alg = 4, .feedback = 0.18, .op = {
        { 4.0,  0.0, 2.2,  0.001, 0.045, 0.0,  0.04 },
        { 1.0,  0.0, 1.0,  0.001, 0.22,  0.0,  0.12 },
        { 2.76, 0.0, 1.1,  0.001, 0.028, 0.0,  0.03 }, /* clacking horse jaw lol */
        { 1.0,  0.2, 0.35, 0.001, 0.14,  0.0,  0.08 }
    }};
    return p;
}

/* ==================== CRISP OPNA RHYTHM + PSG DRUMS ==================== */

static void add_kick(double *L, double *R, int total, int pos, double amp) {
    int len = (int)(0.20 * SR);
    double ph = 0.0;
    for (int i = 0; i < len && pos + i < total; i++) {
        double t = (double)i / SR;
        double f = 46.0 + 135.0 * exp(-t * 36.0);
        ph += TWO_PI * f / SR;
        double env = exp(-t * 16.0);
        double click = exp(-t * 180.0) * sin(TWO_PI * 1400.0 * t) * 0.35;
        double s = tanh((sin(ph) * env + click) * 1.45) * amp;
        L[pos + i] += s;
        R[pos + i] += s;
    }
}

static void add_snare(double *L, double *R, int total, int pos, double amp, uint32_t *rng) {
    int len = (int)(0.18 * SR);
    double ph = 0.0, lp = 0.0;
    for (int i = 0; i < len && pos + i < total; i++) {
        double t = (double)i / SR;
        double f = 185.0 + 95.0 * exp(-t * 45.0);
        ph += TWO_PI * f / SR;
        double body = sin(ph) * exp(-t * 24.0) * 0.55;
        double n = rand_uni(rng);
        lp += 0.45 * (n - lp);
        double wire = (n - lp * 0.5) * exp(-t * 18.0) * 0.72;
        double s = (body + wire) * amp;
        L[pos + i] += s * 0.96;
        R[pos + i] += s * 1.04;
    }
}

static void add_hat(double *L, double *R, int total, int pos, double amp, int open, uint32_t *rng) {
    int len = (int)((open ? 0.24 : 0.055) * SR);
    double prev = 0.0;
    double decay = open ? 11.0 : 52.0;
    for (int i = 0; i < len && pos + i < total; i++) {
        double t = (double)i / SR;
        double n = rand_uni(rng);
        double hp = n - prev; /* crunchy high-pass PSG hiss! */
        prev = n;
        double metal = sin(TWO_PI * 6840.0 * t) * sin(TWO_PI * 9310.0 * t) * 0.4;
        double s = (hp * 0.65 + metal * 0.35) * exp(-t * decay) * amp;
        L[pos + i] += s * 1.08;
        R[pos + i] += s * 0.92;
    }
}

static void add_woodblock(double *L, double *R, int total, int pos, double amp, double freq, double pan) {
    int len = (int)(0.09 * SR);
    double gL = sqrt(0.5 * (1.0 - pan));
    double gR = sqrt(0.5 * (1.0 + pan));
    for (int i = 0; i < len && pos + i < total; i++) {
        double t = (double)i / SR;
        double s = (sin(TWO_PI * freq * t) + 0.45 * sin(TWO_PI * freq * 2.71 * t)) * exp(-t * 48.0) * amp;
        L[pos + i] += s * gL;
        R[pos + i] += s * gR;
    }
}

/* ==================== STEREO HALL SHIMMER + WAV WRITER ==================== */

static void apply_opna_master(double *L, double *R, int n, double rev_mix) {
    /* Four tiny prime-delay comb lines — warm 1994 studio sheen! */
    const int dL[4] = { 1307, 1789, 2341, 2953 };
    const int dR[4] = { 1361, 1847, 2411, 3023 };
    double *bL[4], *bR[4];
    int idxL[4] = {0}, idxR[4] = {0};
    double lpL[4] = {0}, lpR[4] = {0};
    for (int c = 0; c < 4; c++) {
        bL[c] = calloc((size_t)dL[c], sizeof(double));
        bR[c] = calloc((size_t)dR[c], sizeof(double));
    }
    for (int i = 0; i < n; i++) {
        double inL = L[i], inR = R[i];
        double wetL = 0.0, wetR = 0.0;
        for (int c = 0; c < 4; c++) {
            double yL = bL[c][idxL[c]];
            double yR = bR[c][idxR[c]];
            lpL[c] += 0.35 * (yL - lpL[c]);
            lpR[c] += 0.35 * (yR - lpR[c]);
            bL[c][idxL[c]] = inL + lpL[c] * 0.56;
            bR[c][idxR[c]] = inR + lpR[c] * 0.56;
            idxL[c] = (idxL[c] + 1) % dL[c];
            idxR[c] = (idxR[c] + 1) % dR[c];
            wetL += yL;
            wetR += yR;
        }
        L[i] = inL * (1.0 - rev_mix * 0.35) + wetL * 0.25 * rev_mix;
        R[i] = inR * (1.0 - rev_mix * 0.35) + wetR * 0.25 * rev_mix;
    }
    for (int c = 0; c < 4; c++) { free(bL[c]); free(bR[c]); }

    /* Normalize cleanly & gentle warm DAC saturation */
    double peak = 1e-6;
    for (int i = 0; i < n; i++) {
        double a = fabs(L[i]), b = fabs(R[i]);
        if (a > peak) peak = a;
        if (b > peak) peak = b;
    }
    double scale = 0.88 / peak;
    for (int i = 0; i < n; i++) {
        L[i] = tanh(L[i] * scale * 1.05) * 0.94;
        R[i] = tanh(R[i] * scale * 1.05) * 0.94;
    }
    /* Smooth 1.2s ending fade so zero abrupt cutoffs */
    int fade = (int)(1.2 * SR);
    if (fade > n / 4) fade = n / 4;
    for (int i = 0; i < fade; i++) {
        double g = (double)(fade - i) / (double)fade;
        L[n - fade + i] *= g;
        R[n - fade + i] *= g;
    }
}

static void write_wav(const char *path, const double *L, const double *R, int n) {
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(1); }
    uint32_t data_bytes = (uint32_t)(n * 4);
    uint32_t riff_size = 36 + data_bytes;
    uint16_t audio_fmt = 1, ch = 2, block_align = 4, bps = 16;
    uint32_t sr = SR, byte_rate = SR * 4, fmt_len = 16;

    fwrite("RIFF", 1, 4, f); fwrite(&riff_size, 4, 1, f); fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f); fwrite(&fmt_len, 4, 1, f); fwrite(&audio_fmt, 2, 1, f);
    fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&byte_rate, 4, 1, f);
    fwrite(&block_align, 2, 1, f); fwrite(&bps, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data_bytes, 4, 1, f);

    int16_t *pcm = malloc((size_t)n * 2 * sizeof(int16_t));
    for (int i = 0; i < n; i++) {
        double cl = L[i] > 1.0 ? 1.0 : (L[i] < -1.0 ? -1.0 : L[i]);
        double cr = R[i] > 1.0 ? 1.0 : (R[i] < -1.0 ? -1.0 : R[i]);
        pcm[2 * i]     = (int16_t)(cl * 32767.0);
        pcm[2 * i + 1] = (int16_t)(cr * 32767.0);
    }
    fwrite(pcm, sizeof(int16_t), (size_t)n * 2, f);
    free(pcm);
    fclose(f);
}

/* ==================== TRACK 25: AKIHABARA CHRISTMAS 1994 ==================== */
/* City-funk PC-9801 OPNA groove — slap bass + DX7 Rhodes + neon brass! */
static void render_track_25(const char *path) {
    double bpm = 118.0;
    double step_sec = 60.0 / bpm / 4.0; /* 16th note */
    int bars = 32;
    int total_steps = bars * 16;
    int total_samples = (int)((total_steps * step_sec + 2.5) * SR);
    double *L = calloc((size_t)total_samples, sizeof(double));
    double *R = calloc((size_t)total_samples, sizeof(double));

    Synth syn = { .rng = 0x19941225u };
    FmPatch bass = patch_slap_bass();
    FmPatch rhodes = patch_dx_rhodes();
    FmPatch brass = patch_pc98_brass();
    FmPatch bell = patch_crystal_bell();

    /* Classic Japanese City-Pop / Christmas Fmaj7 -> E7 -> Am7 -> Gm7 C7 turnaround! */
    const int chords[4][4] = {
        { 53, 57, 60, 64 }, /* Fmaj7 */
        { 52, 56, 59, 62 }, /* E7 */
        { 57, 60, 64, 67 }, /* Am7 */
        { 55, 58, 62, 65 }  /* Gm7 (shifts to C9 on half-bar!) */
    };
    const int bass_root[4] = { 41, 40, 45, 43 }; /* F2, E2, A2, G2 */
    const int mel_A[16] = { 76, 0, 74, 72, 0, 76, 79, 0, 76, 0, 72, 0, 74, 72, 69, 0 };
    const int mel_B[16] = { 81, 0, 79, 76, 0, 74, 76, 79, 81, 0, 84, 0, 79, 76, 74, 0 };

    int step = 0;
    for (int i = 0; i < total_samples; i++) {
        int next_step_sample = (int)(step * step_sec * SR);
        if (step < total_steps && i == next_step_sample) {
            int bar = step / 16;
            int s = step % 16;
            int ci = bar % 4;
            int section = bar / 8; /* 0: intro, 1: groove, 2: brass soar, 3: shimmer outro */

            /* Crisp 90s PC-98 funk drums */
            if (s == 0 || s == 6 || s == 10 || (s == 14 && (bar % 2 == 1)))
                add_kick(L, R, total_samples, i, 0.72);
            if (s == 4 || s == 12)
                add_snare(L, R, total_samples, i, 0.52, &syn.rng);
            if (s % 2 == 0)
                add_hat(L, R, total_samples, i, (s == 14) ? 0.28 : 0.16, s == 14, &syn.rng);
            else if (section >= 1)
                add_hat(L, R, total_samples, i, 0.08, 0, &syn.rng);

            /* Iconic bouncy octave FM slap bass! */
            int br = bass_root[ci];
            if (ci == 3 && s >= 8) br = 36; /* C2 turnaround! */
            if (s == 0) trigger_fm(&syn, bass, br, 0.56, step_sec * 2.2, -0.05);
            if (s == 3) trigger_fm(&syn, bass, br + 12, 0.44, step_sec * 1.1, 0.05);
            if (s == 6) trigger_fm(&syn, bass, br, 0.50, step_sec * 1.6, -0.05);
            if (s == 8) trigger_fm(&syn, bass, br + 7, 0.42, step_sec * 1.4, 0.04);
            if (s == 10) trigger_fm(&syn, bass, br, 0.52, step_sec * 1.5, -0.05);
            if (s == 13) trigger_fm(&syn, bass, br + 12, 0.46, step_sec * 1.0, 0.08);
            if (s == 15) trigger_fm(&syn, bass, br + 10, 0.36, step_sec * 0.8, 0.0);

            /* Glassy DX7 Rhodes stabs */
            if (s == 0 || s == 6 || s == 11) {
                for (int k = 0; k < 4; k++) {
                    int note = chords[ci][k];
                    if (ci == 3 && s >= 8) note = (k == 0 ? 52 : k == 1 ? 58 : k == 2 ? 62 : 67); /* C9 */
                    trigger_fm(&syn, rhodes, note, 0.19, step_sec * (s == 0 ? 4.5 : 2.8), -0.35 + 0.23 * k);
                }
            }

            /* Soaring PC-98 Brass Melody! */
            if (section >= 1) {
                int m = (bar % 2 == 0) ? mel_A[s] : mel_B[s];
                if (m > 0) {
                    int shift = (ci == 1) ? -1 : (ci == 3 ? -2 : 0);
                    trigger_fm(&syn, (section == 2) ? brass : rhodes, m + shift,
                               (section == 2) ? 0.42 : 0.30, step_sec * 2.4, 0.22);
                }
            }

            /* Snowfall Christmas Crystal Bell sparkles! */
            if (section == 0 || section == 3 || (bar % 4 == 3 && s >= 8)) {
                if (s == 0 || s == 4 || s == 8 || s == 12) {
                    int bn = chords[ci][(s / 4) % 4] + 24;
                    trigger_fm(&syn, bell, bn, 0.18, step_sec * 3.5, -0.45 + 0.3 * ((s / 4) % 4));
                }
            }
            step++;
        }

        double sL = 0.0, sR = 0.0;
        for (int v = 0; v < MAX_VOICES; v++) {
            if (syn.voices[v].active) {
                double x = step_fm_voice(&syn.voices[v]);
                double p = syn.voices[v].pan;
                sL += x * sqrt(0.5 * (1.0 - p));
                sR += x * sqrt(0.5 * (1.0 + p));
            }
        }
        L[i] += sL;
        R[i] += sR;
    }

    apply_opna_master(L, R, total_samples, 0.34);
    write_wav(path, L, R, total_samples);
    free(L); free(R);
}

/* ==================== TRACK 26: YULE CAT PROWL (PC-98 BOSS THEME!!) ==================== */
/* 148 BPM Touhou PC-98 / Yuzo Koshiro frantic FM bullet-hell!! HISSSS!! */
static void render_track_26(const char *path) {
    double bpm = 148.0;
    double step_sec = 60.0 / bpm / 4.0;
    int bars = 32;
    int total_steps = bars * 16;
    int total_samples = (int)((total_steps * step_sec + 2.2) * SR);
    double *L = calloc((size_t)total_samples, sizeof(double));
    double *R = calloc((size_t)total_samples, sizeof(double));

    Synth syn = { .rng = 0xCA7B055u };
    FmPatch bass = patch_slap_bass();
    FmPatch lead = patch_yule_lead();
    FmPatch arp  = patch_fm_arp();
    FmPatch pad  = patch_snow_pad();

    /* D minor -> Bb -> C -> A7 dramatic Touhou-style boss progression! */
    const int prog[4] = { 50, 46, 48, 45 }; /* D3, Bb2, C3, A2 */
    const int arp_pat[4][4] = {
        { 62, 65, 69, 74 }, /* Dm */
        { 58, 62, 65, 70 }, /* Bb */
        { 60, 64, 67, 72 }, /* C */
        { 57, 61, 64, 69 }  /* A7 */
    };
    const int boss_mel1[16] = { 74, 0, 77, 76, 74, 0, 72, 74, 77, 0, 81, 79, 77, 76, 74, 0 };
    const int boss_mel2[16] = { 81, 0, 82, 81, 79, 77, 76, 0, 74, 76, 77, 79, 81, 0, 86, 0 };

    int step = 0;
    for (int i = 0; i < total_samples; i++) {
        int next_step_sample = (int)(step * step_sec * SR);
        if (step < total_steps && i == next_step_sample) {
            int bar = step / 16;
            int s = step % 16;
            int ci = bar % 4;
            int keyshift = (bar >= 16 && bar < 24) ? 2 : 0; /* E minor climax!! */

            /* Driving double-time boss drums! */
            if (s == 0 || s == 3 || s == 8 || s == 10 || s == 14)
                add_kick(L, R, total_samples, i, 0.76);
            if (s == 4 || s == 12 || (bar % 4 == 3 && s == 15))
                add_snare(L, R, total_samples, i, 0.58, &syn.rng);
            add_hat(L, R, total_samples, i, (s % 4 == 2) ? 0.22 : 0.11, s == 14, &syn.rng);

            /* Galloping 16th-note octave FM bassline */
            int br = prog[ci] - 12 + keyshift;
            if (s % 2 == 0) {
                int oct = (s % 4 == 2) ? 12 : 0;
                trigger_fm(&syn, bass, br + oct, 0.52, step_sec * 1.4, -0.08);
            }

            /* Hyper-speed shimmering FM bullet-hell arpeggios! */
            int an = arp_pat[ci][s % 4] + keyshift + ((s / 4) % 2 == 1 ? 12 : 0);
            trigger_fm(&syn, arp, an, 0.20, step_sec * 0.9, (s % 2 == 0) ? -0.45 : 0.45);

            /* Dramatic dark string pad underneath */
            if (s == 0 && bar >= 8) {
                trigger_fm(&syn, pad, arp_pat[ci][0] - 12 + keyshift, 0.24, step_sec * 15.0, -0.3);
                trigger_fm(&syn, pad, arp_pat[ci][2] - 12 + keyshift, 0.22, step_sec * 15.0, 0.3);
            }

            /* Screaming Yule Cat OPNA Lead! */
            if (bar >= 4) {
                int m = (bar % 2 == 0) ? boss_mel1[s] : boss_mel2[s];
                if (m > 0) {
                    trigger_fm(&syn, lead, m + keyshift, 0.44, step_sec * 1.8, 0.15);
                    if (bar >= 16) /* twin harmony third! */
                        trigger_fm(&syn, lead, m + keyshift - 5, 0.22, step_sec * 1.6, -0.22);
                }
            }
            step++;
        }

        double sL = 0.0, sR = 0.0;
        for (int v = 0; v < MAX_VOICES; v++) {
            if (syn.voices[v].active) {
                double x = step_fm_voice(&syn.voices[v]);
                double p = syn.voices[v].pan;
                sL += x * sqrt(0.5 * (1.0 - p));
                sR += x * sqrt(0.5 * (1.0 + p));
            }
        }
        L[i] += sL;
        R[i] += sR;
    }

    apply_opna_master(L, R, total_samples, 0.28);
    write_wav(path, L, R, total_samples);
    free(L); free(R);
}

/* ==================== TRACK 27: MARI LWYD PWNCO JIG (6/8 WELSH FM!!) ==================== */
/* A glowing horse skull rap-battling you at your snowy tavern door in 6/8! */
static void render_track_27(const char *path) {
    double bpm = 126.0; /* dotted-quarter = 126 -> eighth = 378/min! */
    double step_sec = 60.0 / bpm / 3.0; /* 8th note in 6/8 jig time! */
    int bars = 40; /* 6 steps per bar -> ~38 seconds? Let's do 64 bars (~61s)! */
    bars = 64;
    int total_steps = bars * 6;
    int total_samples = (int)((total_steps * step_sec + 2.2) * SR);
    double *L = calloc((size_t)total_samples, sizeof(double));
    double *R = calloc((size_t)total_samples, sizeof(double));

    Synth syn = { .rng = 0xBA1E5001u };
    FmPatch fiddle = patch_celtic_fiddle();
    FmPatch bone   = patch_bone_marimba();
    FmPatch bass   = patch_slap_bass();
    FmPatch brass  = patch_pc98_brass();

    /* E Dorian Welsh folk jig: Em -> D -> C -> D (call & response!) */
    const int roots[4] = { 40, 38, 36, 38 }; /* E2, D2, C2, D2 */
    const int jig_call[2][6] = {
        { 71, 74, 76, 74, 71, 69 },
        { 67, 69, 71, 74, 71, 69 }
    };
    const int jig_resp[2][6] = {
        { 76, 79, 78, 76, 74, 71 },
        { 74, 76, 74, 71, 69, 64 }
    };

    int step = 0;
    for (int i = 0; i < total_samples; i++) {
        int next_step_sample = (int)(step * step_sec * SR);
        if (step < total_steps && i == next_step_sample) {
            int bar = step / 6;
            int s = step % 6;
            int ci = bar % 4;
            int is_response = (bar / 4) % 2; /* Outside Horse Skull vs Inside Tavern! */

            /* Bodhran-style 6/8 jig percussion + snapping horse-skull jaw clacks! */
            if (s == 0) add_kick(L, R, total_samples, i, 0.70);
            if (s == 3) add_snare(L, R, total_samples, i, 0.42, &syn.rng);
            if (s == 2 || s == 5) add_hat(L, R, total_samples, i, 0.16, 0, &syn.rng);
            if (s == 1 || s == 4)
                add_woodblock(L, R, total_samples, i, 0.25, (s == 1) ? 720.0 : 960.0, is_response ? 0.45 : -0.45);

            /* Bouncing 6/8 tavern bass */
            int br = roots[ci];
            if (s == 0) trigger_fm(&syn, bass, br, 0.50, step_sec * 2.2, 0.0);
            if (s == 3) trigger_fm(&syn, bass, br + 7, 0.42, step_sec * 2.0, 0.0);

            /* Clacking bone-marimba arpeggio */
            int bnote = roots[ci] + 24 + ((s % 3 == 0) ? 0 : (s % 3 == 1 ? 7 : 12));
            trigger_fm(&syn, bone, bnote, 0.26, step_sec * 0.9, (s % 2 == 0) ? -0.35 : 0.35);

            /* Call (Fiddle outside in the snow) vs Response (Brass tavern inside!) */
            if (bar >= 4) {
                int m = is_response ? jig_resp[bar % 2][s] : jig_call[bar % 2][s];
                if (is_response) {
                    trigger_fm(&syn, brass, m - 12, 0.38, step_sec * 1.15, 0.32);
                    if (bar >= 32) trigger_fm(&syn, fiddle, m, 0.30, step_sec * 1.0, -0.32);
                } else {
                    trigger_fm(&syn, fiddle, m, 0.42, step_sec * 1.1, -0.32);
                }
            }
            step++;
        }

        double sL = 0.0, sR = 0.0;
        for (int v = 0; v < MAX_VOICES; v++) {
            if (syn.voices[v].active) {
                double x = step_fm_voice(&syn.voices[v]);
                double p = syn.voices[v].pan;
                sL += x * sqrt(0.5 * (1.0 - p));
                sR += x * sqrt(0.5 * (1.0 + p));
            }
        }
        L[i] += sL;
        R[i] += sR;
    }

    apply_opna_master(L, R, total_samples, 0.30);
    write_wav(path, L, R, total_samples);
    free(L); free(R);
}

/* ==================== TRACK 28: 97% COLD MOON FM LULLABY ==================== */
/* Ultra-cozy 03:00 AM PC-98 Visual Novel snow-ending while NIGHT-OWL sleeps, purr! */
static void render_track_28(const char *path) {
    double bpm = 74.0;
    double step_sec = 60.0 / bpm / 4.0;
    int bars = 24;
    int total_steps = bars * 16;
    int total_samples = (int)((total_steps * step_sec + 4.0) * SR);
    double *L = calloc((size_t)total_samples, sizeof(double));
    double *R = calloc((size_t)total_samples, sizeof(double));

    Synth syn = { .rng = 0x97C01D00u };
    FmPatch bell   = patch_crystal_bell();
    FmPatch rhodes = patch_dx_rhodes();
    FmPatch pad    = patch_snow_pad();

    /* Dreamy Db major / Bb minor winter progression */
    const int chords[4][4] = {
        { 49, 56, 60, 65 }, /* Dbmaj7 */
        { 46, 53, 56, 61 }, /* Bbm7 */
        { 42, 49, 53, 58 }, /* Gbmaj7 */
        { 44, 51, 56, 60 }  /* Ab6 */
    };
    const int lullaby_A[16] = { 77, 0, 0, 73, 75, 0, 77, 0, 80, 0, 0, 77, 75, 0, 73, 0 };
    const int lullaby_B[16] = { 82, 0, 80, 0, 77, 0, 75, 73, 75, 0, 0, 77, 73, 0, 0, 0 };

    int step = 0;
    double snow_lp = 0.0;
    for (int i = 0; i < total_samples; i++) {
        int next_step_sample = (int)(step * step_sec * SR);
        if (step < total_steps && i == next_step_sample) {
            int bar = step / 16;
            int s = step % 16;
            int ci = bar % 4;

            /* Warm midnight snow pad */
            if (s == 0) {
                for (int k = 0; k < 4; k++)
                    trigger_fm(&syn, pad, chords[ci][k], 0.16, step_sec * 15.0, -0.55 + 0.36 * k);
            }

            /* Rolling DX7 Rhodes lullaby arpeggio */
            if (s % 2 == 0) {
                int idx = (s / 2) % 4;
                int oct = (s >= 8) ? 12 : 0;
                trigger_fm(&syn, rhodes, chords[ci][idx] + oct, 0.22, step_sec * 4.5, -0.35 + 0.22 * idx);
            }

            /* Sparkling FM Crystal Music-Box Melody! */
            if (bar >= 2 && bar < 22) {
                int m = (bar % 2 == 0) ? lullaby_A[s] : lullaby_B[s];
                if (m > 0) {
                    trigger_fm(&syn, bell, m, 0.34, step_sec * 5.0, (s % 4 == 0) ? -0.2 : 0.25);
                }
            }
            step++;
        }

        double sL = 0.0, sR = 0.0;
        for (int v = 0; v < MAX_VOICES; v++) {
            if (syn.voices[v].active) {
                double x = step_fm_voice(&syn.voices[v]);
                double p = syn.voices[v].pan;
                sL += x * sqrt(0.5 * (1.0 - p));
                sR += x * sqrt(0.5 * (1.0 + p));
            }
        }
        /* Whisper-soft Hokkaido winter wind behind the glass */
        double wn = rand_uni(&syn.rng);
        snow_lp += 0.04 * (wn - snow_lp);
        double gust = 0.012 * (0.6 + 0.4 * sin(TWO_PI * 0.11 * ((double)i / SR)));
        L[i] += sL + snow_lp * gust;
        R[i] += sR + snow_lp * gust * 0.92;
    }

    apply_opna_master(L, R, total_samples, 0.52);
    write_wav(path, L, R, total_samples);
    free(L); free(R);
}

int main(void) {
    printf("🐱 Rendering Luna's PC-9801 OPNA (YM2608) Christmas Midnight EP...\n");
    render_track_25("25_akihabara_christmas_1994.wav");
    printf("  ✓ 25_akihabara_christmas_1994.wav\n");
    render_track_26("26_yule_cat_prowl_boss_theme.wav");
    printf("  ✓ 26_yule_cat_prowl_boss_theme.wav\n");
    render_track_27("27_mari_lwyd_pwnco_jig.wav");
    printf("  ✓ 27_mari_lwyd_pwnco_jig.wav\n");
    render_track_28("28_cold_moon_fm_lullaby.wav");
    printf("  ✓ 28_cold_moon_fm_lullaby.wav\n");
    printf("💙 All 4 pure-C99 OPNA tracks rendered, purr!!\n");
    return 0;
}
