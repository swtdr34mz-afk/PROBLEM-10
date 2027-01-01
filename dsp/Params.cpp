#include <cmath>
#include <algorithm>
/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROBLEM 10) */
#include "Params.h"
#include <cstdio>
#include <cstring>

namespace p10
{
namespace
{
const char *const KBD_N[] = {"Off", "Half", "Full"};
const char *const FREV_N[] = {"Rev 1/2", "Rev 3"};
const char *const KEYPRI_N[] = {"Low", "Low Retrig", "Last", "Last Retrig"};
const char *const VOICES_N[] = {"5", "10"};
const char *const MODE_N[] = {"Single", "Layer", "Split"};
const char *const EDIT_N[] = {"A", "B"};
const char *const QUAL_N[] = {"Eco", "High"};
} // namespace

/* the ids never change (saved projects); the defaults are the basic program */
const ParamDef PARAMS[NPARAM] = {
    {"a_freq", "Osc A Frequency", -24, 24, 0, K_SIGNED, nullptr},
    {"a_saw", "Osc A Saw", 0, 1, 1, K_ONOFF, nullptr},
    {"a_pulse", "Osc A Pulse", 0, 1, 0, K_ONOFF, nullptr},
    {"a_pw", "Osc A Pulse Width", 0, 127, 64, K_KNOB, nullptr},
    {"sync", "Osc A Sync", 0, 1, 0, K_ONOFF, nullptr},
    {"b_freq", "Osc B Frequency", -24, 24, 0, K_SIGNED, nullptr},
    {"b_fine", "Osc B Fine", 0, 127, 6, K_KNOB, nullptr},
    {"b_saw", "Osc B Saw", 0, 1, 1, K_ONOFF, nullptr},
    {"b_tri", "Osc B Triangle", 0, 1, 0, K_ONOFF, nullptr},
    {"b_pulse", "Osc B Pulse", 0, 1, 0, K_ONOFF, nullptr},
    {"b_pw", "Osc B Pulse Width", 0, 127, 64, K_KNOB, nullptr},
    {"b_lo", "Osc B Lo Freq", 0, 1, 0, K_ONOFF, nullptr},
    {"b_key", "Osc B Keyboard", 0, 1, 1, K_ONOFF, nullptr},
    {"mix_a", "Mixer Osc A", 0, 127, 127, K_KNOB, nullptr},
    {"mix_b", "Mixer Osc B", 0, 127, 0, K_KNOB, nullptr},
    {"mix_n", "Mixer Noise", 0, 127, 0, K_KNOB, nullptr},
    {"cutoff", "Cutoff", 0, 127, 127, K_KNOB, nullptr},
    {"reso", "Resonance", 0, 127, 0, K_KNOB, nullptr},
    {"envamt", "Filter Env Amount", 0, 127, 0, K_KNOB, nullptr},
    {"kbd", "Filter Keyboard", 0, 2, 0, K_CHOICE, KBD_N},
    {"frev", "Filter Rev", 0, 1, 1, K_CHOICE, FREV_N},
    {"fa", "Filter Attack", 0, 127, 0, K_KNOB, nullptr},
    {"fd", "Filter Decay", 0, 127, 64, K_KNOB, nullptr},
    {"fs", "Filter Sustain", 0, 127, 127, K_KNOB, nullptr},
    {"fr", "Filter Release", 0, 127, 40, K_KNOB, nullptr},
    {"aa", "Amp Attack", 0, 127, 0, K_KNOB, nullptr},
    {"ad", "Amp Decay", 0, 127, 64, K_KNOB, nullptr},
    {"as", "Amp Sustain", 0, 127, 127, K_KNOB, nullptr},
    {"ar", "Amp Release", 0, 127, 40, K_KNOB, nullptr},
    {"pm_fenv", "Poly-Mod Filt Env", 0, 127, 0, K_KNOB, nullptr},
    {"pm_oscb", "Poly-Mod Osc B", 0, 127, 0, K_KNOB, nullptr},
    {"pm_freqa", "Poly-Mod Freq A", 0, 1, 0, K_ONOFF, nullptr},
    {"pm_pwa", "Poly-Mod PW A", 0, 1, 0, K_ONOFF, nullptr},
    {"pm_filt", "Poly-Mod Filter", 0, 1, 0, K_ONOFF, nullptr},
    {"lfo_freq", "LFO Frequency", 0, 127, 64, K_KNOB, nullptr},
    {"lfo_init", "LFO Initial Amount", 0, 127, 0, K_KNOB, nullptr},
    {"lfo_saw", "LFO Saw", 0, 1, 0, K_ONOFF, nullptr},
    {"lfo_tri", "LFO Triangle", 0, 1, 1, K_ONOFF, nullptr},
    {"lfo_sqr", "LFO Square", 0, 1, 0, K_ONOFF, nullptr},
    {"wm_mix", "Wheel-Mod Source Mix", 0, 127, 0, K_KNOB, nullptr},
    {"wm_freqa", "Wheel-Mod Freq A", 0, 1, 1, K_ONOFF, nullptr},
    {"wm_freqb", "Wheel-Mod Freq B", 0, 1, 1, K_ONOFF, nullptr},
    {"wm_pwa", "Wheel-Mod PW A", 0, 1, 0, K_ONOFF, nullptr},
    {"wm_pwb", "Wheel-Mod PW B", 0, 1, 0, K_ONOFF, nullptr},
    {"wm_filt", "Wheel-Mod Filter", 0, 1, 0, K_ONOFF, nullptr},
    {"glide", "Glide Rate", 0, 127, 0, K_KNOB, nullptr},
    {"unison", "Unison", 0, 1, 0, K_ONOFF, nullptr},
    {"uni_voices", "Unison Voices", 1, 10, 5, K_NUM, nullptr},
    {"uni_detune", "Unison Detune", 0, 8, 2, K_NUM, nullptr},
    {"keypri", "Key Priority", 0, NKEYPRI - 1, KP_LOW_R, K_CHOICE, KEYPRI_N},
    {"vintage", "Vintage", 10, 40, 35, K_VINT, nullptr},
    {"vel_filt", "Velocity Filter", 0, 1, 0, K_ONOFF, nullptr},
    {"vel_amp", "Velocity Amp", 0, 1, 0, K_ONOFF, nullptr},
    {"at_filt", "Aftertouch Filter", 0, 1, 0, K_ONOFF, nullptr},
    {"at_lfo", "Aftertouch LFO", 0, 1, 0, K_ONOFF, nullptr},
    {"bend", "Bend Range", 1, 12, 2, K_NUM, nullptr},
    {"pgm_vol", "Program Volume", 0, 127, 100, K_KNOB, nullptr},
};

const ParamDef GLOBALS[NGLOBAL] = {
    {"voices", "Voices", 0, 1, 1, K_CHOICE, VOICES_N},
    {"mode", "Mode", 0, 2, 0, K_CHOICE, MODE_N},
    {"split", "Split Point", 24, 96, 60, K_NOTE, nullptr},
    {"edit", "Edit Part", 0, 1, 0, K_CHOICE, EDIT_N},
    {"tune", "Master Tune", -50, 50, 0, K_SIGNED, nullptr},
    {"release", "Release", 0, 1, 1, K_ONOFF, nullptr},
    {"spread", "Voice Spread", 0, 127, 30, K_KNOB, nullptr},
    {"quality", "Quality", 0, 1, 1, K_CHOICE, QUAL_N},
    {"volume", "Volume", 0, 127, 100, K_KNOB, nullptr},
};

void valueText(const ParamDef &d, int v, char *out, int n)
{
    static const char *const NN[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    switch (d.kind) {
    case K_KNOB: std::snprintf(out, (size_t)n, "%.1f", (double)v * (10.0 / 127.0)); break;
    case K_SIGNED: std::snprintf(out, (size_t)n, "%+d", v); break;
    case K_CHOICE: std::snprintf(out, (size_t)n, "%s", d.choice[v < d.lo ? d.lo : v > d.hi ? d.hi : v]); break;
    case K_ONOFF: std::snprintf(out, (size_t)n, "%s", v ? "On" : "Off"); break;
    case K_NOTE: std::snprintf(out, (size_t)n, "%s%d", NN[((v % 12) + 12) % 12], v / 12 - 2); break;   /* (60: C3) */
    case K_VINT: std::snprintf(out, (size_t)n, "%.1f", (double)v * 0.1); break;
    default: std::snprintf(out, (size_t)n, "%d", v);
    }
}

void programInit(Program &p)
{
    std::memset(&p, 0, sizeof p);
    std::snprintf(p.name, NAME_LEN, "Init Patch");
    for (int i = 0; i < NPARAM; i++)
        p.p[i] = (int16_t)PARAMS[i].def;
    for (auto &c : p.chord)
        c = -1;
    p.mode = 0;
    p.split = 60;
    std::snprintf(p.bName, NAME_LEN, "Init Patch");
    for (int i = 0; i < NPARAM; i++)
        p.b[i] = (int16_t)PARAMS[i].def;
    for (auto &c : p.bChord)
        c = -1;
}

int chordCount(const Program &p)
{
    int n = 0;
    while (n < CHORD_N && p.chord[n] >= 0)
        n++;
    return n;
}
void migrateParams(int16_t *p)
{
    auto c127 = [](double v) { return (int16_t)std::max(0.0, std::min(127.0, std::round(v))); };
    /* PULSE WIDTH: the knob used to narrow a square from its left end; now it is the pulse's share of the cycle */
    p[P_A_PW] = c127(63.5 - 0.45 * p[P_A_PW]);
    p[P_B_PW] = c127(63.5 - 0.45 * p[P_B_PW]);
    /* CUTOFF: the same frequency on the measured curve (and the keyboard now counted from the bottom C) */
    const double kt = p[P_KBD] == 2 ? 1.0 : p[P_KBD] == 1 ? 0.5 : 0.0;
    p[P_CUTOFF] = c127(127.0 * (9.966 * p[P_CUTOFF] / 127.0 + 1.10 - 2.0 * kt) / 9.8);
    /* the ENVELOPES: the same times on the measured tables */
    const bool r12 = p[P_FREV] == 0;
    const int EP[6] = {P_AA, P_AD, P_AR, P_FA, P_FD, P_FR};
    for (int i = 0; i < 6; i++)
        p[EP[i]] = (int16_t)envCarry(i % 3, i < 3, p[EP[i]], r12);
    /* RESONANCE: the same loop gain on the measured curve */
    static const double T[9] = {0.0, 0.113, 0.274, 0.424, 0.635, 0.735, 0.794, 0.823, 1.04};
    const double r = p[P_RESO] / 127.0, old = 1.13 * r * (0.6 + 0.4 * r);
    int best = 0;
    double bd = 1e9;
    for (int v = 0; v < 128; v++) {
        double x = v / 127.0 * 8.0;
        int i = std::min((int)x, 7);
        double d = std::fabs(T[i] + (T[i + 1] - T[i]) * (x - i) - old);
        if (d < bd) { bd = d; best = v; }
    }
    p[P_RESO] = (int16_t)best;
}

} // namespace p10
