/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROBLEM 10) */
/* PROBLEM 10's engine, without JUCE: g++ -O2 -std=c++17 -Idsp tests/engine_tests.cpp dsp/Engine.cpp dsp/Params.cpp */
#include "Engine.h"
#include "Presets.h"
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
using namespace p10;

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); fails++; } } while (0)

struct Run {
    std::unique_ptr<Engine> e{new Engine()};
    std::vector<float> L, R;
    Run() { e->prepare(48000.0); }
    float go(float sec, bool *bad = nullptr)     /* the peak over that long */
    {
        int n = (int)(sec * 48000.0f);
        L.assign((size_t)n, 0.0f);
        R.assign((size_t)n, 0.0f);
        e->render(L.data(), R.data(), n);
        float pk = 0.0f;
        for (int i = 0; i < n; i++) {
            if (!std::isfinite(L[i]) || !std::isfinite(R[i])) { if (bad) *bad = true; }
            pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i])));
        }
        return pk;
    }
    float rms(float sec)
    {
        go(sec);
        double s = 0;
        for (float x : L) s += (double)x * x;
        return (float)std::sqrt(s / (double)L.size());
    }
    int voicesOf(int part) const
    {
        int n = 0;
        for (int i = 0; i < MAXV; i++)
            if (e->voiceNote(i) >= 0 && e->voicePart(i) == part && e->voiceLevel(i) > 0.0f) n++;
        return n;
    }
};

/* the frequency by zero crossings */
static float freqOf(const std::vector<float> &x)
{
    int c = 0, first = -1, last = -1;
    for (size_t i = 1; i < x.size(); i++)
        if (x[i - 1] < 0.0f && x[i] >= 0.0f) { if (first < 0) first = (int)i; last = (int)i; c++; }
    return c > 1 ? (float)(c - 1) * 48000.0f / (float)(last - first) : 0.0f;
}

int main()
{
    { /* the basic program sounds, finite, never past -3 dBFS even with ten keys and full resonance */
        Run r;
        r.e->setParam(0, P_RESO, 127);
        r.e->setParam(0, P_MIX_B, 127);
        r.e->setParam(0, P_MIX_N, 127);
        for (int k = 0; k < 10; k++) r.e->noteOn(36 + k * 5, 1.0f);
        bool bad = false;
        float pk = r.go(1.0f, &bad);
        CHECK(!bad, "not finite");
        CHECK(pk > 0.05f, "silent %.3f", pk);
        CHECK(pk <= 0.7080f, "past -3 dBFS: %.3f", pk);
    }
    { /* the init sounds at the right pitch (A440 is note 69) */
        Run r;
        r.e->noteOn(69, 0.8f);
        r.go(0.2f);
        r.go(0.5f);
        float f = freqOf(r.L);
        CHECK(std::fabs(f - 440.0f) < 6.0f, "pitch %.1f", f);
    }
    { /* release at maximum: a second after the key, the note still sounds */
        Run r;
        r.e->setParam(0, P_AR, 127);
        r.e->noteOn(60, 1.0f);
        r.go(0.3f);
        r.e->noteOff(60);
        r.go(1.0f);
        float lv = r.rms(0.1f);
        CHECK(lv > 0.003f, "release max gone after 1 s: %.5f", lv);
    }
    { /* RELEASE switch off: the note stops quickly */
        Run r;
        r.e->setParam(0, P_AR, 127);
        r.e->setGlobal(G_RELEASE, 0);
        r.e->noteOn(60, 1.0f);
        r.go(0.3f);
        r.e->noteOff(60);
        r.go(0.2f);
        CHECK(r.rms(0.1f) < 1e-4f, "release off still sounds");
    }
    { /* 5 voices: a sixth key takes a voice; 10 voices SINGLE: ten at once */
        Run r;
        r.e->setGlobal(G_VOICES, 0);
        for (int k = 0; k < 6; k++) r.e->noteOn(48 + k * 2, 1.0f);
        r.go(0.2f);
        CHECK(r.voicesOf(0) <= 5, "5-voice mode plays %d", r.voicesOf(0));
        Run t;
        for (int k = 0; k < 10; k++) t.e->noteOn(48 + k * 2, 1.0f);
        t.go(0.2f);
        CHECK(t.voicesOf(0) == 10, "10 voices: %d", t.voicesOf(0));
    }
    { /* SPLIT starts at C3 (60): below to part B, from it up to part A */
        CHECK(GLOBALS[G_SPLIT].def == 60, "split default %d", GLOBALS[G_SPLIT].def);
        Run r;
        r.e->setGlobal(G_MODE, MO_SPLIT);
        r.e->noteOn(48, 1.0f);
        r.e->noteOn(72, 1.0f);
        r.go(0.1f);
        CHECK(r.voicesOf(1) == 1 && r.voicesOf(0) == 1, "split A %d B %d", r.voicesOf(0), r.voicesOf(1));
        r.e->noteOff(48);
        r.e->noteOff(72);
        r.e->setGlobal(G_SPLIT, 40);
        r.go(1.0f);
        r.e->noteOn(48, 1.0f);
        r.go(0.1f);
        CHECK(r.voicesOf(0) == 1 && r.voicesOf(1) == 0, "moved split");
    }
    { /* LAYER: one key, both parts; six keys never take more than five voices a part */
        Run r;
        r.e->setGlobal(G_MODE, MO_LAYER);
        r.e->noteOn(60, 1.0f);
        r.go(0.1f);
        CHECK(r.voicesOf(0) == 1 && r.voicesOf(1) == 1, "layer A %d B %d", r.voicesOf(0), r.voicesOf(1));
        for (int k = 1; k < 7; k++) r.e->noteOn(60 + k, 1.0f);
        r.go(0.1f);
        int f, c;
        r.e->pool(1, f, c);
        CHECK(f == 5 && c == 5, "pool B %d %d", f, c);
        CHECK(r.voicesOf(0) <= 5 && r.voicesOf(1) <= 5, "layer counts %d %d", r.voicesOf(0), r.voicesOf(1));
    }
    { /* LAYER with 5 voices is SINGLE */
        Run r;
        r.e->setGlobal(G_VOICES, 0);
        r.e->setGlobal(G_MODE, MO_LAYER);
        r.e->noteOn(60, 1.0f);
        r.go(0.1f);
        CHECK(r.voicesOf(1) == 0, "5 voices layered");
    }
    { /* UNISON: one key, all its voices; CHORD MEMORY spreads them over the chord */
        Run r;
        r.e->setParam(0, P_UNISON, 1);
        r.e->setParam(0, P_UNI_VOICES, 10);
        r.e->noteOn(60, 1.0f);
        r.go(0.1f);
        CHECK(r.voicesOf(0) == 10, "unison %d", r.voicesOf(0));
        r.e->noteOff(60);
        r.go(1.0f);
        int ch[3] = {60, 64, 67};
        r.e->storeChord(0, ch, 3);
        CHECK(chordCount(r.e->program(0)) == 3, "chord %d", chordCount(r.e->program(0)));
        r.e->noteOn(50, 1.0f);
        r.go(0.1f);
        bool has54 = false;
        for (int i = 0; i < MAXV; i++) if (r.e->voiceNote(i) == 54) has54 = true;
        CHECK(has54, "chord memory");
    }
    { /* both filters sing on their own at full resonance (the oscillators off) */
        for (int rev = 0; rev < 2; rev++) {
            Run r;
            r.e->setParam(0, P_FREV, rev);
            r.e->setParam(0, P_MIX_A, 0);
            r.e->setParam(0, P_CUTOFF, 70);
            r.e->setParam(0, P_RESO, 127);
            r.e->noteOn(60, 1.0f);
            r.go(1.0f);
            float lv = r.rms(0.2f);
            CHECK(lv > 0.01f, "rev %d does not self-oscillate: %.4f", rev, lv);
        }
    }
    { /* the two revisions sound different */
        float a[2];
        for (int rev = 0; rev < 2; rev++) {
            Run r;
            r.e->setParam(0, P_FREV, rev);
            r.e->setParam(0, P_CUTOFF, 60);
            r.e->setParam(0, P_RESO, 80);
            r.e->noteOn(40, 1.0f);
            r.go(0.3f);
            a[rev] = r.rms(0.3f);
        }
        CHECK(std::fabs(a[0] - a[1]) > 0.002f, "revisions alike %.4f %.4f", a[0], a[1]);
    }
    { /* the worst of it: POLY-MOD from oscillator B at LO FREQ and audio, wheel full of noise - finite, under -3 dBFS */
        for (int lo = 0; lo < 2; lo++) {
            Run r;
            Engine &e = *r.e;
            e.setParam(0, P_B_LO, lo);
            e.setParam(0, P_B_TRI, 1);
            e.setParam(0, P_B_PULSE, 1);
            e.setParam(0, P_A_PULSE, 1);
            e.setParam(0, P_SYNC, 1);
            e.setParam(0, P_PM_OSCB, 127);
            e.setParam(0, P_PM_FENV, 127);
            e.setParam(0, P_PM_FREQA, 1);
            e.setParam(0, P_PM_PWA, 1);
            e.setParam(0, P_PM_FILT, 1);
            e.setParam(0, P_ENVAMT, 127);
            e.setParam(0, P_RESO, 127);
            e.setParam(0, P_WM_MIX, 127);
            e.setParam(0, P_WM_FILT, 1);
            e.setParam(0, P_WM_PWB, 1);
            e.modWheel(1.0f);
            e.bend(1.0f);
            for (int k = 0; k < 10; k++) e.noteOn(24 + k * 9, 1.0f);
            bool bad = false;
            float pk = r.go(1.5f, &bad);
            CHECK(!bad && pk <= 0.7080f, "lo %d: bad %d peak %.3f", lo, (int)bad, pk);
        }
    }
    { /* oscillator B's keyboard off: the same pitch whichever key */
        Run r;
        r.e->setParam(0, P_MIX_A, 0);
        r.e->setParam(0, P_MIX_B, 127);
        r.e->setParam(0, P_B_KEY, 0);
        r.e->setParam(0, P_B_FINE, 0);
        r.e->noteOn(40, 1.0f);
        r.go(0.2f);
        r.go(0.4f);
        float f1 = freqOf(r.L);
        r.e->noteOff(40);
        r.e->noteOn(80, 1.0f);
        r.go(0.3f);
        r.go(0.4f);
        float f2 = freqOf(r.L);
        CHECK(std::fabs(f1 - f2) < 3.0f && std::fabs(f1 - 261.6f) < 6.0f, "keyboard off %.1f %.1f", f1, f2);
    }
    { /* LAYER of the two SIGNATURE sounds, a 4-note chord: under the limiter (it crackled when riding the gain) */
        makeFactory();
        Run r;
        r.e->setProgram(0, FACTORY[1]);
        r.e->setProgram(1, FACTORY[2]);
        r.e->setGlobal(G_MODE, MO_LAYER);
        for (int k : {57, 60, 64, 67}) r.e->noteOn(k, 0.85f);
        float pk = r.go(3.0f);
        CHECK(pk < 0.66f, "layer chord at the limiter: %.3f", pk);
    }
    { /* the knobs are eased (25 ms): a jump of the cutoff knob reaches the filter as a glide, not a step */
        Run r;
        r.e->setParam(0, P_CUTOFF, 20);
        r.e->noteOn(48, 1.0f);
        r.go(0.3f);
        float before = r.rms(0.02f);
        r.e->setParam(0, P_CUTOFF, 120);
        float first = r.rms(0.003f), later = (r.go(0.2f), r.rms(0.02f));
        CHECK(first < before + (later - before) * 0.5f, "cutoff jumped at once: %.4f %.4f %.4f", before, first, later);
    }
    { /* keys held while UNISON is switched and the program changes: after the keys are let go nothing hangs */
        Run r;
        r.e->noteOn(60, 1.0f);
        r.e->noteOn(64, 1.0f);
        r.go(0.1f);
        r.e->setParam(0, P_UNISON, 1);
        r.e->noteOn(67, 1.0f);
        r.go(0.1f);
        r.e->setParam(0, P_UNISON, 0);
        makeFactory();
        r.e->setProgram(0, FACTORY[3]);
        r.go(0.1f);
        for (int k : {60, 64, 67}) r.e->noteOff(k);
        r.e->setParam(0, P_AR, 0);
        r.go(2.0f);
        CHECK(r.e->voicesSounding() == 0, "hanging voices: %d", r.e->voicesSounding());
    }
    { /* reported: notes click at their start, more with the filter open. A note from silence and a note
         retriggered in its release start without a corner: the high band of the first 5 ms stays below
         that of the sounding note */
        auto hb = [](const std::vector<float> &x, size_t a, size_t n) {
            double m = 0;
            for (size_t i = a + 4; i < a + n; i++)
                m = std::max(m, std::fabs((double)x[i] - 4 * x[i - 1] + 6 * x[i - 2] - 4 * x[i - 3] + x[i - 4]));
            return m;
        };
        for (int cut : {80, 100, 127}) {
            Run r;
            makeFactory();
            r.e->setProgram(0, FACTORY[0]);
            r.e->setParam(0, P_CUTOFF, cut);
            r.e->setParam(0, P_AA, 0);
            r.go(1.5f);
            r.e->noteOn(48, 0.9f);
            r.go(0.3f);
            double on = hb(r.L, 0, 240), steady = hb(r.L, 4800, 4800);
            r.e->noteOff(48);
            r.go(0.05f);
            r.e->noteOn(48, 0.9f);
            r.go(0.1f);
            double re = hb(r.L, 0, 240);
            CHECK(on < 0.002 && on < steady + 1e-4, "cutoff %d: click at the start %.4f (note %.4f)", cut, on, steady);
            CHECK(re < steady + 2e-4, "cutoff %d: click on retrigger %.4f (note %.4f)", cut, re, steady);
        }
    }
    { /* measured on a Prophet-10 (2027): the pulse width knob is the pulse's share of the cycle - at 0 the pulse all
         but vanishes, in the middle it is a square; a pulse added to the saw makes it louder (they add, not cancel) */
        auto level = [](int saw, int pulse, int pw) {
            Run r;
            r.e->setParam(0, P_A_SAW, saw);
            r.e->setParam(0, P_A_PULSE, pulse);
            r.e->setParam(0, P_A_PW, pw);
            r.e->noteOn(48, 1.0f);
            r.go(0.3f);
            return 20.0f * std::log10(r.rms(0.3f) + 1e-9f);
        };
        float needle = level(0, 1, 0), square = level(0, 1, 64), saw = level(1, 0, 64), both = level(1, 1, 64);
        CHECK(needle < square - 20.0f, "pulse width 0 should all but vanish: %.1f vs square %.1f dB", needle, square);
        CHECK(square > saw + 2.0f && square < saw + 6.0f, "the square some 4 dB over the saw: %.1f / %.1f", square, saw);
        CHECK(both > square + 1.0f, "saw and pulse add up: %.1f vs pulse %.1f", both, square);
    }
    { /* measured: release at 0 is over at once, release at the top still sounds seconds later */
        auto after = [](int rel, float t) {
            Run r;
            r.e->setParam(0, P_AR, rel);
            r.e->noteOn(48, 1.0f);
            float on = r.rms(0.3f);
            r.e->noteOff(48);
            r.go(t);
            return 20.0f * std::log10(r.rms(0.05f) / on + 1e-9f);
        };
        float shortR = after(0, 0.04f), longR = after(127, 3.0f);
        CHECK(shortR < -40.0f, "release at 0 still sounding: %.1f dB", shortR);
        CHECK(longR > -30.0f, "release at the top gone after 3 s: %.1f dB", longR);
    }
    { /* nothing plays: nothing to do */
        Run r;
        CHECK(r.go(0.5f) == 0.0f, "silence not silent");
    }
    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
