/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PROBLEM 10) */
#include "PluginEditor.h"
#include "SwtdMidiLearn.h"
#include "WindowSize.h"
#include "ui/Render.h"
#include "ui/LcdFont.h"
#include "../common/SwtdPicture.h"

using namespace p10ui;
using namespace p10;
using Panel = Problem10Panel;

namespace
{
constexpr float KD = 62.0f;                      /* a knob's size (with its scale) */
constexpr float KS = 50.0f;                      /* a small one's */
constexpr float BW = 34.0f, BH = 25.0f;          /* a button's face */
constexpr float LS = 11.5f;                      /* the legends' size */
constexpr double SHOW_FOR = 1.6;                 /* a touched control's value on the displays: seconds */
/* the rows: each section's frame from its top, 120 high; the controls' middle 56 below the top */
constexpr float T1 = 40.0f, T2 = 184.0f, T3 = 328.0f, FH = 120.0f, CY = 56.0f;

bool hostMenu(juce::Component &c, const juce::MouseEvent &e, juce::RangedAudioParameter *p)
{
    if (!e.mods.isPopupMenu())
        return false;
    if (p)
        swtd::MidiLearn::showMenuFor(c, p);       /* MIDI Learn / Forget MIDI, then the host's menu */
    return true;
}
} // namespace

/* ------------------------------------------------------------------------------- a knob --- */
class Knob : public juce::Component, public Panel::Live
{
public:
    using Target = std::function<juce::RangedAudioParameter *()>;
    Knob(Panel &p, Target t, juce::String lbl) : panel(p), target(std::move(t)), label(std::move(lbl)) {}

    /* its scale and its body are printed and rendered with the panel (REEVES' knob: its shadow falls past its bounds);
       here only its line */
    void paint(juce::Graphics &g) override
    {
        rvart::knobPointer(g, capOf(getLocalBounds().toFloat()), juce::jlimit(0.0f, 1.0f, shownPos), 2.4f / juce::MathConstants<float>::pi,
                           rvart::BLACK, 1 + getX() * 7 + getY() * 131);
    }
    static juce::Rectangle<float> capOf(juce::Rectangle<float> r)
    {
        float d = juce::jmin(r.getWidth(), r.getHeight()) * 0.70f;
        return r.withSizeKeepingCentre(d, d);
    }
    bool isBipolar()
    {
        auto *ip = dynamic_cast<juce::AudioParameterInt *>(target());
        return ip != nullptr && ip->getRange().getStart() < 0;
    }
    void poll() override
    {
        auto *p = target();
        float pos = p ? p->getValue() : 0.0f;
        if (pos != shownPos) {
            shownPos = pos;
            repaint();
        }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        rightClick = hostMenu(*this, e, target());
        if (rightClick)
            return;
        startY = e.position.y;
        if (auto *p = target()) {
            startV = p->getValue();
            p->beginChangeGesture();
            panel.touch(label, p);
        }
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (rightClick || e.mods.isPopupMenu())
            return;
        auto *p = dynamic_cast<juce::AudioParameterInt *>(target());
        if (!p)
            return;
        float dy = startY - e.position.y;
        bool fine = e.mods.isShiftDown();
        int lo = p->getRange().getStart(), hi = p->getRange().getEnd(), range = hi - lo;
        if (range <= 60) {                       /* a few values: a step every so many pixels */
            float px = juce::jlimit(3.0f, 18.0f, 200.0f / (float)juce::jmax(1, range)) * (fine ? 3.0f : 1.0f);
            int v0 = (int)std::lround(p->convertFrom0to1(startV));
            int raw = v0 + (int)std::lround(dy / px);
            if (raw > hi || raw < lo)            /* past an end: the way back starts right there */
                startY = e.position.y + (float)((raw > hi ? hi : lo) - v0) * px;
            set(p, juce::jlimit(lo, hi, raw));
        } else {                                 /* many: the travel in 220 pixels (fine: 900) */
            float span = fine ? 900.0f : 220.0f, v = startV + dy / span;
            if (v > 1.0f || v < 0.0f)
                startY = e.position.y + ((v > 1.0f ? 1.0f : 0.0f) - startV) * span;
            set(p, (int)std::lround(p->convertFrom0to1(juce::jlimit(0.0f, 1.0f, v))));
        }
        panel.touch(label, p);
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        if (rightClick) {
            rightClick = false;
            return;
        }
        if (auto *p = target())
            p->endChangeGesture();
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        int d = w.deltaY > 0 ? 1 : w.deltaY < 0 ? -1 : 0;
        auto *p = dynamic_cast<juce::AudioParameterInt *>(target());
        if (d == 0 || !p)
            return;
        p->beginChangeGesture();
        set(p, juce::jlimit(p->getRange().getStart(), p->getRange().getEnd(), p->get() + d));
        p->endChangeGesture();
        panel.touch(label, p);
    }
    void mouseDoubleClick(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu())
            return;
        if (auto *p = target()) {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->getDefaultValue());
            p->endChangeGesture();
            panel.touch(label, p);
        }
    }
    swtd::Found tip()
    {
        swtd::Found f;
        f.param = target();
        f.label = label;
        return f;
    }

private:
    void set(juce::RangedAudioParameter *p, int v) { p->setValueNotifyingHost(p->convertTo0to1((float)v)); }
    Panel &panel;
    Target target;
    juce::String label;
    float shownPos = -1.0f, startY = 0.0f, startV = 0.0f;
    bool rightClick = false;
};

/* ------------------------------------------------------------------------------ a button --- */
class Btn : public juce::Component, public Panel::Live
{
public:
    Btn(std::function<void()> press, std::function<bool()> on, juce::String lbl)
        : onPress(std::move(press)), isOn(std::move(on)), label(std::move(lbl))
    {
        setRepaintsOnMouseActivity(true);
    }
    std::function<juce::RangedAudioParameter *()> param;
    void paint(juce::Graphics &g) override
    {
        float sc = g.getInternalContext().getPhysicalPixelScaleFactor();
        int k = (lit ? 1 : 0) | (down ? 2 : 0) | (isMouseOver() ? 4 : 0);
        auto r = getLocalBounds().toFloat();
        auto face = r.withSizeKeepingCentre(BW, BH);
        if (sc != cacheScale) {
            for (auto &c : cache)
                c = juce::Image();
            cacheScale = sc;
        }
        if (cache[k].isNull()) {
            cache[k] = swtd::picture(juce::Image::ARGB, juce::jmax(1, (int)std::ceil(r.getWidth() * sc)), juce::jmax(1, (int)std::ceil(r.getHeight() * sc)), true);
            juce::Graphics cg(cache[k]);
            cg.addTransform(juce::AffineTransform::scale(sc));
            const int seed = getX() * 31 + getY() * 17;   /* (no two keys sit exactly alike) */
            juce::Random rnd(seed);
            float ang = (rnd.nextFloat() - 0.5f) * 0.026f, ox = (rnd.nextFloat() - 0.5f) * 0.7f, oy = (rnd.nextFloat() - 0.5f) * 0.6f;
            cg.addTransform(juce::AffineTransform::rotation(ang, face.getCentreX(), face.getCentreY()).translated(ox, oy));
            drawButton(cg, face, lit, down, isMouseOver());
            drawButtonWear(cg, face.withTrimmedBottom(2.4f).reduced(1.0f), lit, seed);
        }
        g.drawImage(cache[k], r, juce::RectanglePlacement::stretchToFit);
    }
    bool hitTest(int x, int y) override
    {
        return getLocalBounds().toFloat().withSizeKeepingCentre(BW + 8.0f, BH + 8.0f).contains((float)x, (float)y);
    }
    void poll() override
    {
        bool l = isOn ? isOn() : false;
        if (l != lit) {
            lit = l;
            repaint();
        }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (hostMenu(*this, e, param ? param() : nullptr))
            return;
        down = true;
        repaint();
        if (onPress)
            onPress();
        poll();
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        if (down) {
            down = false;
            repaint();
        }
    }
    swtd::Found tip()
    {
        swtd::Found f;
        f.param = param ? param() : nullptr;
        f.label = label;
        return f;
    }

private:
    std::function<void()> onPress;
    std::function<bool()> isOn;
    juce::String label;
    bool lit = false, down = false;
    juce::Image cache[8];
    float cacheScale = 0.0f;
};

/* ------------------------------------------------------------------------------- an LED --- */
/* ------------------------------ smoked glass over a display: one look for the name and the number --- */
static void glassOver(juce::Graphics &g, juce::Rectangle<float> r)
{
    using namespace juce;
    /* the glass: a soft reflection without edges, lighter at the top, the frame's shadow at the bottom */
    ColourGradient rf(Colours::white.withAlpha(0.07f), r.getX(), r.getY(), Colours::white.withAlpha(0.0f), r.getX(), r.getCentreY(), false);
    g.setGradientFill(rf);
    g.fillRoundedRectangle(r, 3.0f);
    ColourGradient lamp(Colours::white.withAlpha(0.05f), r.getX() + r.getWidth() * 0.18f, r.getY(), Colours::white.withAlpha(0.0f),
                r.getX() + r.getWidth() * 0.45f, r.getBottom(), false);
    g.setGradientFill(lamp);
    g.fillRoundedRectangle(r, 3.0f);
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.0f), r.getX(), r.getBottom() - 8.0f, Colours::black.withAlpha(0.5f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 3.0f);
    g.setColour(Colours::black);
    g.drawRoundedRectangle(r, 3.0f, 1.2f);
    g.setColour(Colours::white.withAlpha(0.08f));
    g.drawRoundedRectangle(r.reduced(1.2f), 2.5f, 0.6f);
}

class Led : public juce::Component, public Panel::Live
{
public:
    explicit Led(std::function<bool()> on) : isOn(std::move(on)) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics &g) override { drawLed(g, getLocalBounds().toFloat().getCentre(), 6.5f, lit ? 1.0f : 0.0f); }
    void poll() override
    {
        bool l = isOn();
        if (l != lit) {
            lit = l;
            repaint();
        }
    }

private:
    std::function<bool()> isOn;
    bool lit = false;
};

/* ------------------------------------------------------------- the program's number (7 segments) --- */
class Seg : public juce::Component, public Panel::Live
{
public:
    explicit Seg(Panel &p) : panel(p) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics &g) override
    {
        drawSevenSeg(g, getLocalBounds().toFloat(), text, dots);
        glassOver(g, getLocalBounds().toFloat());
    }
    void poll() override
    {
        bool d[3];
        auto t = panel.segText(d);
        if (t != text || d[0] != dots[0] || d[1] != dots[1] || d[2] != dots[2]) {
            text = t;
            std::copy(d, d + 3, dots);
            repaint();
        }
    }

private:
    Panel &panel;
    juce::String text;
    bool dots[3] = {};
};

/* ---------------------------------------------------- the program's name: amber behind smoked glass --- */
class NameBox : public juce::Component, public Panel::Live
{
public:
    explicit NameBox(Panel &p) : panel(p) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    void paint(juce::Graphics &g) override
    {
        using namespace juce;
        auto r = getLocalBounds().toFloat();
        g.setColour(Colour(0xff050302));
        g.fillRoundedRectangle(r, 3.0f);
        {   /* the glow of what it shows, soft, inside the glass */
            ColourGradient gl(col::oled.withAlpha(0.10f), r.getCentreX(), r.getCentreY(), col::oled.withAlpha(0.0f), r.getRight(), r.getCentreY(), true);
            g.setGradientFill(gl);
            g.fillRoundedRectangle(r.reduced(2.0f), 3.0f);
        }
        /* a 2 x 20 character LCD of the time: 5x8 dot cells, the unlit dots faintly there, no dot quite like its neighbour */
        const int COLS = 20, ROWS = 2;
        auto in = r.reduced(9.0f, 6.0f);
        float px = in.getWidth() / (COLS * 6.0f - 1.0f), py = in.getHeight() / (ROWS * 9.0f - 1.0f);
        float pitch = jmin(px, py);
        float x0 = in.getX() + (in.getWidth() - pitch * (COLS * 6.0f - 1.0f)) * 0.5f;
        float y0 = in.getY() + (in.getHeight() - pitch * (ROWS * 9.0f - 1.0f)) * 0.5f;
        const float dot = pitch * 0.82f;
        auto hash = [](uint32_t v) { v ^= v >> 13; v *= 0x5bd1e995u; v ^= v >> 15; return (float)(v & 1023u) / 1023.0f; };
        for (int row = 0; row < ROWS; row++) {
            String t = row == 0 ? line1 : line2;
            for (int cc = 0; cc < COLS; cc++) {
                juce_wchar ch = cc < t.length() ? t[cc] : ' ';
                if (ch == 0x2026) ch = '.';
                const uint8_t *gl = (ch >= 32 && ch <= 126) ? lcd::FONT[ch - 32] : lcd::FONT[0];
                float cellBright = (row == 0 ? 1.0f : 0.78f) * (0.86f + 0.14f * hash((uint32_t)(row * 97 + cc * 31 + 7)));
                for (int x = 0; x < 5; x++)
                    for (int y = 0; y < 8; y++) {
                        bool on = (gl[x] >> y) & 1;
                        uint32_t id = (uint32_t)((row * COLS + cc) * 64 + x * 8 + y);
                        float h1 = hash(id * 2654435761u), h2 = hash(id * 40503u + 17u);
                        auto d = Rectangle<float>(dot * (0.9f + 0.14f * h2), dot * (0.9f + 0.14f * h1))
                                     .withCentre({x0 + ((float)(cc * 6 + x) + 0.5f) * pitch + (h1 - 0.5f) * pitch * 0.12f,
                                                  y0 + ((float)(row * 9 + y) + 0.5f) * pitch + (h2 - 0.5f) * pitch * 0.12f});
                        if (on) {
                            float lv = cellBright * (0.72f + 0.28f * h1);
                            g.setColour(col::oled.withAlpha(0.20f * lv));          /* the light bleeding into the glass */
                            g.fillEllipse(d.expanded(pitch * 0.45f));
                            g.setColour(col::oled.withMultipliedBrightness(0.80f + 0.20f * lv).withAlpha(0.55f + 0.45f * lv));
                            g.fillRoundedRectangle(d, dot * 0.28f);
                        } else {
                            g.setColour(col::oled.withAlpha(0.035f + 0.03f * h1));  /* the dead dots, just there */
                            g.fillRoundedRectangle(d, dot * 0.28f);
                        }
                    }
            }
        }
        glassOver(g, r);
    }
    void poll() override
    {
        auto a = panel.nameLine(), b = panel.infoLine();
        if (a != line1 || b != line2) {
            line1 = a;
            line2 = b;
            repaint();
        }
    }
    void mouseDown(const juce::MouseEvent &) override { panel.programMenu(getScreenBounds()); }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        if (w.deltaY != 0.0f)
            panel.stepProgram(w.deltaY > 0 ? -1 : 1);
    }

private:
    Panel &panel;
    juce::String line1, line2;
};

/* ========================================================================= the panel === */
template <class T, class... A> T *Panel::add(A &&...a)
{
    auto c = std::make_unique<T>(std::forward<A>(a)...);
    T *raw = c.get();
    addAndMakeVisible(*raw);
    if (auto *l = dynamic_cast<Live *>(raw))
        live.push_back(l);
    comps.push_back(std::move(c));
    return raw;
}

Panel::Problem10Panel(Problem10Processor &p) : proc(p)
{
    setLookAndFeel(&look);
    build();
    for (auto *l : live)
        l->poll();
    startTimerHz(30);
}
Panel::~Problem10Panel()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void Panel::touch(const juce::String &label, juce::RangedAudioParameter *p)
{
    shownLabel = label;
    shownValue = p ? p->getCurrentValueAsText() : juce::String();
    shownAt = juce::Time::getMillisecondCounterHiRes() * 0.001;
}
void Panel::message(const juce::String &m)
{
    msg = m;
    shownLabel.clear();
    shownAt = juce::Time::getMillisecondCounterHiRes() * 0.001;
}

/* the 7 segments: the value of what is touched (a dot where it has one), else the edited part's program number */
juce::String Panel::segText(bool dots[3]) const
{
    dots[0] = dots[1] = dots[2] = false;
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    if (shownLabel.isNotEmpty() && now - shownAt < SHOW_FOR) {
        auto v = shownValue.retainCharacters("-0123456789.");
        if (v.isNotEmpty()) {
            juce::String digits;
            for (int i = 0; i < v.length(); i++) {
                if (v[i] == '.') {
                    if (digits.isNotEmpty())
                        dots[juce::jmin(2, digits.length() - 1)] = true;
                } else
                    digits << v[i];
            }
            if (digits.length() <= 3) {
                int pad = 3 - digits.length();   /* (right-aligned: its dot moves along) */
                if (pad > 0) {
                    bool d2[3] = {false, false, false};
                    for (int i = 0; i < 3 - pad; i++)
                        d2[i + pad] = dots[i];
                    std::copy(d2, d2 + 3, dots);
                }
                return juce::String::repeatedString(" ", pad) + digits;
            }
        }
        return "---";
    }
    return juce::String(proc.getCurrentProgram() + 1).paddedLeft('0', 3);
}

juce::String Panel::nameLine() const
{
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    if (msg.isNotEmpty() && now - shownAt < SHOW_FOR + 0.6)
        return msg;
    if (shownLabel.isNotEmpty() && now - shownAt < SHOW_FOR)
        return shownLabel + "  " + shownValue;
    int part = proc.editPart();
    return juce::String(part ? "B " : "A ") + proc.programName(part) + (proc.edited(part) ? " *" : "");
}
juce::String Panel::infoLine() const
{
    const int v = proc.gvalue(G_VOICES), m = proc.gvalue(G_MODE);
    /* (a 20-character line, like the LCDs of the time: short words, the B program's name fills the rest) */
    juce::String s = v ? "10V" : "5 VOICES";
    if (!v || m == MO_SINGLE) {
        /* UNISON: how many voices stack on each note (the VOICES knob), not only the polyphony */
        const int part = proc.editPart();
        if (proc.value(part, P_UNISON))
            return "UNISON " + juce::String(proc.value(part, P_UNI_VOICES)) + " OF " + (v ? "10" : "5");
        return v ? "10 VOICES" : s;
    }
    {
        s << (m == MO_LAYER ? " LAYER" : " SPLIT");
        if (m == MO_SPLIT) {
            char t[8];
            valueText(GLOBALS[G_SPLIT], proc.gvalue(G_SPLIT), t, sizeof t);
            s << " " << t;
        }
        s << " B:" << proc.programName(1);
    }
    return s.substring(0, 20);
}

void Panel::stepProgram(int d)
{
    int n = proc.programCount();
    if (n <= 0)
        return;
    proc.setCurrentProgram(((proc.getCurrentProgram() + d) % n + n) % n);
}

void Panel::programMenu(juce::Rectangle<int> screen)
{
    juce::PopupMenu m;
    m.addSectionHeader("FACTORY");
    for (int i = 0; i < NFACTORY; i++)
        m.addItem(i + 1, FACTORY[i].name, true, proc.getCurrentProgram() == i);
    if (!proc.userPrograms.empty()) {
        juce::String cat = "\x01";
        for (size_t i = 0; i < proc.userPrograms.size(); i++) {
            auto c = proc.userCategories[i];
            if (c != cat) {
                m.addSectionHeader(c.isEmpty() ? juce::String("YOUR PROGRAMS") : c.toUpperCase());
                cat = c;
            }
            int idx = NFACTORY + (int)i;
            m.addItem(idx + 1, proc.userPrograms[i].name, true, proc.getCurrentProgram() == idx);
        }
    }
    m.addSeparator();
    m.addItem(10001, "Write program...");
    m.addItem(10002, "Open program folder");
    m.addItem(10003, "Read the folder again");
    juce::Component::SafePointer<Panel> sp(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(screen), [sp](int r) {
        if (sp == nullptr || r <= 0)
            return;
        if (r == 10001)
            sp->writeDialog();
        else if (r == 10002) {
            auto f = Problem10Processor::programFolder();
            f.createDirectory();
            f.startAsProcess();
        } else if (r == 10003)
            sp->proc.loadUserPrograms();
        else
            sp->proc.setCurrentProgram(r - 1);
    });
}

void Panel::writeDialog()
{
    if (dialog != nullptr)
        return;
    int part = proc.editPart();
    auto *w = new juce::AlertWindow("WRITE", "Save program " + juce::String(part ? "B" : "A") + " as your own:", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor("name", proc.programName(part), "Name");
    w->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    dialog = w;
    juce::Component::SafePointer<Panel> sp(this);
    w->enterModalState(true, juce::ModalCallbackFunction::create([sp, w, part](int r) {
        if (sp == nullptr || r != 1)
            return;
        auto name = w->getTextEditorContents("name").trim();
        if (name.isEmpty())
            return;
        sp->message(sp->proc.writeProgram(part, name) >= 0 ? "WRITTEN: " + name : juce::String("COULD NOT WRITE"));
    }), true);
}

/* --------------------------------------------------------------------------- the layout --- */
void Panel::build()
{
    using RP = juce::RangedAudioParameter;
    auto part = [this] { return proc.editPart(); };
    auto P = [this, part](int p) { return std::function<RP *()>([this, part, p] { return proc.param(part(), p); }); };
    auto Gp = [this](int g) { return std::function<RP *()>([this, g] { return proc.gparam(g); }); };
    auto legend = [this](const juce::String &t, float cx, float cy, float w = 90.0f, float size = LS) {
        legends.push_back({t, {cx - w * 0.5f, cy - 9.0f, w, 18.0f}, size});
    };
    auto icon = [this](int shape, float cx, float cy) { legends.push_back({{}, {cx - 9.0f, cy - 6.0f, 18.0f, 12.0f}, 0.0f, shape}); };
    auto frame = [this](float x0, float x1, float top, float h, const juce::String &t) { frames.push_back({{x0, top, x1 - x0, h}, t}); };
    auto slot = [](float x0, float x1, int n, int i) { return x0 + (x1 - x0) * ((float)i + 0.5f) / (float)n; };
    auto knob = [&](std::function<RP *()> t, const juce::String &lbl, float cx, float top, bool small = false, bool label = true) {
        float d = small ? KS : KD, cy = top + CY;
        auto *k = add<Knob>(*this, t, lbl);
        k->setBounds(juce::Rectangle<float>(d, d).withCentre({cx, cy}).toNearestInt());
        if (label)
            legend(lbl, cx, top + 94.0f);
        return k;
    };
    auto button = [&](std::function<void()> press, std::function<bool()> on, const juce::String &lbl, float cx, float top,
                      std::function<RP *()> prm = nullptr, bool label = true) {
        auto *b = add<Btn>(std::move(press), std::move(on), lbl);
        b->param = std::move(prm);
        b->setBounds(juce::Rectangle<float>(BW * 2.5f, BW * 2.5f).withCentre({cx, top + CY}).toNearestInt());   /* (room for its glow) */
        if (label)
            legend(lbl, cx, top + 94.0f);
        return b;
    };
    auto toggle = [&](int p, const juce::String &lbl, float cx, float top) {
        return button([this, part, p] { proc.setValue(part(), p, proc.value(part(), p) ? 0 : 1); },
                      [this, part, p] { return proc.value(part(), p) != 0; }, lbl, cx, top, P(p));
    };
    /* two (or three) LEDs over a button, their names above them */
    auto leds = [&](float cx, float top, std::vector<std::pair<juce::String, std::function<bool()>>> v) {
        const float gap = v.size() > 2 ? 15.0f : 20.0f;
        for (size_t i = 0; i < v.size(); i++) {
            float x = cx + ((float)i - 0.5f * (float)(v.size() - 1)) * gap;
            auto *l = add<Led>(v[i].second);
            l->setBounds(juce::Rectangle<float>(36.0f, 36.0f).withCentre({x, top + 30.0f}).toNearestInt());   /* (room for its glow) */
            legend(v[i].first, x, top + 19.0f, 40.0f, 9.0f);
        }
    };
    auto group = [&](const juce::String &t, float x0, float x1, float top) {   /* a bracket under a group, its name in it */
        groupLines.push_back({x0, top + 106.0f, x1 - x0, 0.0f});
        legend(t, (x0 + x1) * 0.5f, top + 108.0f, x1 - x0, 9.5f);
    };

    /* the items of a section sit in slots as wide as they need (a knob 72, a button 56..66, a long name more); the room
       left over goes evenly between them, half of it at the two ends: every section's contents centred, nothing squeezed */
    auto centres = [](float x0, float x1, std::vector<float> w) {
        const float pad = 12.0f;
        float tot = 0.0f;
        for (float v : w) tot += v;
        float gap = juce::jmax(0.0f, (x1 - x0 - 2.0f * pad - tot) / (float)w.size());
        std::vector<float> c;
        float x = x0 + pad + gap * 0.5f;
        for (float v : w) {
            c.push_back(x + v * 0.5f);
            x += v + gap;
        }
        return c;
    };
    /* the columns (the frames' edges) */
    const float L0 = 60.0f, L1 = 446.0f;                       /* POLY-MOD, LFO, WHEEL-MOD */
    const float M0 = 462.0f, OA1 = 824.0f, MX0 = 840.0f, M1 = 1080.0f, OB1 = 1008.0f, GU1 = 856.0f;
    const float F0 = 1096.0f, F1 = 1476.0f;                    /* FILTER */
    const float R0 = 1492.0f, R1 = 1900.0f;                    /* VOICES, AMPLIFIER */
    const float PG0 = 872.0f, PG1 = 1660.0f;                   /* PROGRAMMER */

    /* ---- row 1: POLY-MOD, OSCILLATOR A, MIXER, FILTER, VOICES */
    {
        frame(L0, L1, T1, FH, "POLY-MOD");
        auto c = centres(L0, L1, {72, 72, 58, 58, 58});
        knob(P(P_PM_FENV), "FILT ENV", c[0], T1);
        knob(P(P_PM_OSCB), "OSC B", c[1], T1);
        toggle(P_PM_FREQA, "FREQ A", c[2], T1);
        toggle(P_PM_PWA, "PW A", c[3], T1);
        toggle(P_PM_FILT, "FILTER", c[4], T1);
        group("SOURCE AMOUNT", c[0] - 26.0f, c[1] + 26.0f, T1);
        group("DESTINATION", c[2] - 20.0f, c[4] + 20.0f, T1);
    }
    {
        frame(M0, OA1, T1, FH, "OSCILLATOR A");
        auto c = centres(M0, OA1, {72, 58, 58, 80, 58});
        knob(P(P_A_FREQ), "FREQUENCY", c[0], T1);
        toggle(P_A_SAW, "SAW", c[1], T1);
        toggle(P_A_PULSE, "PULSE", c[2], T1);
        icon(1, c[1], T1 + 28.0f);
        icon(6, c[2], T1 + 28.0f);
        knob(P(P_A_PW), "PULSE WIDTH", c[3], T1);
        toggle(P_SYNC, "SYNC", c[4], T1);
        group("SHAPE", c[1] - 20.0f, c[2] + 20.0f, T1);
    }
    {
        frame(MX0, M1, T1, FH, "MIXER");
        auto c = centres(MX0, M1, {72, 72, 72});
        knob(P(P_MIX_A), "OSC A", c[0], T1);
        knob(P(P_MIX_B), "OSC B", c[1], T1);
        knob(P(P_MIX_N), "NOISE", c[2], T1);
    }
    {
        frame(F0, F1, T1, T2 + FH - T1, "FILTER");
        auto c = centres(F0, F1, {58, 72, 80, 80, 66});
        button([this, part] { proc.setValue(part(), P_FREV, proc.value(part(), P_FREV) ? 0 : 1); },
               [] { return false; }, "REV", c[0], T1, P(P_FREV));
        leds(c[0], T1, {{"1/2", [this, part] { return proc.value(part(), P_FREV) == 0; }}, {"3", [this, part] { return proc.value(part(), P_FREV) == 1; }}});
        knob(P(P_CUTOFF), "CUTOFF", c[1], T1);
        knob(P(P_RESO), "RESONANCE", c[2], T1);
        knob(P(P_ENVAMT), "ENV AMOUNT", c[3], T1);
        button([this, part] { proc.setValue(part(), P_KBD, (proc.value(part(), P_KBD) + 1) % 3); },
               [this, part] { return proc.value(part(), P_KBD) != 0; }, "KEYBOARD", c[4], T1, P(P_KBD));
        leds(c[4], T1, {{"HALF", [this, part] { return proc.value(part(), P_KBD) == KB_HALF; }}, {"FULL", [this, part] { return proc.value(part(), P_KBD) == KB_FULL; }}});
        /* row 2 inside: the filter's envelope in the columns of CUTOFF .. KEYBOARD */
        const char *N[4] = {"ATTACK", "DECAY", "SUSTAIN", "RELEASE"};
        for (int i = 0; i < 4; i++)
            knob(P(P_FA + i), N[i], c[(size_t)i + 1], T2);
        legend("ENVELOPE", c[0], T2 + CY, 70.0f, 10.0f);
        played.push_back({c[1], T1 + CY});
        played.push_back({c[2], T1 + CY});
    }
    {
        frame(R0, R1, T1, FH, "VOICES");
        auto c = centres(R0, R1, {58, 58, 58, 58, 58, 60});
        button([this] { proc.setGlobal(G_VOICES, proc.gvalue(G_VOICES) ? 0 : 1); }, [] { return false; }, "VOICE MODE", c[0], T1, Gp(G_VOICES), false);
        legend("VOICES", c[0], T1 + 94.0f);
        leds(c[0], T1, {{"5", [this] { return proc.gvalue(G_VOICES) == 0; }}, {"10", [this] { return proc.gvalue(G_VOICES) == 1; }}});
        const char *MN[3] = {"SINGLE", "LAYER", "SPLIT"};
        for (int m = 0; m < 3; m++)
            button([this, m] {
                       if (m != MO_SINGLE && proc.gvalue(G_VOICES) == 0)
                           proc.setGlobal(G_VOICES, 1);   /* (layer and split need the ten voices) */
                       proc.setGlobal(G_MODE, m);
                       if (m == MO_SINGLE)
                           proc.setGlobal(G_EDIT, 0);
                   },
                   [this, m] { return proc.gvalue(G_MODE) == m && (m == MO_SINGLE || proc.gvalue(G_VOICES) == 1); }, MN[m],
                   c[(size_t)m + 1], T1, Gp(G_MODE));
        button([this] { proc.setGlobal(G_EDIT, proc.gvalue(G_EDIT) ? 0 : 1); }, [] { return false; }, "EDIT", c[4], T1, Gp(G_EDIT));
        leds(c[4], T1, {{"A", [this] { return proc.gvalue(G_EDIT) == 0; }}, {"B", [this] { return proc.gvalue(G_EDIT) == 1; }}});
        knob(Gp(G_SPLIT), "SPLIT AT", c[5], T1, true);
    }

    /* ---- row 2: LFO, OSCILLATOR B, VINTAGE, (the filter's envelope), AMPLIFIER */
    {
        frame(L0, L1, T2, FH, "LFO");
        auto c = centres(L0, L1, {96, 72, 58, 62, 58});
        knob(P(P_LFO_INIT), "INITIAL AMOUNT", c[0], T2);
        knob(P(P_LFO_FREQ), "FREQUENCY", c[1], T2);
        toggle(P_LFO_SAW, "SAW", c[2], T2);
        toggle(P_LFO_TRI, "TRIANGLE", c[3], T2);
        toggle(P_LFO_SQR, "SQUARE", c[4], T2);
        icon(1, c[2], T2 + 28.0f);
        icon(0, c[3], T2 + 28.0f);
        icon(3, c[4], T2 + 28.0f);
        group("SHAPE", c[2] - 20.0f, c[4] + 20.0f, T2);
    }
    {
        frame(M0, OB1, T2, FH, "OSCILLATOR B");
        auto c = centres(M0, OB1, {72, 66, 56, 62, 56, 80, 60, 66});
        knob(P(P_B_FREQ), "FREQUENCY", c[0], T2);
        knob(P(P_B_FINE), "FINE", c[1], T2);
        toggle(P_B_SAW, "SAW", c[2], T2);
        toggle(P_B_TRI, "TRIANGLE", c[3], T2);
        toggle(P_B_PULSE, "PULSE", c[4], T2);
        icon(1, c[2], T2 + 28.0f);
        icon(0, c[3], T2 + 28.0f);
        icon(6, c[4], T2 + 28.0f);
        group("SHAPE", c[2] - 20.0f, c[4] + 20.0f, T2);
        knob(P(P_B_PW), "PULSE WIDTH", c[5], T2);
        toggle(P_B_LO, "LO FREQ", c[6], T2);
        toggle(P_B_KEY, "KEYBOARD", c[7], T2);
    }
    knob(P(P_VINTAGE), "VINTAGE", (OB1 + M1) * 0.5f + 8.0f, T2);   /* (between OSCILLATOR B and the filter, as on the hardware) */
    {
        frame(R0, R1, T2, FH, "AMPLIFIER");
        auto c = centres(R0, R1, {72, 72, 72, 72});
        const char *N[4] = {"ATTACK", "DECAY", "SUSTAIN", "RELEASE"};
        for (int i = 0; i < 4; i++)
            knob(P(P_AA + i), N[i], c[(size_t)i], T2);
    }

    /* ---- row 3: WHEEL-MOD, GLIDE / UNISON, PROGRAMMER, RELEASE / TUNE / VOLUME */
    {
        frame(L0, L1, T3, FH, "WHEEL-MOD");
        auto c = centres(L0, L1, {84, 55, 55, 55, 55, 55});
        knob(P(P_WM_MIX), "SOURCE MIX", c[0], T3);
        legend("LFO", c[0] - 31.0f, T3 + CY + 27.0f, 22.0f, 8.5f);   /* (the scale's two ends) */
        legend("NOISE", c[0] + 35.0f, T3 + CY + 27.0f, 32.0f, 8.5f);
        const int D[5] = {P_WM_FREQA, P_WM_FREQB, P_WM_PWA, P_WM_PWB, P_WM_FILT};
        const char *N[5] = {"FREQ A", "FREQ B", "PW A", "PW B", "FILTER"};
        for (int i = 0; i < 5; i++)
            toggle(D[i], N[i], c[(size_t)i + 1], T3);
        group("DESTINATION", c[1] - 20.0f, c[5] + 20.0f, T3);
    }
    {
        frame(M0, GU1, T3, FH, "GLIDE / UNISON");
        auto c = centres(M0, GU1, {72, 58, 60, 60, 60, 60});
        knob(P(P_GLIDE), "GLIDE", c[0], T3);
        button([this, part] {
                   const int pt = part(), held = proc.keysHeld.load();
                   if (held >= 1) {                     /* keys held: CHORD MEMORY (one key: cleared), unison on */
                       proc.command(Problem10Processor::C_CHORD, pt);
                       proc.setValue(pt, P_UNISON, 1);
                       message(held > 1 ? "CHORD MEMORY" : "CHORD CLEARED");
                   } else
                       proc.setValue(pt, P_UNISON, proc.value(pt, P_UNISON) ? 0 : 1);
               },
               [this, part] { return proc.value(part(), P_UNISON) != 0; }, "UNISON", c[1], T3, P(P_UNISON));
        knob(P(P_UNI_VOICES), "VOICES", c[2], T3, true);
        knob(P(P_UNI_DETUNE), "DETUNE", c[3], T3, true);
        knob(P(P_KEYPRI), "KEY", c[4], T3, true);
        knob(Gp(G_SPREAD), "SPREAD", c[5], T3, true);
    }
    {
        frame(PG0, PG1, T3, FH, "PROGRAMMER");
        auto c = centres(PG0, PG1, {58, 58, 100, 210, 60, 60, 80, 90});
        button([this] { stepProgram(-1); }, [] { return false; }, "PREV", c[0], T3);
        button([this] { stepProgram(1); }, [] { return false; }, "NEXT", c[1], T3);
        auto *s = add<Seg>(*this);
        s->setBounds(juce::Rectangle<float>(86.0f, 40.0f).withCentre({c[2], T3 + CY}).toNearestInt());
        legend("PROGRAM", c[2], T3 + 94.0f);
        auto *n = add<NameBox>(*this);
        n->setBounds(juce::Rectangle<float>(198.0f, 48.0f).withCentre({c[3], T3 + CY}).toNearestInt());
        legend("NAME", c[3], T3 + 94.0f);
        button([this] { writeDialog(); }, [] { return false; }, "WRITE", c[4], T3);
        knob(P(P_BEND), "BEND", c[5], T3, true);
        auto cyc = [this, part](int a, int b) {          /* off, a, b, both */
            int st = (proc.value(part(), a) ? 1 : 0) | (proc.value(part(), b) ? 2 : 0);
            st = (st + 1) & 3;
            proc.setValue(part(), a, st & 1);
            proc.setValue(part(), b, (st >> 1) & 1);
        };
        button([cyc] { cyc(P_VEL_FILT, P_VEL_AMP); }, [] { return false; }, "VELOCITY", c[6], T3, P(P_VEL_FILT));
        leds(c[6], T3, {{"FILT", [this, part] { return proc.value(part(), P_VEL_FILT) != 0; }}, {"AMP", [this, part] { return proc.value(part(), P_VEL_AMP) != 0; }}});
        button([cyc] { cyc(P_AT_FILT, P_AT_LFO); }, [] { return false; }, "AFTERTOUCH", c[7], T3, P(P_AT_FILT));
        leds(c[7], T3, {{"FILT", [this, part] { return proc.value(part(), P_AT_FILT) != 0; }}, {"LFO", [this, part] { return proc.value(part(), P_AT_LFO) != 0; }}});
    }
    {   /* unframed, at the right: as the hardware's RELEASE / VOLUME corner */
        auto c = centres(PG1 + 4.0f, R1, {58, 76, 72});
        button([this] { proc.setGlobal(G_RELEASE, proc.gvalue(G_RELEASE) ? 0 : 1); }, [this] { return proc.gvalue(G_RELEASE) != 0; },
               "RELEASE", c[0], T3, Gp(G_RELEASE));
        knob(Gp(G_TUNE), "MASTER TUNE", c[1], T3, true);
        knob(Gp(G_VOLUME), "VOLUME", c[2], T3);
    }
}

std::vector<szoom::Section> Panel::zoomSections()
{
    std::vector<szoom::Section> v;
    for (auto &f : frames) {
        auto ft = font(Face::title, 17.0f).withExtraKerningFactor(0.06f);
        float tw = textWidth(ft, f.title);
        v.push_back({f.r.expanded(6.0f), {f.r.getCentreX() - tw * 0.5f - 6.0f, f.r.getY() - 11.0f, tw + 12.0f + 14.0f, 22.0f}});
    }
    return v;
}

/* ------------------------------------------------------------------------ the picture --- */
void Panel::paintBackground(juce::Graphics &g, float sc)
{
    paintBackgroundRaw(g, sc);
    float d = juce::jmin(sc, 2.0f);   /* the studio lamp to the synth's left, mirrored in the coat */
    if (sheen.isNull() || std::fabs(d - sheenDensity) > 0.01f) {
        sheenDensity = d;
        sheen = makeSheen(W, H, d);
    }
    g.drawImage(sheen, juce::Rectangle<float>(0.0f, 0.0f, (float)W, (float)H), juce::RectanglePlacement::stretchToFit);
    /* the knobs (REEVES'): their bodies over the reflection - it lies in the panel's coat, not on them - each its own,
       with its shadow, all lit alike */
    int seed = 1;
    for (auto *c : getChildren())
        if (dynamic_cast<Knob *>(c) != nullptr)
            rvart::knobBody(g, Knob::capOf(c->getBounds().toFloat()), seed++, rvart::BLACK);
}

void Panel::paintBackgroundRaw(juce::Graphics &g, float sc)
{
    using namespace juce;
    const float wood = 44.0f, rail = 16.0f;
    auto face = Rectangle<float>(wood, rail, (float)W - 2.0f * wood, (float)H - 2.0f * rail);
    drawPanelFace(g, face, sc);
    /* the walnut all round: the cheeks' grain upright, the rails' along them */
    drawWood(g, {0.0f, 0.0f, (float)W, rail}, sc, 11, false);
    drawWood(g, {0.0f, (float)H - rail, (float)W, rail}, sc, 12, false);
    drawWood(g, {0.0f, 0.0f, wood, (float)H}, sc, 13, true);
    drawWood(g, {(float)W - wood, 0.0f, wood, (float)H}, sc, 14, true);
    {   /* where the panel meets the wood: a dark gap, the panel's edge catching a little light */
        g.setColour(Colours::black.withAlpha(0.8f));
        g.drawRect(face.expanded(1.0f), 1.6f);
        g.setColour(Colours::white.withAlpha(0.07f));
        g.drawHorizontalLine((int)face.getY() + 1, face.getX(), face.getRight());
    }
    for (auto c : {face.getTopLeft(), face.getTopRight(), face.getBottomLeft(), face.getBottomRight()})
        drawScrew(g, c + Point<float>(c.x < W * 0.5f ? 10.0f : -10.0f, c.y < H * 0.5f ? 10.0f : -10.0f), 4.2f);
    drawWear(g, face, 1.0f / jmax(1.0f, sc), played);
    for (auto &f : frames)
        drawSection(g, f.r, f.title);
    g.setColour(col::line.withAlpha(0.75f));
    for (auto &l : groupLines) {   /* the brackets: a fine line with short ends up */
        g.drawLine(l.getX(), l.getY(), l.getRight(), l.getY(), 1.0f);
        g.drawLine(l.getX(), l.getY() - 4.0f, l.getX(), l.getY(), 1.0f);
        g.drawLine(l.getRight(), l.getY() - 4.0f, l.getRight(), l.getY(), 1.0f);
    }
    for (auto &l : legends) {
        if (l.icon >= 0) {
            g.setColour(col::legend);
            drawWaveIcon(g, l.r, l.icon, 1.4f);
            continue;
        }
        bool bracket = false;   /* (a group's name sits in its bracket's line: the line cleared under it) */
        for (auto &b : groupLines)
            if (std::abs(b.getY() + 2.0f - l.r.getCentreY()) < 0.5f && std::abs(b.getCentreX() - l.r.getCentreX()) < 0.5f)
                bracket = true;
        if (bracket) {
            float tw = textWidth(font(Face::title, legendSize(l.size)), l.text) + 10.0f;
            auto cut = Rectangle<float>(tw, 6.0f).withCentre({l.r.getCentreX(), l.r.getCentreY() - 2.0f});
            Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(cut.toNearestInt());
            drawPanelFace(g, face, sc);
        }
        drawLegend(g, l.text, bracket ? l.r.translated(0.0f, -2.0f) : l.r, l.size);
    }
    for (auto *c : getChildren())   /* the knobs' scales: printed on the panel */
        if (auto *kn = dynamic_cast<Knob *>(c))
            drawReevesScale(g, c->getBounds().toFloat(), kn->isBipolar());
    /* the bottom strip: the name on its sticker, the maker's tag */
    drawSticker(g, {72.0f, 470.0f, 232.0f, 46.0f}, "PROBLEM 10", 1010);
    drawLegend(g, "POLYPHONIC SYNTHESIZER", {316.0f, 484.0f, 230.0f, 18.0f}, 10.0f, Justification::centredLeft, col::dim);
    drawTag(g, {(float)W - 204.0f, 482.0f, 140.0f, 28.0f});
}

void Panel::paint(juce::Graphics &g)
{
    float sc = g.getInternalContext().getPhysicalPixelScaleFactor();
    float full = sharp.full(sc);
    if (!keptTried) {
        keptTried = true;
        if (keptFace->img.isValid() && std::abs(keptFace->scale - full) < 0.01f) {
            background = keptFace->img;
            backgroundScale = full;
        }
    }
    if (sharp.remake(background, backgroundScale, full)) {
        backgroundScale = full;
        background = swtd::picture(juce::Image::RGB, juce::jmax(1, (int)std::ceil(W * full)), juce::jmax(1, (int)std::ceil(H * full)), true);
        juce::Graphics bg(background);
        bg.addTransform(juce::AffineTransform::scale(full));
        paintBackground(bg, full);
        keptFace->img = background;
        keptFace->scale = full;
    }
    g.drawImage(background, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    sharp.draw(g, sc, backgroundScale, [this](juce::Graphics &zg, float d) { paintBackground(zg, d); });
}

void Panel::timerCallback()
{
    for (auto *l : live)
        l->poll();
    /* a knob moved from outside (a learned controller, the host's automation): its name and value on the displays */
    if (int i = watch.poll(proc); i >= 0)
        if (auto *rp = dynamic_cast<juce::RangedAudioParameter *>(proc.getParameters()[i]))
            if (juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown() == false)
                touch(rp->getName(40).toUpperCase(), rp);
}

/* ============================================================================== the editor === */
Problem10Editor::Problem10Editor(Problem10Processor &p) : AudioProcessorEditor(&p), proc(p), panel(p)
{
    addAndMakeVisible(panel);
    panel.setBounds(0, 0, Problem10Panel::W, Problem10Panel::H);
    zoom.setSections(panel.zoomSections());
    const double W = Problem10Panel::W, H = Problem10Panel::H;
    /* the window: never larger than the screen; the first time at most its own size and ~70 % of the screen (FL Studio
     * puts its own frame round it), after that as it was left */
    auto area = juce::Rectangle<int>(0, 0, 1920, 1080);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        area = d->userArea;
    double fit = juce::jlimit(0.4, 1.6, juce::jmin((area.getWidth() - 40) / W, (area.getHeight() - 90) / H));
    const double first = juce::jmin(1.0, 0.7 * area.getWidth() / W, 0.7 * area.getHeight() / H);
    const double keptScale = (double)proc.uiScale.load();
    const bool keptSet = proc.uiScaleSet;
    setResizable(true, true);
    setResizeLimits((int)(W * 0.4), (int)(H * 0.4), (int)(W * juce::jmax(0.5, fit)), (int)(H * juce::jmax(0.5, fit)));
    getConstrainer()->setFixedAspectRatio(W / H);
    double s = keptSet ? keptScale : winsize::last("PROBLEM10", first);
    s = juce::jlimit(0.4, fit, s);
    sized = true;
    setSize((int)std::lround(W * s), (int)std::lround(H * s));
    help.withManual(kManual, "PROBLEM 10");
    addAndMakeVisible(help);
    help.place(0.5f, 0.886f, 0.016f);   /* ? and Ko-fi: in the bottom strip's middle, level with the tag */
    swtd::fitToScreen(*this);
    tips.setFinder([](juce::Component &c, juce::Point<int>) -> swtd::Found {
        if (auto *k = dynamic_cast<Knob *>(&c))
            return k->tip();
        if (auto *b = dynamic_cast<Btn *>(&c))
            return b->tip();
        return {};
    });
    if (welcome::pending("PROBLEM10")) {
        welcome::Card::Info wi;
        wi.plugin = "PROBLEM10";
        wi.title = "PROBLEM 10";
        wi.glow = p10ui::col::cyan;
        for (int i = 1; i < NFACTORY && i <= 3; i++)
            wi.signature.add(juce::String(FACTORY[i].name).fromFirstOccurrenceOf("SIGNATURE ", false, false));
        welcomeCard = std::make_unique<welcome::Card>(wi);
        welcomeCard->onClose = [sp = juce::Component::SafePointer<Problem10Editor>(this)] {
            if (sp != nullptr)
                sp->welcomeCard.reset();
        };
        addAndMakeVisible(*welcomeCard);
        welcomeCard->setBounds(getLocalBounds());
    }
}

void Problem10Editor::resized()
{
    if (welcomeCard != nullptr)
        welcomeCard->setBounds(getLocalBounds());
    help.place(0.5f, 0.886f, 0.016f);
    float s = (float)getWidth() / (float)Problem10Panel::W;
    zoom.resized();
    if (!sized)
        return;
    proc.uiScale = s;
    proc.uiScaleSet = true;
    winsize::remember("PROBLEM10", (double)s);
}

juce::AudioProcessorEditor *Problem10Processor::createEditor()
{
    auto *e = new Problem10Editor(*this);
    return e;
}
