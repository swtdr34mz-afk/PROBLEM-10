/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROBLEM 10) */
/* PROBLEM 10 as a plugin (VST3, AU on the Mac, LV2 on Linux) and a standalone app: the engine (dsp/Engine.h), the
 * parameters of both parts and the global ones for the host (automation, saved with the project), the factory programs
 * and the player's own as the host's programs (a program loads into the part the panel edits), MIDI in (notes,
 * velocity, aftertouch, bend, mod wheel, sustain, MPE), the plugin's own MIDI learn. */
#pragma once
#include <array>
#include <atomic>
#include <vector>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "Presets.h"
#include "SwtdMidiLearn.h"

class Problem10Processor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    std::shared_ptr<void> uiKeep;                /* (the editor's drawn parts, freed with the last window) */
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }

    Problem10Processor();
    ~Problem10Processor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "PROBLEM 10"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 18.0; }

    /* the host sees a fixed number of program slots (VST3 hosts size the list once) */
    static constexpr int HOST_PROGRAMS = 1024;
    int getNumPrograms() override { return wrapperType == wrapperType_VST3 ? juce::jmax(HOST_PROGRAMS, programCount()) : programCount(); }
    int programCount() const { return p10::NFACTORY + (int)userPrograms.size(); }
    int getCurrentProgram() override { return program[editPart()]; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::RangedAudioParameter *param(int part, int p) const { return params[part & 1][p]; }
    juce::RangedAudioParameter *gparam(int g) const { return gparams[g]; }
    int value(int part, int p) const;
    void setValue(int part, int p, int v);
    int gvalue(int g) const;
    void setGlobal(int g, int v);
    int editPart() const { return gvalue(p10::G_EDIT) & 1; }

    /* the panel's commands to the engine (any thread; done at the next block) */
    enum Cmd { C_CHORD, C_PANIC };
    void command(Cmd c, int v = 0);

    /* what the engine shows */
    std::atomic<float> voiceLevel[p10::MAXV] = {};
    std::atomic<int> voicePart[p10::MAXV] = {};
    std::atomic<float> lfoNow[2] = {}, meter{0.0f};
    std::atomic<int> keysHeld{0}, chordSize[2] = {};
    juce::MidiKeyboardState keyboardState;
    juce::MidiMessageCollector uiMidi;
    std::atomic<float> uiScale{0.9f};
    std::atomic<bool> uiScaleSet{false};
    std::atomic<bool> mpeOn{false};

    /* the programs: names, chords (the engine's live copy); the player's own in Documents/swtdr34mz/PROBLEM 10 */
    juce::String programName(int part) const;
    void setProgramName(int part, const juce::String &);
    p10::Program currentProgram(int part) const;
    std::vector<p10::Program> userPrograms;
    std::vector<juce::String> userCategories;
    std::vector<juce::File> userFiles;
    static juce::File programFolder();
    static void programToXml(const p10::Program &p, juce::XmlElement &x);
    static bool programFromXml(const juce::XmlElement &x, p10::Program &p);
    void loadUserPrograms();
    int writeProgram(int part, const juce::String &name);   /* the part as it is, saved: its program number */
    bool edited(int part) const;

private:
    p10::Engine engine;
    juce::RangedAudioParameter *params[2][p10::NPARAM] = {};
    juce::RangedAudioParameter *gparams[p10::NGLOBAL] = {};
    int16_t sent[2][p10::NPARAM] = {};
    int sentG[p10::NGLOBAL] = {};
    bool sentAny = false;
    int program[2] = {0, 0};
    bool held[128] = {};
    int nHeld = 0;
    int mpeHeld[17] = {}, mpeRpn[17][2] = {};
    mutable juce::SpinLock progLock;
    p10::Program live[2];                         /* (names and chords) */
    std::atomic<int> chordPending{-1};
    struct Command { int c, v; };
    juce::AbstractFifo fifo{64};
    std::array<Command, 64> cmds;

    void handleMidi(const juce::MidiMessage &m);
    void clearHeld();
    void applyProgram(int part, const p10::Program &p);
    void applyLayer(const p10::Program &p);    /* a program loaded into A: its mode, split and B with it */
    bool bFromLayer = false;                    /* B came with A's layer/split program (compare edits with layerB) */
    p10::Program layerB;
    const p10::Program &storedProgram(int index) const;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Problem10Processor)
};
