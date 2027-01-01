/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROBLEM 10) */
#include "Engine.h"
#include <algorithm>
#include <vector>

namespace p10
{
/* ------------------------------------------------------------------ tables --- */
const float *blepTables()
{
    /* F1VE's: a Kaiser-windowed sinc (cutoff 0.9 of Nyquist, beta 8) over 16 samples, integrated once (the
     * band-limited step) and its residual once more (the ramp's), 1024 points a sample. Made once, shared */
    static const std::vector<float> t = [] {
        const int H = BL_H, OS = BL_OS, N = BL_N;
        const double fc = 0.9, beta = 8.0, pi = 3.14159265358979323846;
        auto i0 = [](double x) {
            double s = 1, term = 1;
            for (int k = 1; k < 60; k++) {
                term *= (x / (2 * k)) * (x / (2 * k));
                s += term;
            }
            return s;
        };
        std::vector<double> h(N), B(N), R(N);
        for (int i = 0; i < N; i++) {
            double x = -H + (double)i / OS, r = x / H;
            double w = std::fabs(r) <= 1 ? i0(beta * std::sqrt(1 - r * r)) / i0(beta) : 0;
            double sc = x == 0 ? 1.0 : std::sin(pi * fc * x) / (pi * fc * x);
            h[i] = fc * sc * w;
        }
        double acc = 0;
        B[0] = 0;
        for (int i = 1; i < N; i++)
            B[i] = (acc += 0.5 * (h[i - 1] + h[i]) / OS);
        double total = B[2 * H * OS];
        for (int i = 0; i < N; i++)
            B[i] /= total;
        acc = 0;
        R[0] = 0;
        for (int i = 1; i < N; i++) {
            double x0 = -H + (double)(i - 1) / OS, x1 = -H + (double)i / OS;
            double e0 = B[i - 1] - (x0 >= 0 ? 1.0 : 0.0), e1 = B[i] - (x1 >= 0 ? 1.0 : 0.0);
            if (x0 < 0 && x1 >= 0)
                e0 = B[i - 1];
            R[i] = (acc += 0.5 * (e0 + e1) / OS);
        }
        double drift = R[2 * H * OS];
        std::vector<float> out(2 * N);
        for (int i = 0; i < N; i++) {
            out[i] = (float)B[i];
            out[N + i] = (float)(R[i] - drift * std::min(1.0, (double)i / (2 * H * OS)));
        }
        out[N - 1] = 1.0f;
        out[2 * N - 1] = 0.0f;
        return out;
    }();
    return t.data();
}

namespace
{
const float U_DET[MAXV] = {0.0f, -1.0f, 1.0f, -0.5f, 0.5f, -0.75f, 0.75f, -0.25f, 0.25f, -0.9f};
const float SPREAD[MAXV] = {-1.0f, 1.0f, -0.5f, 0.5f, 0.0f, -0.75f, 0.75f, -0.25f, 0.25f, 0.1f};
const float S_DET[MAXV] = {-3.0f, 3.5f, -1.5f, 1.2f, 0.4f, -2.5f, 2.2f, -0.8f, 1.8f, -0.4f};
constexpr float VOICE_GAIN = 0.15f;   /* (a five-note chord of full saws stays under the limiter: it only catches the loudest) */
constexpr float OUTD = 0.3f;         /* (the VCA's drive: nearly clean, as measured) */
constexpr float FIN = 0.2f;           /* (the level into the ladder: how soon its feedback saturates) */
constexpr float WM_SEMI = 4.25f;      /* (the LFO on the pitch at full: some 4 semitones either way, measured) */
constexpr float PM_FE_SEMI = 28.0f;   /* (POLY-MOD: the filter envelope on A at full, semitones, measured) */
constexpr float PM_B_SEMI = 20.0f;    /* (and oscillator B on A, B running from 0 up) */
enum { K_UNI = 2000 };
inline float kn(int v) { return (float)v * (1.0f / 127.0f); }
/* Measured on a real Prophet-10 with C0PYC4T (TWIN SCAN, 1 Jan 2027, 1,600 recordings): the knob curves of the
 * oscillators, mixer, filter, envelopes, LFO and Poly-Mod follow the recordings. The envelopes' tables (0..100 % ->
 * seconds: the attack to the top, decay and release as a time constant times 6.9), straight in log time between the
 * points; ENV_ATT/DEC/REL are the old Prophet-6 tables, kept only as the grid the measured ones were made on */
constexpr int ENV_N = 8;
const float ENV_PCT[ENV_N] = {0, 14.29f, 28.57f, 42.86f, 57.14f, 71.43f, 85.71f, 100};
const float ENV_ATT[ENV_N] = {0.002f, 0.046f, 0.125f, 0.291f, 0.688f, 1.62f, 3.127f, 5.014f};
const float ENV_DEC[ENV_N] = {0.007f, 0.037f, 0.117f, 0.279f, 0.709f, 2.004f, 4.994f, 10.03f};
const float ENV_REL[ENV_N] = {0.135f, 0.22f, 0.36f, 0.60f, 1.39f, 4.03f, 9.63f, 20.0f};
/* PROBLEM 10's own, measured on a Prophet-10 (C0PYC4T, matched trace by trace): the amplifier's and the filter's
   envelopes each their table. Decay and release aim past their end (DEC_PAST, REL_PAST), so the times here are
   longer than the sound: a decay at the top ends after some 12 s, a release after some 20 s */
const float A_ATT[ENV_N] = {0.00085f, 0.00391f, 0.01972f, 0.0986f, 0.42245f, 2.788f, 6.8f, 12.75f};
const float A_DEC[ENV_N] = {0.00442f, 0.02235f, 0.11348f, 0.5763f, 2.533f, 17.255f, 44.54f, 102.0f};
const float A_REL[ENV_N] = {0.00663f, 0.02601f, 0.102f, 0.4012f, 1.683f, 14.11f, 35.955f, 93.5f};
const float F_ATT[ENV_N] = {0.00042f, 0.00128f, 0.00876f, 0.08245f, 0.29665f, 2.414f, 7.14f, 17.0f};
const float F_DEC[ENV_N] = {0.00425f, 0.0068f, 0.017f, 0.6f, 1.428f, 12.41f, 32.045f, 85.0f};
const float F_REL[ENV_N] = {0.0085f, 0.01275f, 0.0459f, 0.2856f, 1.717f, 11.9f, 28.9f, 63.75f};
#ifndef P10_ENVX
#define P10_ENVX 1.0f   /* (calibration builds only: every envelope time times this) */
#endif
constexpr float DEC_PAST = 0.8f, REL_PAST = 0.4f;   /* (how far past the end decay and release aim) */
inline float envTab(const float *t, int v)
{
    float x = (float)v * (100.0f / 127.0f);
    int i = 0;
    while (i < ENV_N - 2 && x > ENV_PCT[i + 1])
        i++;
    float f = std::clamp((x - ENV_PCT[i]) / (ENV_PCT[i + 1] - ENV_PCT[i]), 0.0f, 1.0f);
    return std::exp(std::log(t[i]) + f * (std::log(t[i + 1]) - std::log(t[i])));
}
/* an old program's envelope knob moved over to the measured tables, so the time stays (stage 0 attack, 1 decay,
   2 release): an old decay/release was a plain exponential, the new ones aim past their end */
}  // namespace
int envCarry(int stage, bool amp, int v, bool rev12)
{
    const float *O = stage == 0 ? ENV_ATT : stage == 1 ? ENV_DEC : ENV_REL;
    const float *Nw = stage == 0 ? (amp ? A_ATT : F_ATT) : stage == 1 ? (amp ? A_DEC : F_DEC) : (amp ? A_REL : F_REL);
    float old = envTab(O, v);
    if (stage > 0 && !amp)
        old = old * 4.2f + 0.345f;
    if (rev12)
        old *= 0.85f;
    if (stage > 0)
        old *= (stage == 1 ? 5.7f : 3.68f) / 0.85f;
    int best = 0;
    float bd = 1e9f;
    for (int x = 0; x < 128; x++) {
        float d = std::fabs(std::log(envTab(Nw, x)) - std::log(old));
        if (d < bd) { bd = d; best = x; }
    }
    return best;
}
namespace
{
/* the LFO's rate as the Prophet-10 measured: exponential over the knob, from a slow 0.06 Hz to 27.5 Hz */
inline float lfoHz(int v) { return 27.5f * std::exp(6.2f * ((float)v * (1.0f / 127.0f) - 1.0f)); }
inline float glideSec(float v) { return 0.0008f * std::exp2(v * (13.6f / 127.0f)); }   /* .. ~10 s over an octave */
} // namespace

/* ------------------------------------------------------------------- setup --- */
Engine::Engine()
{
    tab = blepTables();
    for (int i = 0; i < NPART; i++) {
        programInit(prog[i]);
        parts[i].n = 0;
    }
    for (int g = 0; g < NGLOBAL; g++)
        G[g] = GLOBALS[g].def;
    uint32_t s = 0x1234567u;
    for (int i = 0; i < MAXV; i++) {
        Voice &v = V[i];
        v.idx = i;
        v.seed = 0x9E3779B9u * (uint32_t)(i + 1);
        for (float &x : v.vt)
            x = rndF(s);
        v.oa.clear();
        v.ob.clear();
        v.oa.ph = 0.37f * (float)i - std::floor(0.37f * (float)i);   /* (free-running: never all in phase) */
        v.ob.ph = 0.61f * (float)i - std::floor(0.61f * (float)i);
    }
}

void Engine::prepare(double sampleRate)
{
    sr = (float)sampleRate;
    dcK = 1.0f - 2.0f * PI * 8.0f / sr;
    aout.prepare(sr);
    easeOk = false;
    quiet = 0;
    panic();
}

void Engine::setProgram(int part, const Program &p) { prog[part & 1] = p; }
void Engine::setParam(int part, int p, int v)
{
    if (p >= 0 && p < NPARAM) {
        const bool uniWas = prog[part & 1].p[P_UNISON] != 0;
        prog[part & 1].p[p] = (int16_t)std::clamp(v, PARAMS[p].lo, PARAMS[p].hi);
        if (p == P_UNISON && uniWas != (v != 0))
            for (int i = 0; i < MAXV; i++)   /* (switched: what plays goes quiet, the keys held play anew) */
                if (V[i].part == (part & 1) && V[i].key >= 0)
                    releaseVoice(V[i]);
    }
}
void Engine::setGlobal(int g, int v)
{
    if (g < 0 || g >= NGLOBAL)
        return;
    v = std::clamp(v, GLOBALS[g].lo, GLOBALS[g].hi);
    bool layout = (g == G_VOICES || g == G_MODE) && G[g] != v;
    G[g] = v;
    if (layout)
        allOff();                                /* (the voices are shared out anew) */
}

/* the mode as it plays: LAYER and SPLIT need ten voices */
bool Engine::partOn(int part) const { return part == 0 || (G[G_VOICES] == 1 && G[G_MODE] != MO_SINGLE); }
void Engine::pool(int part, int &first, int &count) const
{
    if (G[G_VOICES] == 0) {
        first = 0;
        count = part == 0 ? 5 : 0;
    } else if (G[G_MODE] == MO_SINGLE) {
        first = 0;
        count = part == 0 ? 10 : 0;
    } else {
        first = part == 0 ? 0 : 5;
        count = 5;
    }
}

/* ------------------------------------------------------------------- notes --- */
void Engine::noteOn(int note, float vel)
{
    if (note < 0 || note > 127)
        return;
    uint8_t m = 1;
    if (partOn(1))
        m = G[G_MODE] == MO_LAYER ? 3 : note < G[G_SPLIT] ? 2 : 1;
    noteParts[note] = m;
    for (int p = 0; p < NPART; p++)
        if (m & (1 << p))
            keyPart(p, note, vel, true);
}

void Engine::noteOff(int note)
{
    if (note < 0 || note > 127)
        return;
    uint8_t m = noteParts[note] ? noteParts[note] : 1;
    noteParts[note] = 0;
    for (int p = 0; p < NPART; p++)
        if (m & (1 << p))
            keyPart(p, note, 0.0f, false);
}

void Engine::keyPart(int part, int note, float vel, bool down)
{
    Part &P = parts[part];
    for (int i = 0; i < P.n; i++)                /* (a key once in the list, the newest last) */
        if (P.keys[i] == note) {
            for (int j = i; j < P.n - 1; j++) {
                P.keys[j] = P.keys[j + 1];
                P.vel[j] = P.vel[j + 1];
            }
            P.n--;
            break;
        }
    if (down && P.n < NKEYS) {
        P.keys[P.n] = (int8_t)note;
        P.vel[P.n++] = vel;
    }
    if (prog[part].p[P_UNISON])
        unisonUpdate(part, down);
    else if (down)
        playNote(part, note, vel);
    else
        stopNote(part, note);
}

void Engine::playNote(int part, int note, float vel)
{
    int i = findVoice(part, note);
    if (i < 0)
        return;
    Voice &v = V[i];
    if (v.key >= 0 && v.note != note && v.ae.v > 0.002f) {   /* taken while it sounds: out first, then the new note */
        v.fade = 0.9999f;
        v.pend = true;
        v.pnote = note;
        v.pkey = note;
        v.pvel = vel;
        v.pdet = 0.0f;
        v.part = part;
        return;
    }
    v.part = part;
    startVoice(v, note, note, vel, 0.0f, true);
}

void Engine::stopNote(int part, int note)
{
    for (auto &v : V)
        if (v.part == part && v.key == note && v.gate)
            releaseVoice(v);
        else if (v.part == part && v.pend && v.pkey == note)
            v.pend = false;
}

int Engine::findVoice(int part, int note)
{
    int f, c;
    pool(part, f, c);
    if (c <= 0)
        return -1;
    int best = -1;
    for (int i = f; i < f + c; i++)              /* the same key again: its voice */
        if (V[i].key == note && V[i].part == part)
            return i;
    uint32_t oldest = 0xffffffffu;
    for (int i = f; i < f + c; i++)              /* a free one, the longest free */
        if (V[i].key < 0 && V[i].age < oldest) {
            oldest = V[i].age;
            best = i;
        }
    if (best >= 0)
        return best;
    float lo = 1e9f;
    for (int i = f; i < f + c; i++)              /* a released one, the quietest */
        if (!V[i].gate && V[i].ae.v < lo) {
            lo = V[i].ae.v;
            best = i;
        }
    if (best >= 0)
        return best;
    oldest = 0xffffffffu;
    for (int i = f; i < f + c; i++)              /* else the oldest note */
        if (V[i].age < oldest) {
            oldest = V[i].age;
            best = i;
        }
    return best;
}

void Engine::startVoice(Voice &v, int key, int note, float vel, float det, bool retrig)
{
    const int16_t *Q = prog[v.part].p;
    v.key = key;
    v.note = note;
    v.vel = vel;
    v.uniDet = det;
    v.ch = noteCh;
    v.t = (float)note;
    if (Q[P_GLIDE] > 0 && v.starts > 0) {
        v.p = lastPitch[v.part];
        v.gr = std::max(std::fabs(v.t - v.p), 1.0f) / glideSec((float)Q[P_GLIDE]);
    } else {
        v.p = v.t;
        v.gr = 0.0f;
    }
    v.gate = true;
    v.sus = false;
    v.age = ++ageN;
    v.starts++;
    if (v.ae.v < 0.002f)
        v.dk = 0.0f;
    if (retrig || v.ae.st == ES_IDLE || v.ae.st == ES_REL) {
        v.fe.st = ES_ATT;                        /* (from where it is: an analog envelope restarts from its level) */
        v.ae.st = ES_ATT;
    }
}

void Engine::releaseVoice(Voice &v)
{
    v.gate = false;
    if (susOn) {
        v.sus = true;
        return;
    }
    if (v.fe.st != ES_IDLE)
        v.fe.st = ES_REL;
    if (v.ae.st != ES_IDLE)
        v.ae.st = ES_REL;
}

void Engine::unisonUpdate(int part, bool newKey)
{
    Part &P = parts[part];
    const int16_t *Q = prog[part].p;
    int f, c;
    pool(part, f, c);
    int n = std::clamp((int)Q[P_UNI_VOICES], 1, std::max(c, 1));
    if (c <= 0)
        return;
    if (P.n == 0) {                              /* all keys up: the stack lets go */
        for (int i = f; i < f + c; i++)
            if (V[i].key == K_UNI)
                releaseVoice(V[i]);
        P.uniNote = -1;
        return;
    }
    int kp = Q[P_KEYPRI], pick = P.n - 1;
    if (kp == KP_LOW || kp == KP_LOW_R)
        for (int i = 0; i < P.n; i++)
            if (P.keys[i] < P.keys[pick])
                pick = i;
    int note = P.keys[pick];
    float vel = P.vel[pick];
    if (note == P.uniNote && !newKey)
        return;
    bool legato = P.uniNote >= 0 && (kp == KP_LOW || kp == KP_LAST);
    P.uniNote = note;
    const Program &pg = prog[part];
    int cc = chordCount(pg);
    float spread = (float)Q[P_UNI_DETUNE] * 3.5f;   /* (cents at the outside: 8 = +-28) */
    for (int k = 0; k < n; k++) {
        Voice &v = V[f + k];
        v.part = part;
        int nn = note + (cc >= 2 ? pg.chord[k % cc] : 0);
        startVoice(v, K_UNI, std::clamp(nn, 0, 127), vel, n > 1 ? U_DET[k] * spread : 0.0f, !legato);
    }
    for (int k = n; k < c; k++)
        if (V[f + k].key == K_UNI)
            releaseVoice(V[f + k]);
}

void Engine::storeChord(int part, const int *notes, int n)
{
    Program &p = prog[part & 1];
    for (auto &c : p.chord)
        c = -1;
    if (n < 2)
        return;
    int s[CHORD_N];
    n = std::min(n, CHORD_N);
    for (int i = 0; i < n; i++)
        s[i] = notes[i];
    std::sort(s, s + n);
    for (int i = 0; i < n; i++)
        p.chord[i] = (int8_t)std::min(s[i] - s[0], 127);
}

void Engine::sustain(bool on)
{
    susOn = on;
    if (!on)
        for (auto &v : V)
            if (v.sus) {
                v.sus = false;
                if (v.fe.st != ES_IDLE)
                    v.fe.st = ES_REL;
                if (v.ae.st != ES_IDLE)
                    v.ae.st = ES_REL;
            }
}

void Engine::mpeBend(int ch, float x)
{
    if (ch >= 0 && ch <= 16)
        chBend[ch] = x;
}
void Engine::mpePressure(int ch, float x)
{
    if (ch >= 0 && ch <= 16)
        chPress[ch] = x;
}
void Engine::mpeSlide(int ch, float x)
{
    if (ch >= 0 && ch <= 16)
        chSlide[ch] = x;
}

void Engine::allOff()
{
    for (auto &P : parts) {
        P.n = 0;
        P.uniNote = -1;
    }
    std::memset(noteParts, 0, sizeof noteParts);
    for (auto &v : V) {
        v.pend = false;
        v.sus = false;
        if (v.key >= 0) {
            v.gate = false;
            if (v.fe.st != ES_IDLE)
                v.fe.st = ES_REL;
            if (v.ae.st != ES_IDLE)
                v.ae.st = ES_REL;
        }
    }
}

void Engine::panic()
{
    allOff();
    for (auto &v : V) {
        v.key = -1;
        v.gate = false;
        v.fe = v.ae = Env();
        std::memset(v.f, 0, sizeof v.f);
        v.ffb = v.adu = 0.0f;
        v.os1 = HalfBand();
        v.os2 = HalfBand();
        v.oa.r.clear();
        v.ob.r.clear();
        v.smOk = false;
        v.fade = 1.0f;
        v.amp = 0.0f;
        v.aes = 0.0f;
    }
    std::memset(outL, 0, sizeof outL);
    std::memset(outR, 0, sizeof outR);
    gpos = CH;
    dcL = dcR = dcxL = dcxR = 0.0f;
    aout.reset();
}

int Engine::voicesSounding() const
{
    int n = 0;
    for (auto &v : V)
        if (v.ae.st != ES_IDLE)
            n++;
    return n;
}

/* --------------------------------------------------------------- envelopes --- */
void Engine::envChunk(Env &e, bool amp, const Voice &v, float *tgt, float *k, int *mode)
{
    const int16_t *Q = prog[v.part].p;
    const int b = amp ? P_AA : P_FA;
    const float va = (40.0f - (float)Q[P_VINTAGE]) * (1.0f / 30.0f);
    const float tsc = 1.0f + v.vt[3] * 0.18f * va;   /* (the same envelopes with either filter: measured) */
    *mode = 0;
    if (e.st == ES_ATT && e.v >= 1.0f)
        e.st = ES_DEC;
    /* (an RC's curve: attack aims past the top, 1.3, and stops at 1; decay and release fall exponentially) */
    switch (e.st) {
    case ES_ATT: {
        float tau = P10_ENVX * envTab(amp ? A_ATT : F_ATT, Q[b]) * 0.6824f * tsc;
        *tgt = 1.3f;
        *k = 1.0f - std::exp(-1.0f / (tau * sr));
        *mode = 2;
        break;
    }
    /* decay and release as the Prophet-10's capacitors make them (measured): they aim past where they stop, so the
       fall goes on nearly straight and ends, rather than fading slower and slower */
    case ES_DEC: {
        float tau = P10_ENVX * envTab(amp ? A_DEC : F_DEC, Q[b + 1]) * 0.14476f;
        const float S = kn(Q[b + 2]);
        if (e.v > S) {
            *tgt = S - DEC_PAST * (1.0f - S);
            e.fl = S;
        } else {                                 /* (below the sustain, after a release: up to it) */
            *tgt = S;
            e.fl = -1.0f;
        }
        *k = 1.0f - std::exp(-1.0f / (tau * tsc * sr));
        *mode = 1;
        break;
    }
    case ES_REL: {
        float tau = P10_ENVX * envTab(amp ? A_REL : F_REL, Q[b + 3]) * 0.14476f;
        *tgt = -REL_PAST;
        if (!G[G_RELEASE]) {
            tau = 0.0013f;                       /* (RELEASE off: a quick fall, no click) */
            *tgt = 0.0f;
        }
        e.fl = 0.0f;
        *k = 1.0f - std::exp(-1.0f / (tau * tsc * sr));
        *mode = 1;
        break;
    }
    default:
        *tgt = e.v;
        *k = 0.0f;
    }
}

/* --------------------------------------------------------------- the voice --- */
void Engine::voiceChunk(Voice &v, float *Lo, float *Ro, const float *wmSrc, float wmDepth)
{
    const int16_t *Q = prog[v.part].p;
    const float dt = (float)CH / sr, isr = 1.0f / sr;
    const float va = (40.0f - (float)Q[P_VINTAGE]) * (1.0f / 30.0f);   /* VINTAGE 4 -> 0, 1 -> 1 */
    {                                            /* a slow wander, always a little, more with VINTAGE */
        if (--v.drn <= 0) {
            v.dt1 = rndF(v.seed);
            v.dt2 = rndF(v.seed);
            v.drn = (int)((1.5f + 2.5f * (float)(rndU(v.seed) & 1023u) / 1023.0f) / dt);
        }
        float kd = 1.0f - std::exp(-dt / 1.2f);
        v.dr1 += (v.dt1 - v.dr1) * kd;
        v.dr2 += (v.dt2 - v.dr2) * kd;
    }
    if (v.gr > 0.0f)
        v.p = v.p < v.t ? std::min(v.p + v.gr * dt, v.t) : std::max(v.p - v.gr * dt, v.t);
    else
        v.p = v.t;
    lastPitch[v.part] = v.p;
    if (mpe && v.ch >= 2) {
        v.mbend = chBend[v.ch];
        v.mpress = chPress[v.ch];
        v.mslide = chSlide[v.ch];
    } else
        v.mbend = v.mpress = v.mslide = 0.0f;
    const float spr = easeG[G_SPREAD] * (1.0f / 127.0f);
    const float tune = easeG[G_TUNE] * 0.01f;
    const float cA = va * (v.vt[0] * 10.0f + v.dr1 * 6.0f) + 0.5f * v.dr1 + spr * S_DET[v.idx];
    const float cB = va * (v.vt[1] * 10.0f + v.dr2 * 6.0f) + 0.5f * v.dr2 + spr * S_DET[v.idx] * 0.8f;
    const float bendS = bendV * (float)Q[P_BEND] + v.mbend * 48.0f;
    const float nA = v.p + (float)Q[P_A_FREQ] + tune + bendS + (cA + v.uniDet) * 0.01f;
    const float kB = Q[P_B_KEY] ? v.p : 60.0f;
    float nB = kB + (float)Q[P_B_FREQ] + E(v.part, P_B_FINE) + tune + (Q[P_B_KEY] ? bendS : 0.0f) + (cB - v.uniDet * 0.8f) * 0.01f;
    if (Q[P_B_LO])                               /* LO FREQ: an LFO's range, ~0.05 .. 25 Hz (the keys move it if on) */
        nB = 69.0f + 12.0f * std::log2(0.05f / 440.0f) + ((float)Q[P_B_FREQ] + 24.0f) * (9.0f * 12.0f / 48.0f) +
             (Q[P_B_KEY] ? (v.p - 60.0f) : 0.0f) + (cB - v.uniDet) * 0.01f;
    int os = G[G_QUALITY] ? 4 : 2;
    if (sr > 80000.0f)
        os /= 2;
    if (sr > 160000.0f)
        os = 1;
    const float fos = sr * (float)os, iso = 1.0f / (float)os, wmax = 0.42f * fos, wk = 2.0f * PI / fos;
    /* the envelopes */
    float et[2], ek[2];
    int em[2];
    envChunk(v.fe, false, v, &et[0], &ek[0], &em[0]);
    envChunk(v.ae, true, v, &et[1], &ek[1], &em[1]);
    /* the filter: CUTOFF, the keyboard (measured: it tracks from the bottom C, so low notes keep the cutoff), VINTAGE,
       aftertouch, MPE slide */
    const float at = std::clamp(prV + v.mpress, 0.0f, 1.0f);
    const float kt = Q[P_KBD] == KB_FULL ? 1.0f : Q[P_KBD] == KB_HALF ? 0.5f : 0.0f;
    /* CUTOFF: measured on a Prophet-10 (C0PYC4T, 2027): 9.8 octaves over the knob, the top near 8.3 kHz - even
       fully open the real filter rounds the very top off a little */
    float oct0 = E(v.part, P_CUTOFF) * 9.80f - 1.10f + kt * (v.p - 36.0f) / 12.0f + va * v.vt[2] * 0.25f + v.mslide * 3.0f +
                 (Q[P_AT_FILT] ? at * 2.5f : 0.0f);
    float envOct = E(v.part, P_ENVAMT) * E(v.part, P_ENVAMT) * 9.0f * (Q[P_VEL_FILT] ? 0.25f + 0.75f * v.vel : 1.0f);
    const bool rev12 = Q[P_FREV] == 0;
    const float r = E(v.part, P_RESO);
    /* the resonance: both chips sing on their own at the top; REV 1/2's peak comes in earlier and juicier */
    /* RESONANCE: the loop gain over the knob, measured on a Prophet-10 (the response against the knob at 0): it rises
       quickly to the middle, then levels off; only the last few degrees go on to the edge of singing on its own */
    static const float RES_T[9] = {0.0f, 0.113f, 0.274f, 0.424f, 0.635f, 0.735f, 0.794f, 0.823f, 1.04f};
    const float rx = std::clamp(r, 0.0f, 1.0f) * 8.0f;
    const int ri = std::min((int)rx, 7);
    const float kRes = (RES_T[ri] + (RES_T[ri + 1] - RES_T[ri]) * (rx - (float)ri)) * (rev12 ? 1.0f : 1.0f);
    const float bassKeep = rev12 ? 0.0f : 0.05f;   /* (measured: both lose their bass as the resonance rises, REV 1/2 a little more) */
    float ampAmt = Q[P_VEL_AMP] ? 0.2f + 0.8f * v.vel : 1.0f;
    float pgm = VOICE_GAIN * std::pow(E(v.part, P_PGM_VOL) * 1.27f, 1.3f);
    if (v.key == K_UNI) {
        int f, c;
        pool(v.part, f, c);
        int n = std::clamp((int)Q[P_UNI_VOICES], 1, std::max(c, 1));
        pgm *= 1.0f / std::sqrt((float)n);       /* (a stack as loud as a fat note, not N notes) */
    }
    if (partOn(1))
        pgm *= 0.62f;                            /* (two programs at once: their sum as loud as one) */
    float pan = std::clamp(SPREAD[v.idx] * spr * 0.75f, -1.0f, 1.0f);
    /* the MIXER's taper (measured): nothing over the first 8 %, then as the voltage rises */
    auto mixG = [&](int k) { return 0.55f * std::max(E(v.part, k) - 0.085f, 0.0f) * (1.0f / 0.915f); };
    float tgt[NSM];
    tgt[SM_GA] = mixG(P_MIX_A);
    tgt[SM_GB] = mixG(P_MIX_B);
    tgt[SM_GN] = 0.53f * E(v.part, P_MIX_N) * E(v.part, P_MIX_N);   /* (measured: as loud as the real noise) */
    tgt[SM_CUT] = oct0;
    tgt[SM_ENV] = envOct;
    float pf = E(v.part, P_PM_FENV), po = E(v.part, P_PM_OSCB);
    tgt[SM_PMF] = pf;                            /* (POLY-MOD's amounts straight, as measured) */
    tgt[SM_PMO] = po * po;
    tgt[SM_WMD] = wmDepth;
    tgt[SM_AMP] = ampAmt;
    tgt[SM_PGM] = pgm;
    tgt[SM_PAN] = pan;
    tgt[SM_IA] = std::min(hzOf(nA) * isr, 0.45f);
    tgt[SM_IB] = std::min(hzOf(nB) * isr, 0.45f);
    /* PULSE WIDTH as on the Prophet-10 (measured): the knob is the pulse's share of the cycle, 50 % a square, the ends
       a needle that all but vanishes */
    auto duty = [](float k) {                    /* (the ends a little wider than the knob, as measured) */
        float m = std::min(k, 1.0f - k), d = m + 0.7f * m * std::pow(1.0f - 2.0f * m, 4.0f);
        return k < 0.5f ? d : 1.0f - d;
    };
    tgt[SM_PWA] = duty(E(v.part, P_A_PW));
    tgt[SM_PWB] = duty(E(v.part, P_B_PW));
    if (!v.smOk) {
        for (int i = 0; i < NSM; i++)
            v.sm[i] = tgt[i];
        v.smOk = true;
    }
    float cur[NSM], stp[NSM];
    for (int i = 0; i < NSM; i++) {
        cur[i] = v.sm[i];
        stp[i] = (tgt[i] - v.sm[i]) * (1.0f / (float)CH);
        v.sm[i] = tgt[i];
    }
    const bool pmA = Q[P_PM_FREQA], pmW = Q[P_PM_PWA], pmF = Q[P_PM_FILT];
    const bool wA = Q[P_WM_FREQA], wB = Q[P_WM_FREQB], wPA = Q[P_WM_PWA], wPB = Q[P_WM_PWB], wF = Q[P_WM_FILT];
    const bool sync = Q[P_SYNC] != 0;
    Wave wa, wb;
    wa.wSin = wb.wSin = 0.0f;
    wa.wSaw = Q[P_A_SAW] ? 1.0f : 0.0f;
    /* the pulse: high while the saw is above the PULSE WIDTH's level, as the comparator makes it (so it adds to the
       saw, not against it); a square some 4 dB over the saw (measured) */
    wa.wPul = Q[P_A_PULSE] ? -0.9f : 0.0f;
    wb.wSaw = Q[P_B_SAW] ? 1.0f : 0.0f;
    wb.wTri = Q[P_B_TRI] ? 1.0f : 0.0f;
    wb.wPul = Q[P_B_PULSE] ? -0.9f : 0.0f;
    const float steal = 1.0f / (0.0045f * sr);
    const float dkStep = 1.0f / (0.003f * sr);
    const float vcaK = 1.0f - std::exp(-1.0f / (0.0005f * sr));
    auto f4 = [&v, bassKeep](float x, float g, float k) {
        float fb = 0.5f * (v.f[3] + v.ffb);
        v.ffb = v.f[3];
        float u = sat(x * (1.0f + 4.0f * k * bassKeep) - 4.0f * k * fb + 0.06f) - 0.0597f;
        v.f[0] += g * ota(u - v.f[0]);
        v.f[1] += g * ota(v.f[0] - v.f[1]);
        v.f[2] += g * ota(v.f[1] - v.f[2]);
        v.f[3] += g * ota(v.f[2] - v.f[3]);
        return v.f[3];
    };
    float amax = 0.0f, yos[4];
    for (int s = 0; s < CH; s++) {
        for (int i = 0; i < NSM; i++)
            cur[i] += stp[i];
        Env *E[2] = {&v.fe, &v.ae};
        for (int i = 0; i < 2; i++) {
            Env &e = *E[i];
            if (em[i] == 2) {
                e.v += (et[i] - e.v) * ek[i];
                if (e.v >= 1.0f) {
                    e.v = 1.0f;
                    e.st = ES_DEC;
                    ek[i] = 0.0f;
                }
            } else if (em[i] == 1) {
                e.v += (et[i] - e.v) * ek[i];
                if (e.v < e.fl)
                    e.v = e.fl;
            }
        }
        v.aes += (v.ae.v - v.aes) * vcaK;
        float ae = v.aes;
        if (v.fade < 1.0f) {                     /* taken: out on a smooth curve, then the note it was taken for */
            v.fade -= steal;
            if (v.fade <= 0.0f) {
                v.fade = 1.0f;
                v.fe = v.ae = Env();
                v.aes = 0.0f;
                if (v.pend) {
                    v.pend = false;
                    startVoice(v, v.pkey, v.pnote, v.pvel, v.pdet, true);
                    envChunk(v.fe, false, v, &et[0], &ek[0], &em[0]);
                    envChunk(v.ae, true, v, &et[1], &ek[1], &em[1]);
                } else
                    v.key = -1;
                continue;
            }
            float f = v.fade;
            ae *= f * f * (3.0f - 2.0f * f);
        }
        if (v.dk < 1.0f) {                       /* from silence: a soft 3 ms start, whatever the oscillators stand on */
            v.dk = std::min(v.dk + dkStep, 1.0f);
            ae *= v.dk * v.dk * (3.0f - 2.0f * v.dk);
        }
        const float nz = rndF(v.seed);
        const float wm = wmSrc[s] * cur[SM_WMD];
        /* POLY-MOD: the filter envelope and oscillator B (the sample before), each its amount */
        const float pfe = cur[SM_PMF] * v.fe.v, pob = cur[SM_PMO] * 0.5f * (v.lastB + 1.0f), pm = pfe + pob;   /* (B from the bottom up, as measured) */
        float semA = (pmA ? pfe * PM_FE_SEMI + pob * PM_B_SEMI : 0.0f) + (wA ? wm * WM_SEMI : 0.0f);
        float semB = wB ? wm * WM_SEMI : 0.0f;
        float iA = cur[SM_IA] * iso, iB = cur[SM_IB] * iso;
        if (semA != 0.0f)
            iA = std::min(iA * fexp2(clampf(semA, -60.0f, 60.0f) * (1.0f / 12.0f)), 0.45f);
        if (semB != 0.0f)
            iB = std::min(iB * fexp2(clampf(semB, -60.0f, 60.0f) * (1.0f / 12.0f)), 0.45f);
        wa.pw = clampf(cur[SM_PWA] + (pmW ? pm * 0.9f : 0.0f) + (wPA ? wm * 0.45f : 0.0f), 0.002f, 0.985f);
        wb.pw = clampf(cur[SM_PWB] + (wPB ? wm * 0.45f : 0.0f), 0.002f, 0.985f);
        wa.dc = 2.0f * wa.pw - 1.0f;
        wb.dc = 2.0f * wb.pw - 1.0f;
        float oct = cur[SM_CUT] + cur[SM_ENV] * v.fe.v + (pmF ? pfe * 7.0f + pob * 12.0f : 0.0f) + (wF ? wm * 4.0f : 0.0f);
        float hz = std::min(20.0f * fexp2(clampf(oct, -1.5f, 10.6f)), wmax);
        float g = 1.0f - fexp2(-wk * hz * 1.4427f);   /* (measured: both revisions at the same cutoff) */
        float k = kRes * (1.0f + 0.5f * g);
        float ob = 0.0f;
        for (int q = 0; q < os; q++) {
            int wrA = 0, wrB = 0;
            float wdA = 0.0f, wdB = 0.0f;
            ob = v.ob.tick(tab, wb, iB, -1.0f, wrB, wdB);
            float oa = v.oa.tick(tab, wa, iA, sync && wrB ? wdB : -1.0f, wrA, wdA);
            float x = cur[SM_GA] * oa + cur[SM_GB] * ob + (cur[SM_GN] + 2e-5f) * nz;
            float pre = softTAD(x * 0.8f, v.adu);   /* (the mixer runs hot into the filter, as on the hardware) */
            float y = f4(pre * FIN, g, k) * (1.0f / FIN);
            yos[q] = y * (rev12 ? 2.9f : 2.7f);
        }
        float y = os == 4 ? v.os1.down(v.os2.down(yos[0], yos[1]), v.os2.down(yos[2], yos[3]))
                : os == 2 ? v.os1.down(yos[0], yos[1]) : yos[0];
        v.lastB = Q[P_B_LO] ? (wb.wSaw + wb.wTri + std::fabs(wb.wPul) > 0.0f ? ob : 0.0f) : ob;
        float amp = clampf(cur[SM_AMP] * ae, 0.0f, 1.2f);
        amax = std::max(amax, amp);
        /* the VCA: nearly clean (measured: a saw's harmonics do not change with its level, saw and pulse add up as
           they are); only a hot mix rounds off */
        float out = softT(y * OUTD) * (1.0f / OUTD) * amp * cur[SM_PGM];
        float th = (cur[SM_PAN] + 1.0f) * (0.25f * PI);
        Lo[s] += out * std::cos(th) * 1.41421f;
        Ro[s] += out * std::sin(th) * 1.41421f;
    }
    v.amp = amax;
    if (v.ae.st == ES_REL && v.ae.v < 3.2e-4f && !v.pend) {   /* finished */
        v.fe = v.ae = Env();
        v.amp = 0.0f;
        v.aes = 0.0f;
        if (!v.gate)
            v.key = -1;
    }
    for (float &f : v.f)
        f = flushDn(f);
    v.ffb = flushDn(v.ffb);
    v.os1.flush();
    v.os2.flush();
}

/* ------------------------------------------------------------------ render --- */
void Engine::chunk()
{
    std::memset(outL, 0, sizeof outL);
    std::memset(outR, 0, sizeof outR);
    const float dt = (float)CH / sr;
    {   /* the knobs eased */
        const float k = easeOk ? 1.0f - std::exp(-(float)CH / (0.025f * sr)) : 1.0f;
        for (int p = 0; p < NPART; p++)
            for (int i = 0; i < NPARAM; i++)
                ease[p][i] += ((float)prog[p].p[i] - ease[p][i]) * k;
        for (int g = 0; g < NGLOBAL; g++)
            easeG[g] += ((float)G[g] - easeG[g]) * k;
        easeOk = true;
    }
    bool active = false;                         /* nothing sounding for a second: nothing to compute */
    for (auto &v : V)
        if (v.key >= 0 || v.ae.st != ES_IDLE) {
            active = true;
            break;
        }
    quiet = active ? 0 : std::min(quiet + 1, 1 << 20);
    if (quiet > (int)(sr / (float)CH)) {
        std::fill(std::begin(outL), std::end(outL), 0.0f);   /* (silence, not the last chunk again) */
        std::fill(std::begin(outR), std::end(outR), 0.0f);
        meterLvl = 0.0f;
        return;
    }
    for (int p = 0; p < NPART; p++) {
        if (!partOn(p))
            continue;
        const int16_t *Q = prog[p].p;
        /* the LFO: one for the part, as on the hardware; its shapes summed */
        Lfo &L = lfo[p];
        float hz = lfoHz(Q[P_LFO_FREQ]);
        float ph0 = L.ph;
        L.ph += hz * dt;
        L.ph -= std::floor(L.ph);
        int ns = (Q[P_LFO_SAW] ? 1 : 0) + (Q[P_LFO_TRI] ? 1 : 0) + (Q[P_LFO_SQR] ? 1 : 0);
        const float mix = E(p, P_WM_MIX);
        const float atL = Q[P_AT_LFO] ? prV : 0.0f;
        const float init = E(p, P_LFO_INIT);
        const float depth = clampf(init + mwV * (1.0f - init) + atL, 0.0f, 1.0f);
        for (int s = 0; s < CH; s++) {
            float ph = ph0 + hz * dt * (float)s / (float)CH;
            ph -= std::floor(ph);
            float l = 0.0f;
            if (Q[P_LFO_SAW]) l += 2.0f * ph - 1.0f;
            if (Q[P_LFO_TRI]) l += ph < 0.25f ? 4.0f * ph : ph < 0.75f ? 2.0f - 4.0f * ph : 4.0f * ph - 4.0f;
            if (Q[P_LFO_SQR]) l += ph < 0.5f ? 1.0f : -1.0f;
            if (ns > 1) l *= 1.0f / (float)ns;
            if (s == 0) L.out = l;
            wmNoise[p][s] = (1.0f - mix) * l + mix * rndF(noiseSeed);
        }
        float d2 = depth * depth;
        for (auto &v : V)
            if (v.part == p && (v.key >= 0 || v.ae.st != ES_IDLE))
                voiceChunk(v, outL, outR, wmNoise[p], d2);
    }
    float lev = 0.0f;
    const float vol = std::pow(easeG[G_VOLUME] * (1.0f / 127.0f) * 1.27f, 1.3f);
    for (int i = 0; i < CH; i++) {
        float xl = outL[i] * vol, xr = outR[i] * vol;
        dcL = xl - dcxL + dcK * dcL;
        dcR = xr - dcxR + dcK * dcR;
        dcxL = xl;
        dcxR = xr;
        outL[i] = dcL;
        outR[i] = dcR;
        lev = std::max(lev, std::max(std::fabs(dcL), std::fabs(dcR)));
    }
    dcL = flushDn(dcL);
    dcR = flushDn(dcR);
    aout.process(outL, outR, CH, true);
    if (aout.tookNaN()) {                        /* a NaN somewhere upstream: clear what holds it */
        for (auto &v : V) {
            std::memset(v.f, 0, sizeof v.f);
            v.ffb = v.adu = v.lastB = 0.0f;
            v.os1 = HalfBand();
            v.os2 = HalfBand();
            v.oa.r.clear();
            v.ob.r.clear();
        }
        dcL = dcR = dcxL = dcxR = 0.0f;
    }
    meterLvl = std::max(lev, meterLvl * 0.97f);
}

void Engine::render(float *L, float *R, int n)
{
    for (int i = 0; i < n; i++) {
        if (gpos >= CH) {
            chunk();
            gpos = 0;
        }
        L[i] = outL[gpos];
        R[i] = outR[gpos];
        gpos++;
    }
}
} // namespace p10
