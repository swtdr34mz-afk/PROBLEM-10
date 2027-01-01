/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROBLEM 10) */
/* PROBLEM 10's parameters: a program laid out as the front panel of a Prophet-5 / Prophet-10 Rev4 (its User's Guide,
 * chapter 2), the knobs 0..127 (the panel's 0..10), the switches on/off.
 *
 * Two programs play at once with 10 voices in LAYER or SPLIT (part A and part B, five voices each); the rest is
 * global: VOICES, MODE, SPLIT POINT, which part the panel edits, MASTER TUNE, RELEASE, VOICE SPREAD, QUALITY. */
#pragma once
#include <cstdint>

namespace p10
{
enum KeyPri { KP_LOW, KP_LOW_R, KP_LAST, KP_LAST_R, NKEYPRI };
enum Kbd { KB_OFF, KB_HALF, KB_FULL };
enum Mode { MO_SINGLE, MO_LAYER, MO_SPLIT };

/* one program (a part) */
enum Param {
    /* OSCILLATOR A */
    P_A_FREQ, P_A_SAW, P_A_PULSE, P_A_PW, P_SYNC,
    /* OSCILLATOR B */
    P_B_FREQ, P_B_FINE, P_B_SAW, P_B_TRI, P_B_PULSE, P_B_PW, P_B_LO, P_B_KEY,
    /* MIXER */
    P_MIX_A, P_MIX_B, P_MIX_N,
    /* FILTER */
    P_CUTOFF, P_RESO, P_ENVAMT, P_KBD, P_FREV,
    /* FILTER ENVELOPE, AMPLIFIER */
    P_FA, P_FD, P_FS, P_FR, P_AA, P_AD, P_AS, P_AR,
    /* POLY-MOD */
    P_PM_FENV, P_PM_OSCB, P_PM_FREQA, P_PM_PWA, P_PM_FILT,
    /* LFO */
    P_LFO_FREQ, P_LFO_INIT, P_LFO_SAW, P_LFO_TRI, P_LFO_SQR,
    /* WHEEL-MOD */
    P_WM_MIX, P_WM_FREQA, P_WM_FREQB, P_WM_PWA, P_WM_PWB, P_WM_FILT,
    /* GLIDE, UNISON, VINTAGE, VELOCITY, AFTERTOUCH, the rest */
    P_GLIDE, P_UNISON, P_UNI_VOICES, P_UNI_DETUNE, P_KEYPRI, P_VINTAGE,
    P_VEL_FILT, P_VEL_AMP, P_AT_FILT, P_AT_LFO, P_BEND, P_PGM_VOL,
    NPARAM
};

/* global (not in a program) */
enum Global { G_VOICES, G_MODE, G_SPLIT, G_EDIT, G_TUNE, G_RELEASE, G_SPREAD, G_QUALITY, G_VOLUME, NGLOBAL };

enum Kind : uint8_t {
    K_KNOB,    /* 0..127 shown as the panel's 0.0..10.0 */
    K_NUM,     /* a number as it is */
    K_SIGNED,  /* with its sign */
    K_CHOICE,
    K_ONOFF,
    K_NOTE,    /* C3, F#4 */
    K_VINT     /* 10..40 shown 1.0..4.0 */
};

struct ParamDef {
    const char *id;       /* the host's id (stable: saved projects) */
    const char *name;
    int lo, hi, def;
    Kind kind;
    const char *const *choice;
};
extern const ParamDef PARAMS[NPARAM];
extern const ParamDef GLOBALS[NGLOBAL];

void valueText(const ParamDef &d, int v, char *out, int n);

constexpr int NAME_LEN = 20, CHORD_N = 10;
struct Program {
    char name[NAME_LEN];
    int16_t p[NPARAM];
    int8_t chord[CHORD_N];                /* CHORD MEMORY: the notes over the lowest (-1: none) */
    /* LAYER / SPLIT belong to the program, as on the Prophet-10: the mode, the split point and the second
       program (B) travel with it; a program written as SINGLE switches a layer off when loaded */
    int8_t mode;                          /* 0 single, 1 layer, 2 split */
    int8_t split;
    char bName[NAME_LEN];
    int16_t b[NPARAM];
    int8_t bChord[CHORD_N];
};
void programInit(Program &p);
/* a program made before the Prophet-10 measurement (2027): PULSE WIDTH, CUTOFF, RESONANCE and the envelopes moved
   over to the measured knob curves, so the old program sounds as it did */
constexpr int CALIB = 2;
void migrateParams(int16_t *p);
int envCarry(int stage, bool amp, int v, bool rev12);   /* (in Engine.cpp, beside the tables) */              /* the basic program: oscillator A's sawtooth, the filter open */
int chordCount(const Program &p);
} // namespace p10
