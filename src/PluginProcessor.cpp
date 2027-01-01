/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROBLEM 10) */
#include "PluginProcessor.h"
#include "SwtdFolder.h"
#include "SwtdPresets.h"
#include "SwtdWelcome.h"

using namespace p10;

namespace
{
juce::String pid(int part, int p) { return part == 0 ? juce::String(PARAMS[p].id) : "B_" + juce::String(PARAMS[p].id); }
}

juce::AudioProcessorValueTreeState::ParameterLayout Problem10Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int part = 0; part < 2; part++)
        for (int p = 0; p < NPARAM; p++) {
            const ParamDef &d = PARAMS[p];
            layout.add(std::make_unique<juce::AudioParameterInt>(
                juce::ParameterID{pid(part, p), 1}, (part ? "B " : "") + juce::String(d.name), d.lo, d.hi, d.def,
                juce::AudioParameterIntAttributes().withStringFromValueFunction([p](int v, int) {
                    char t[32];
                    valueText(PARAMS[p], v, t, sizeof t);
                    return juce::String(t);
                })));
        }
    for (int g = 0; g < NGLOBAL; g++) {
        const ParamDef &d = GLOBALS[g];
        layout.add(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID{d.id, 1}, d.name, d.lo, d.hi, d.def,
            juce::AudioParameterIntAttributes().withStringFromValueFunction([g](int v, int) {
                char t[32];
                valueText(GLOBALS[g], v, t, sizeof t);
                return juce::String(t);
            })));
    }
    return layout;
}

Problem10Processor::Problem10Processor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PROBLEM10", createLayout())
{
    makeFactory();
    for (int part = 0; part < 2; part++)
        for (int p = 0; p < NPARAM; p++)
            params[part][p] = apvts.getParameter(pid(part, p));
    for (int g = 0; g < NGLOBAL; g++)
        gparams[g] = apvts.getParameter(GLOBALS[g].id);
    welcome::firstRun("PROBLEM10", false);   /* (a new plugin: everyone gets the welcome card once) */
    loadUserPrograms();
    for (int part = 0; part < 2; part++)
        applyProgram(part, FACTORY[part == 0 ? 1 : 2]);   /* (A: the poly, B: the pad - a layer sounds right away) */
    program[0] = 1;
    program[1] = 2;
}

int Problem10Processor::value(int part, int p) const
{
    auto *q = params[part & 1][p];
    return (int)std::lround(q->convertFrom0to1(q->getValue()));
}
void Problem10Processor::setValue(int part, int p, int v)
{
    auto *q = params[part & 1][p];
    v = juce::jlimit(PARAMS[p].lo, PARAMS[p].hi, v);
    q->beginChangeGesture();
    q->setValueNotifyingHost(q->convertTo0to1((float)v));
    q->endChangeGesture();
}
int Problem10Processor::gvalue(int g) const
{
    auto *q = gparams[g];
    return (int)std::lround(q->convertFrom0to1(q->getValue()));
}
void Problem10Processor::setGlobal(int g, int v)
{
    auto *q = gparams[g];
    v = juce::jlimit(GLOBALS[g].lo, GLOBALS[g].hi, v);
    q->beginChangeGesture();
    q->setValueNotifyingHost(q->convertTo0to1((float)v));
    q->endChangeGesture();
}

void Problem10Processor::command(Cmd c, int v)
{
    int s1, n1, s2, n2;
    fifo.prepareToWrite(1, s1, n1, s2, n2);
    if (n1 > 0)
        cmds[(size_t)s1] = {(int)c, v};
    fifo.finishedWrite(n1);
}

/* ---------------------------------------------------------------- programs --- */
const Program &Problem10Processor::storedProgram(int index) const
{
    if (index >= NFACTORY && index - NFACTORY < (int)userPrograms.size())
        return userPrograms[(size_t)(index - NFACTORY)];
    return FACTORY[juce::jlimit(0, NFACTORY - 1, index)];
}

void Problem10Processor::applyProgram(int part, const Program &p)
{
    {
        juce::SpinLock::ScopedLockType lock(progLock);
        live[part & 1] = p;
    }
    chordPending.store(part & 1);
    for (int i = 0; i < NPARAM; i++)
        setValue(part, i, p.p[i]);
}

void Problem10Processor::applyLayer(const Program &p)
{
    setGlobal(G_MODE, p.mode);
    if (p.mode == 0)
        return;
    setGlobal(G_VOICES, 1);                      /* (layer and split need the ten voices) */
    setGlobal(G_SPLIT, p.split);
    programInit(layerB);
    std::memcpy(layerB.name, p.bName, sizeof layerB.name);
    std::memcpy(layerB.p, p.b, sizeof layerB.p);
    std::memcpy(layerB.chord, p.bChord, sizeof layerB.chord);
    applyProgram(1, layerB);
    bFromLayer = true;
}

void Problem10Processor::setCurrentProgram(int index)
{
    if (index < 0 || index >= programCount())
        return;
    int part = editPart();
    program[part] = index;
    applyProgram(part, storedProgram(index));
    if (part == 0)
        applyLayer(storedProgram(index));
    else
        bFromLayer = false;
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

const juce::String Problem10Processor::getProgramName(int index)
{
    if (index < 0 || index >= programCount())
        return {};
    return juce::String(storedProgram(index).name);
}

juce::String Problem10Processor::programName(int part) const
{
    juce::SpinLock::ScopedLockType lock(progLock);
    return juce::String(live[part & 1].name);
}
void Problem10Processor::setProgramName(int part, const juce::String &n)
{
    juce::SpinLock::ScopedLockType lock(progLock);
    std::snprintf(live[part & 1].name, NAME_LEN, "%s", n.substring(0, NAME_LEN - 1).toRawUTF8());
}

Program Problem10Processor::currentProgram(int part) const
{
    Program p;
    {
        juce::SpinLock::ScopedLockType lock(progLock);
        p = live[part & 1];
    }
    for (int i = 0; i < NPARAM; i++)
        p.p[i] = (int16_t)value(part, i);
    p.mode = 0;
    if (part == 0 && gvalue(G_VOICES) == 1 && gvalue(G_MODE) != 0) {   /* A carries the layer/split with B in it */
        p.mode = (int8_t)gvalue(G_MODE);
        p.split = (int8_t)gvalue(G_SPLIT);
        juce::SpinLock::ScopedLockType lock(progLock);
        std::memcpy(p.bName, live[1].name, sizeof p.bName);
        std::memcpy(p.bChord, live[1].chord, sizeof p.bChord);
        for (int i = 0; i < NPARAM; i++)
            p.b[i] = (int16_t)value(1, i);
    }
    return p;
}

bool Problem10Processor::edited(int part) const
{
    const Program &s = (part & 1) && bFromLayer ? layerB : const_cast<Problem10Processor *>(this)->storedProgram(program[part & 1]);
    if (!(part & 1)) {                           /* A: its layer/split counts too */
        int m = gvalue(G_VOICES) == 1 ? gvalue(G_MODE) : 0;
        if (m != s.mode || (m != 0 && gvalue(G_SPLIT) != s.split))
            return true;
    }
    for (int i = 0; i < NPARAM; i++)
        if (value(part, i) != s.p[i])
            return true;
    return false;
}

juce::File Problem10Processor::programFolder() { return swtd::folder::of("PROBLEM 10").getChildFile("Programs"); }

void Problem10Processor::programToXml(const Program &p, juce::XmlElement &x)
{
    x.setAttribute("name", juce::String(p.name));
    x.setAttribute("calib", CALIB);
    for (int i = 0; i < NPARAM; i++)
        x.setAttribute(PARAMS[i].id, p.p[i]);
    juce::StringArray c;
    for (int i = 0; i < chordCount(p); i++)
        c.add(juce::String(p.chord[i]));
    x.setAttribute("chord", c.joinIntoString(","));
    x.setAttribute("mode", p.mode == 1 ? "Layer" : p.mode == 2 ? "Split" : "Single");
    if (p.mode != 0) {                           /* the second program inside */
        x.setAttribute("split", p.split);
        auto *bx = x.createNewChildElement("B");
        bx->setAttribute("name", juce::String(p.bName));
        for (int i = 0; i < NPARAM; i++)
            bx->setAttribute(PARAMS[i].id, p.b[i]);
        juce::StringArray bc;
        for (int i = 0; i < CHORD_N && p.bChord[i] >= 0; i++)
            bc.add(juce::String(p.bChord[i]));
        bx->setAttribute("chord", bc.joinIntoString(","));
    }
}

bool Problem10Processor::programFromXml(const juce::XmlElement &x, Program &p)
{
    programInit(p);
    std::snprintf(p.name, NAME_LEN, "%s", x.getStringAttribute("name", "Program").substring(0, NAME_LEN - 1).toRawUTF8());
    for (int i = 0; i < NPARAM; i++)   /* (a parameter the file lacks keeps the basic program's value) */
        p.p[i] = (int16_t)juce::jlimit(PARAMS[i].lo, PARAMS[i].hi, x.getIntAttribute(PARAMS[i].id, PARAMS[i].def));
    auto c = juce::StringArray::fromTokens(x.getStringAttribute("chord"), ",", "");
    for (int i = 0; i < juce::jmin(c.size(), CHORD_N); i++)
        p.chord[i] = (int8_t)juce::jlimit(0, 127, c[i].getIntValue());
    if (x.getIntAttribute("calib", 1) < CALIB) {   /* (made before the Prophet-10 measurement) */
        migrateParams(p.p);
        migrateParams(p.b);
    }
    juce::String m = x.getStringAttribute("mode", "Single");   /* (older files: SINGLE) */
    p.mode = (int8_t)(m == "Layer" ? 1 : m == "Split" ? 2 : 0);
    auto *bx = x.getChildByName("B");
    if (p.mode != 0 && bx != nullptr) {
        p.split = (int8_t)juce::jlimit(24, 96, x.getIntAttribute("split", 60));
        std::snprintf(p.bName, NAME_LEN, "%s", bx->getStringAttribute("name", "Program").substring(0, NAME_LEN - 1).toRawUTF8());
        for (int i = 0; i < NPARAM; i++)
            p.b[i] = (int16_t)juce::jlimit(PARAMS[i].lo, PARAMS[i].hi, bx->getIntAttribute(PARAMS[i].id, PARAMS[i].def));
        auto bc = juce::StringArray::fromTokens(bx->getStringAttribute("chord"), ",", "");
        for (int i = 0; i < juce::jmin(bc.size(), CHORD_N); i++)
            p.bChord[i] = (int8_t)juce::jlimit(0, 127, bc[i].getIntValue());
    } else
        p.mode = 0;
    return true;
}

void Problem10Processor::loadUserPrograms()
{
    userPrograms.clear();
    userCategories.clear();
    userFiles.clear();
    for (auto &e : swtd::presets::scan(programFolder(), "*.p10")) {
        if (auto x = juce::XmlDocument::parse(e.file)) {
            Program p;
            if (programFromXml(*x, p)) {
                userPrograms.push_back(p);
                userCategories.push_back(e.category);
                userFiles.push_back(e.file);
            }
        }
    }
}

int Problem10Processor::writeProgram(int part, const juce::String &name)
{
    Program p = currentProgram(part);
    std::snprintf(p.name, NAME_LEN, "%s", name.substring(0, NAME_LEN - 1).toRawUTF8());
    auto dir = programFolder();
    dir.createDirectory();
    juce::XmlElement x("PROBLEM10PROGRAM");
    programToXml(p, x);
    auto f = dir.getChildFile(juce::File::createLegalFileName(name.isEmpty() ? "Program" : name) + ".p10");
    if (!x.writeTo(f))
        return -1;
    setProgramName(part, name);
    loadUserPrograms();
    for (size_t i = 0; i < userFiles.size(); i++)
        if (userFiles[i] == f) {
            program[part & 1] = NFACTORY + (int)i;
            break;
        }
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
    return program[part & 1];
}

/* ------------------------------------------------------------------- audio --- */
bool Problem10Processor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void Problem10Processor::prepareToPlay(double sampleRate, int)
{
    uiMidi.reset(sampleRate);
    engine.prepare(sampleRate);
    sentAny = false;
    chordPending.store(2);
    clearHeld();
}

void Problem10Processor::clearHeld()
{
    for (bool &h : held)
        h = false;
    nHeld = 0;
    for (int &c : mpeHeld)
        c = 0;
}

void Problem10Processor::handleMidi(const juce::MidiMessage &m)
{
    if (midiLearn.handle(m, *this, mpeOn && m.getChannel() >= 2))
        return;
    const int ch = m.getChannel();
    /* MPE switches itself on: the controller's MPE message, or notes held on two member channels at once */
    if (ch >= 1 && ch <= 16) {
        if (m.isController()) {
            const int c = m.getControllerNumber(), v = m.getControllerValue();
            if (c == 101) mpeRpn[ch][0] = v;
            else if (c == 100) mpeRpn[ch][1] = v;
            else if (c == 6 && ch == 1 && mpeRpn[1][0] == 0 && mpeRpn[1][1] == 6) mpeOn = v > 0;
        } else if (ch >= 2 && m.isNoteOn()) {
            for (int c = 2; c <= 16; c++) if (c != ch && mpeHeld[c] > 0) mpeOn = true;
            mpeHeld[ch]++;
        } else if (ch >= 2 && m.isNoteOff() && mpeHeld[ch] > 0) mpeHeld[ch]--;
    }
    const bool member = mpeOn.load() && ch >= 2;
    engine.setMpe(mpeOn.load());
    if (m.isNoteOn()) {
        int n = m.getNoteNumber();
        if (!held[n]) { held[n] = true; nHeld++; }
        engine.noteChannel(ch);
        engine.noteOn(n, m.getFloatVelocity());
        engine.noteChannel(0);
    } else if (m.isNoteOff()) {
        int n = m.getNoteNumber();
        if (held[n]) { held[n] = false; nHeld--; }
        engine.noteOff(n);
    } else if (m.isPitchWheel()) {
        float v = (float)(m.getPitchWheelValue() - 8192) / 8192.0f;
        if (member) engine.mpeBend(ch, v); else engine.bend(v);
    } else if (m.isChannelPressure()) {
        float v = (float)m.getChannelPressureValue() / 127.0f;
        if (member) engine.mpePressure(ch, v); else engine.pressure(v);
    } else if (m.isAftertouch())
        engine.pressure((float)m.getAfterTouchValue() / 127.0f);
    else if (m.isSustainPedalOn() || m.isSustainPedalOff())
        engine.sustain(m.isSustainPedalOn());
    else if (m.isController()) {
        int cc = m.getControllerNumber();
        float v = (float)m.getControllerValue() / 127.0f;
        if (cc == 74 && member) { engine.mpeSlide(ch, v); return; }
        switch (cc) {
        case 1: engine.modWheel(v); break;
        case 120: engine.panic(); clearHeld(); break;
        case 123: engine.allOff(); clearHeld(); break;
        case 121: engine.bend(0.0f); engine.modWheel(0.0f); engine.pressure(0.0f); engine.sustain(false); break;
        default: break;
        }
    } else if (m.isAllNotesOff() || m.isAllSoundOff()) {
        engine.allOff();
        clearHeld();
    }
}

void Problem10Processor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    /* the parameters into the engine (only what changed) */
    for (int g = 0; g < NGLOBAL; g++) {
        int v = gvalue(g);
        if (!sentAny || v != sentG[g]) {
            engine.setGlobal(g, v);
            sentG[g] = v;
        }
    }
    int cp = chordPending.exchange(-1);
    if (cp >= 0) {                               /* a program loaded: its chord memory into the engine */
        juce::SpinLock::ScopedTryLockType lock(progLock);
        if (lock.isLocked()) {
            for (int part = 0; part < 2; part++)
                if (cp == 2 || cp == part) {
                    Program p = engine.program(part);
                    std::memcpy(p.chord, live[part].chord, sizeof p.chord);
                    engine.setProgram(part, p);
                }
        } else
            chordPending.store(cp);
    }
    for (int part = 0; part < 2; part++)
        for (int p = 0; p < NPARAM; p++) {
            int v = value(part, p);
            if (!sentAny || v != sent[part][p]) {
                engine.setParam(part, p, v);
                sent[part][p] = (int16_t)v;
            }
        }
    sentAny = true;
    /* the panel's commands */
    {
        int s1, n1, s2, n2;
        fifo.prepareToRead(fifo.getNumReady(), s1, n1, s2, n2);
        auto run = [&](const Command &c) {
            if (c.c == C_PANIC) {
                engine.panic();
                clearHeld();
            } else if (c.c == C_CHORD) {             /* UNISON pressed with keys held: the chord into the edited part */
                int notes[CHORD_N], k = 0;
                for (int i = 0; i < 128 && k < CHORD_N; i++)
                    if (held[i]) notes[k++] = i;
                int part = c.v & 1;
                engine.storeChord(part, notes, k);
                juce::SpinLock::ScopedTryLockType lock(progLock);
                if (lock.isLocked())
                    std::memcpy(live[part].chord, engine.program(part).chord, sizeof live[part].chord);
            }
        };
        for (int i = 0; i < n1; i++) run(cmds[(size_t)(s1 + i)]);
        for (int i = 0; i < n2; i++) run(cmds[(size_t)(s2 + i)]);
        fifo.finishedRead(n1 + n2);
    }
    /* the editor's keys */
    uiMidi.removeNextBlockOfMessages(midi, n);
    keyboardState.processNextMidiBuffer(midi, 0, n, true);
    buffer.clear();
    float *L = buffer.getWritePointer(0), *R = buffer.getWritePointer(1);
    int pos = 0;
    for (const auto meta : midi) {
        int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > pos) {
            engine.render(L + pos, R + pos, at - pos);
            pos = at;
        }
        handleMidi(meta.getMessage());
    }
    if (n > pos)
        engine.render(L + pos, R + pos, n - pos);
    for (int i = 0; i < MAXV; i++) {
        voiceLevel[i].store(engine.voiceLevel(i));
        voicePart[i].store(engine.voicePart(i));
    }
    lfoNow[0].store(engine.lfoValue(0));
    lfoNow[1].store(engine.lfoValue(1));
    meter.store(engine.meter());
    keysHeld.store(nHeld);
    chordSize[0].store(chordCount(engine.program(0)));
    chordSize[1].store(chordCount(engine.program(1)));
}

/* ------------------------------------------------------------------- state --- */
void Problem10Processor::getStateInformation(juce::MemoryBlock &destData)
{
    auto state = apvts.copyState();
    for (int part = 0; part < 2; part++) {
        Program p = currentProgram(part);
        {
            juce::SpinLock::ScopedLockType lock(progLock);
            std::memcpy(p.chord, live[part].chord, sizeof p.chord);
        }
        juce::String pre = part ? "b_" : "a_";
        state.setProperty(pre + "name", juce::String(p.name), nullptr);
        juce::StringArray c;
        for (int i = 0; i < chordCount(p); i++)
            c.add(juce::String(p.chord[i]));
        state.setProperty(pre + "chord", c.joinIntoString(","), nullptr);
        state.setProperty(pre + "program", program[part], nullptr);
    }
    state.setProperty("bFromLayer", bFromLayer, nullptr);
    state.setProperty("calib", CALIB, nullptr);
    state.setProperty("uiScale", uiScale.load(), nullptr);
    state.setProperty("uiScaleSet", uiScaleSet.load(), nullptr);
    state.setProperty("mpe", mpeOn.load(), nullptr);
    midiLearn.save(state, *this);
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void Problem10Processor::setStateInformation(const void *data, int sizeInBytes)
{
    auto xml = getXmlFromBinary(data, sizeInBytes);
    if (!xml || !xml->hasTagName(apvts.state.getType()))
        return;
    auto state = juce::ValueTree::fromXml(*xml);
    apvts.replaceState(state);
    if ((int)state.getProperty("calib", 1) < CALIB)   /* a project saved before the Prophet-10 measurement: as it sounded */
        for (int part = 0; part < 2; part++) {
            int16_t q[NPARAM];
            for (int i = 0; i < NPARAM; i++)
                q[i] = (int16_t)value(part, i);
            migrateParams(q);
            for (int i : {(int)P_A_PW, (int)P_B_PW, (int)P_CUTOFF, (int)P_RESO, (int)P_AA, (int)P_AD, (int)P_AR, (int)P_FA, (int)P_FD, (int)P_FR})
                setValue(part, i, q[i]);
        }
    for (int part = 0; part < 2; part++) {
        juce::String pre = part ? "b_" : "a_";
        juce::SpinLock::ScopedLockType lock(progLock);
        std::snprintf(live[part].name, NAME_LEN, "%s", state.getProperty(pre + "name", "Program").toString().substring(0, NAME_LEN - 1).toRawUTF8());
        for (auto &c : live[part].chord)
            c = -1;
        auto c = juce::StringArray::fromTokens(state.getProperty(pre + "chord").toString(), ",", "");
        for (int i = 0; i < juce::jmin(c.size(), CHORD_N); i++)
            live[part].chord[i] = (int8_t)juce::jlimit(0, 127, c[i].getIntValue());
        program[part] = juce::jlimit(0, juce::jmax(0, programCount() - 1), (int)state.getProperty(pre + "program", part ? 2 : 1));
    }
    chordPending.store(2);
    bFromLayer = (bool)state.getProperty("bFromLayer", false);
    if (bFromLayer) {                            /* B as it came with A's program: what it is now counts as unedited */
        juce::SpinLock::ScopedLockType lock(progLock);
        layerB = live[1];
        for (int i = 0; i < NPARAM; i++)
            layerB.p[i] = (int16_t)value(1, i);
    }
    if (state.hasProperty("uiScale")) {
        uiScale.store((float)state.getProperty("uiScale"));
        uiScaleSet.store((bool)state.getProperty("uiScaleSet", true));
    }
    mpeOn.store((bool)state.getProperty("mpe", false));
    midiLearn.load(state, *this);
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new Problem10Processor(); }
