/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROBLEM 10) */
#include "Presets.h"
#include <cstdio>
#include <initializer_list>
#include <utility>

namespace p10
{
Program FACTORY[NFACTORY];

static void make(Program &p, const char *name, std::initializer_list<std::pair<int, int>> v)
{
    programInit(p);
    std::snprintf(p.name, NAME_LEN, "%s", name);
    for (auto &kv : v)
        p.p[kv.first] = (int16_t)kv.second;
}

void makeFactory()
{
    make(FACTORY[0], "Init Patch", {});
    /* the poly the instrument is known for: two saws a hair apart, the filter half-open and moving with the keys,
       a slow attack on the filter, the brass bloom; the wheel brings vibrato */
    make(FACTORY[1], "SIGNATURE Poly", {
        {P_A_SAW, 1}, {P_B_SAW, 1}, {P_B_FINE, 11}, {P_B_FREQ, 0}, {P_MIX_A, 127}, {P_MIX_B, 112}, {P_MIX_N, 6},
        {P_CUTOFF, 52}, {P_RESO, 18}, {P_ENVAMT, 60}, {P_KBD, KB_HALF}, {P_FREV, 1},
        {P_FA, 50}, {P_FD, 103}, {P_FS, 48}, {P_FR, 95}, {P_AA, 26}, {P_AD, 88}, {P_AS, 112}, {P_AR, 78},
        {P_LFO_FREQ, 58}, {P_LFO_TRI, 1}, {P_LFO_INIT, 0}, {P_WM_FREQA, 1}, {P_WM_FREQB, 1},
        {P_VEL_FILT, 1}, {P_VINTAGE, 30}, {P_PGM_VOL, 100}});
    /* a wide, creamy pad: the SSM filter, pulse and saw against a saw a fifth up and slightly off, the LFO slowly
       sweeping the pulse width all the time, long swells */
    make(FACTORY[2], "SIGNATURE Pad", {
        {P_A_SAW, 1}, {P_A_PULSE, 1}, {P_A_PW, 44}, {P_B_SAW, 1}, {P_B_FREQ, 7}, {P_B_FINE, 9}, {P_MIX_A, 120},
        {P_MIX_B, 78}, {P_MIX_N, 10}, {P_CUTOFF, 48}, {P_RESO, 26}, {P_ENVAMT, 34}, {P_KBD, KB_HALF}, {P_FREV, 0},
        {P_FA, 83}, {P_FD, 126}, {P_FS, 70}, {P_FR, 127}, {P_AA, 76}, {P_AD, 92}, {P_AS, 127}, {P_AR, 98},
        {P_LFO_FREQ, 26}, {P_LFO_TRI, 1}, {P_LFO_INIT, 30}, {P_WM_FREQA, 0}, {P_WM_FREQB, 0}, {P_WM_PWA, 1},
        {P_VINTAGE, 25}, {P_PGM_VOL, 96}});
    /* a bass with bite: saw and square into the SSM filter, oscillator B an octave down, the filter envelope
       also nudging oscillator A's pitch through POLY-MOD for the attack's click, full keyboard tracking */
    make(FACTORY[3], "SIGNATURE Bass", {
        {P_A_SAW, 1}, {P_A_PULSE, 1}, {P_A_PW, 36}, {P_B_SAW, 1}, {P_B_FREQ, -12}, {P_B_FINE, 4}, {P_MIX_A, 127},
        {P_MIX_B, 104}, {P_MIX_N, 8}, {P_CUTOFF, 19}, {P_RESO, 40}, {P_ENVAMT, 70}, {P_KBD, KB_FULL}, {P_FREV, 0},
        {P_FA, 21}, {P_FD, 88}, {P_FS, 22}, {P_FR, 85}, {P_AA, 8}, {P_AD, 77}, {P_AS, 104}, {P_AR, 67},
        {P_PM_FENV, 14}, {P_PM_FREQA, 1}, {P_VEL_FILT, 1}, {P_VINTAGE, 34}, {P_PGM_VOL, 104}});
}
} // namespace p10
