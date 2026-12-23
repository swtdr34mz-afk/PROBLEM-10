/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROBLEM 10) */
/* The editor: PROBLEM 10's front panel, drawn at 1960 x 560 and scaled to the window (drag the corner). The panel
 * follows the Prophet-10's: POLY-MOD, LFO and WHEEL-MOD on the left, the oscillators and the mixer, the filter with
 * its envelope, the amplifier; below them glide and unison and the programmer. PROBLEM 10's own: the VOICES block
 * (5 / 10, SINGLE / LAYER / SPLIT, which part the panel edits, the split point), and the program's name in a display.
 * Black powder coat, walnut cheeks, everything that lights in amber. */
#pragma once
#include "TipsText.h"
#include "ManualText.h"
#include "PluginProcessor.h"
#include "ui/Look.h"
#include "SectionZoom.h"
#include "SwtdWelcome.h"

namespace swtdkeep { struct Face { juce::Image img; float scale = 0; }; }   /* the panel's picture, kept between windows */

class Problem10Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1960, H = 560;
    explicit Problem10Panel(Problem10Processor &);
    ~Problem10Panel() override;
    void paint(juce::Graphics &) override;

    Problem10Processor &proc;
    szoom::Sharp sharp;
    std::vector<szoom::Section> zoomSections();

    struct Live {
        virtual ~Live() = default;
        virtual void poll() = 0;
    };
    /* a control touched: its name and value on the displays for a moment */
    void touch(const juce::String &label, juce::RangedAudioParameter *p);
    void message(const juce::String &m);
    juce::String segText(bool dots[3]) const;
    juce::String nameLine() const;
    juce::String infoLine() const;
    void programMenu(juce::Rectangle<int> screen);
    void stepProgram(int d);
    void writeDialog();

private:
    void timerCallback() override;
    void build();
    void paintBackground(juce::Graphics &, float sc);
    void paintBackgroundRaw(juce::Graphics &, float sc);

    struct Legend {
        juce::String text;
        juce::Rectangle<float> r;
        float size;
        int icon = -1;                           /* a wave symbol instead of text */
    };
    struct Frame {
        juce::Rectangle<float> r;
        juce::String title;
    };
    std::vector<Legend> legends;
    std::vector<Frame> frames;
    std::vector<juce::Rectangle<float>> groupLines;   /* the thin brackets under SHAPE / DESTINATION groups */
    std::vector<juce::Point<float>> played;          /* (the knobs turned most: their wear) */

    juce::String shownLabel, shownValue, msg;
    swtd::ParamWatch watch;                      /* (MIDI learn, host automation: shown as if turned by hand) */
    double shownAt = -10.0;
    juce::Image sheen;
    float sheenDensity = 0.0f;
    p10ui::Look look;
    std::vector<std::unique_ptr<juce::Component>> comps;
    std::vector<Live *> live;
    juce::Image background;
    juce::SharedResourcePointer<swtdkeep::Face> keptFace;
    bool keptTried = false;
    float backgroundScale = 0.0f;
    juce::Component::SafePointer<juce::AlertWindow> dialog;
    template <class T, class... A> T *add(A &&...a);
    friend class Problem10Editor;
};

class Problem10Editor : public juce::AudioProcessorEditor
{
public:
    explicit Problem10Editor(Problem10Processor &);
    void resized() override;
    bool sized = false;

private:
    Problem10Processor &proc;
    juce::SharedResourcePointer<p10ui::UiResources> resources;   // (before the panel: freed after it)
    Problem10Panel panel;
    szoom::Driver zoom{*this, panel, (float)Problem10Panel::W, (float)Problem10Panel::H, p10ui::col::legend, p10ui::col::legend, &panel.sharp};
    swtd::Tips tips{this, "problem10", kTips};
    swtd::ValueEntry values{this, tips};
    swtd::HelpButton help{"problem10"};
    std::unique_ptr<welcome::Card> welcomeCard;
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Problem10Editor)
};
