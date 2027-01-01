/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROBLEM 10) */
/* PROBLEM 10's engine: a Prophet-5 / Prophet-10 Rev4 in the manner of F1VE (its band-limited oscillators, its 4-pole
 * and half-bands).
 *
 *   voices     5 or 10. With 10: SINGLE (one program, ten voices), LAYER (two programs on every key, five voices
 *              each) or SPLIT (part B under the split point, part A from it up, five voices each)
 *   OSC A      sawtooth and/or pulse, PULSE WIDTH, SYNC (to oscillator B), FREQUENCY in semitones over four octaves
 *   OSC B      sawtooth, triangle and/or pulse, FINE, LO FREQ (an LFO for POLY-MOD), KEYBOARD off (a fixed pitch)
 *   mixer      A, B, white noise
 *   filter     the 4-pole low-pass in two characters: REV 1/2 (the SSM chip: rounder, its resonance juicier, the bass
 *              kept) and REV 3 (the Curtis chip: tighter and brighter, the bass thinning as the resonance comes up);
 *              both sing on their own at full RESONANCE. KEYBOARD off / half / full, ENV AMOUNT. The revision also
 *              sets the envelopes' curve (REV 1/2 snappier)
 *   envelopes  filter and amplifier ADSR, VELOCITY to either, RELEASE (the panel's switch: off, a short release)
 *   POLY-MOD   the filter envelope and oscillator B (at audio rate) to FREQ A (exponential FM), PW A, FILTER
 *   LFO        sawtooth, triangle, square (any together), 0.022..500 Hz, INITIAL AMOUNT
 *   WHEEL-MOD  the LFO into noise (SOURCE MIX), the mod wheel (and the initial amount, aftertouch) its depth, to
 *              FREQ A, FREQ B, PW A, PW B, FILTER
 *   play       GLIDE (polyphonic), UNISON (voices, DETUNE 0..8, KEY PRIORITY) with CHORD MEMORY, VINTAGE 4..1 (each
 *              voice its own tuning, cutoff and envelope times, a wander), VOICE SPREAD
 *
 * The engine renders in chunks of 16 samples (the modulation's rate); notes land on the next chunk. All calls from the
 * audio thread. */
#pragma once
#include "Dsp.h"
#include "AnalogOut.h"
#include "Params.h"

namespace p10
{
constexpr int MAXV = 10, CH = 16, NKEYS = 32, NPART = 2;
enum { SM_GA, SM_GB, SM_GN, SM_CUT, SM_ENV, SM_PMF, SM_PMO, SM_WMD, SM_AMP, SM_PGM, SM_PAN, SM_IA, SM_IB, SM_PWA,
       SM_PWB, NSM };

class Engine
{
public:
    Engine();
    void prepare(double sampleRate);
    void setProgram(int part, const Program &p);
    const Program &program(int part) const { return prog[part & 1]; }
    void setParam(int part, int p, int v);
    void setGlobal(int g, int v);
    int global(int g) const { return G[g]; }

    void noteOn(int note, float vel);            /* vel 0..1 */
    void noteOff(int note);
    void setMpe(bool on) { mpe = on; }
    void noteChannel(int ch) { noteCh = ch >= 0 && ch <= 16 ? ch : 0; }
    void mpeBend(int ch, float v);               /* -1..1 (48 semitones) */
    void mpePressure(int ch, float v);
    void mpeSlide(int ch, float v);
    void sustain(bool on);
    void bend(float v) { bendV = v; }            /* -1..1 */
    void modWheel(float v) { mwV = v; }          /* 0..1 */
    void pressure(float v) { prV = v; }
    void allOff();
    void panic();
    /* UNISON pressed with keys held: CHORD MEMORY for the part (one key or none: cleared) */
    void storeChord(int part, const int *notes, int n);

    void render(float *L, float *R, int n);

    /* for the editor and the tests */
    int voicesSounding() const;
    float voiceLevel(int v) const { return v >= 0 && v < MAXV ? V[v].amp : 0.0f; }
    int voicePart(int v) const { return V[v].part; }
    int voiceNote(int v) const { return V[v].note; }
    long voiceStarts(int v) const { return V[v].starts; }
    float lfoValue(int part) const { return lfo[part & 1].out; }
    float meter() const { return meterLvl; }
    /* which voices a part plays on: [first, first + count) */
    void pool(int part, int &first, int &count) const;

private:
    struct Env {
        float v = 0.0f;
        float fl = -1.0f;                        /* (decay, release: the level it stops at - it aims past it) */
        uint8_t st = 0;
    };
    enum { ES_IDLE, ES_ATT, ES_DEC, ES_REL };
    struct Voice {
        int part = 0, note = -1, key = -1, ch = 0;
        long starts = 0;
        bool gate = false, sus = false;
        float vel = 0.0f, uniDet = 0.0f;
        float p = 60.0f, t = 60.0f, gr = 0.0f;   /* pitch now, where it glides to, the glide's speed */
        Osc oa, ob;
        Env fe, ae;
        float f[4] = {}, ffb = 0.0f, adu = 0.0f;
        HalfBand os1, os2;
        float sm[NSM] = {};
        bool smOk = false;
        float vt[4] = {};                        /* VINTAGE: osc A, osc B (cents), cutoff (semitones), env times */
        float dr1 = 0, dr2 = 0, dt1 = 0, dt2 = 0;
        int drn = 0;
        uint32_t seed = 1, age = 0;
        float fade = 1.0f, amp = 0.0f;
        float dk = 1.0f, aes = 0.0f;     /* (aes: the VCA's own slew, rounding every corner of the envelope) */                 /* a note from silence: fades in over 3 ms, so it never starts on a corner */
        int pnote = -1, pkey = -1;
        float pvel = 0.0f, pdet = 0.0f;
        bool pend = false;
        float lastB = 0.0f;
        float mbend = 0.0f, mpress = 0.0f, mslide = 0.0f;
        int idx = 0;
    };
    struct Lfo {
        float ph = 0.0f, out = 0.0f;
    };
    struct Part {                                /* the keys a part holds, in order (UNISON's priority) */
        int8_t keys[NKEYS];
        float vel[NKEYS];
        int n = 0;
        int uniNote = -1;
    };

    Program prog[NPART];
    int G[NGLOBAL] = {};
    Voice V[MAXV];
    Part parts[NPART];
    Lfo lfo[NPART];
    float sr = 44100.0f;
    const float *tab = nullptr;
    uint32_t ageN = 0, noiseSeed = 0x2545F491u;
    float bendV = 0, mwV = 0, prV = 0;
    bool mpe = false;
    int noteCh = 0;
    float chBend[17] = {}, chPress[17] = {}, chSlide[17] = {};
    bool susOn = false;
    float lastPitch[NPART] = {60.0f, 60.0f};
    uint8_t noteParts[128] = {};
    /* the knobs eased (25 ms): a knob turned in steps, a program changed, automation at a big buffer - no zipper, no
       click; the switches change at once */
    float ease[NPART][NPARAM] = {}, easeG[NGLOBAL] = {};
    bool easeOk = false;
    int quiet = 0;                               /* (chunks of silence: past a second nothing is rendered) */
    float E(int part, int p) const { return ease[part][p] * (1.0f / 127.0f); }                 /* (which parts a key went to: its release follows it) */
    float outL[CH] = {}, outR[CH] = {};
    int gpos = CH;
    float dcL = 0, dcR = 0, dcxL = 0, dcxR = 0, dcK = 0.999f;
    float meterLvl = 0.0f;
    float wmNoise[NPART][CH] = {};
    swtdout::AnalogOut aout;

    bool partOn(int part) const;
    void keyPart(int part, int note, float vel, bool down);
    void playNote(int part, int note, float vel);
    void stopNote(int part, int note);
    int findVoice(int part, int note);
    void startVoice(Voice &v, int key, int note, float vel, float det, bool retrig);
    void releaseVoice(Voice &v);
    void unisonUpdate(int part, bool newKey);
    void envChunk(Env &e, bool amp, const Voice &v, float *tgt, float *k, int *mode);
    void voiceChunk(Voice &v, float *Lo, float *Ro, const float *wmSrc, float wmDepth);
    void chunk();
};
} // namespace p10
