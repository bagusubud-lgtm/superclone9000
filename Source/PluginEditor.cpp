#include "PluginEditor.h"

void SSLKnobLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float startAngle, float endAngle,
                                          juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
    const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle = startAngle + sliderPos * (endAngle - startAngle);

    // Outer anodized skirt shadow
    g.setColour(juce::Colour(0xff0b0d10));
    g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    // Outer metallic ring
    const auto bodyR = radius * 0.86f;
    g.setColour(juce::Colour(0xff23272e));
    g.fillEllipse(centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour(juce::Colour(0xff4a515d));
    g.drawEllipse(centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.2f);

    // Colored SSL knob cap
    const auto capColour = slider.findColour(juce::Slider::rotarySliderFillColourId);
    const auto capR = radius * 0.62f;
    g.setColour(capColour);
    g.fillEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);

    // Pointer indicator
    juce::Path p;
    const float pLen = capR * 0.92f;
    const float pWid = 2.4f;
    p.addRoundedRectangle(-pWid * 0.5f, -pLen, pWid, pLen * 0.72f, 1.0f);
    p.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    g.setColour(capColour.getPerceivedBrightness() > 0.55f ? juce::Colour(0xff101216) : juce::Colours::white);
    g.fillPath(p);
}

Super9000AudioProcessorEditor::Super9000AudioProcessorEditor(Super9000AudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&sslLAF);

    const auto cPre   = juce::Colour(0xffc9423a); // SSL Red
    const auto cVhd   = juce::Colour(0xffd47a2a); // Amber
    const auto cFilt  = juce::Colour(0xffd0d4da); // Silver
    const auto cDyn   = juce::Colour(0xff3b78b8); // SSL Blue
    const auto cGate  = juce::Colour(0xff46966b); // SSL Green
    const auto cEq    = juce::Colour(0xffde6d98); // 292 Pink Knob default
    const auto cOut   = juce::Colour(0xffe5e8ed); // Master White

    // Preamp / VHD (knobs 0..1)
    addKnob("inGain",   "INPUT",   cPre);
    addKnob("vhdBlend", "VHD 2/3", cVhd);

    // Filters (knobs 2..3)
    addKnob("hpfFreq",  "HPF Hz",  cFilt);
    addKnob("lpfFreq",  "LPF Hz",  cFilt);

    // Compressor (knobs 4..7)
    addKnob("compThresh", "THRESH", cDyn);
    addKnob("compRatio",  "RATIO",  cDyn);
    addKnob("compRel",    "REL s",  cDyn);
    addKnob("compMakeup", "MAKEUP", cDyn);

    // Gate / Expander (knobs 8..11)
    addKnob("gateThresh", "G-THR",  cGate);
    addKnob("gateRange",  "RANGE",  cGate);
    addKnob("gateHold",   "HOLD s", cGate);
    addKnob("gateRel",    "G-REL",  cGate);

    // 4-Band EQ (knobs 12..21)
    eqKnobs.push_back(&addKnob("lfGain",  "LF dB",  cEq));
    eqKnobs.push_back(&addKnob("lfFreq",  "LF Hz",  cEq));
    eqKnobs.push_back(&addKnob("lmfGain", "LMF dB", cEq));
    eqKnobs.push_back(&addKnob("lmfFreq", "LMF Hz", cEq));
    eqKnobs.push_back(&addKnob("lmfQ",    "LMF Q",  cEq));
    eqKnobs.push_back(&addKnob("hmfGain", "HMF dB", cEq));
    eqKnobs.push_back(&addKnob("hmfFreq", "HMF Hz", cEq));
    eqKnobs.push_back(&addKnob("hmfQ",    "HMF Q",  cEq));
    eqKnobs.push_back(&addKnob("hfGain",  "HF dB",  cEq));
    eqKnobs.push_back(&addKnob("hfFreq",  "HF Hz",  cEq));

    // Master (knob 22)
    addKnob("outTrim", "TRIM dB", cOut);

    // Toggles
    addToggle("pad20",        "PAD",     cPre);
    addToggle("polInvert",    "POL",     cPre);
    addToggle("vhdOn",        "VHD",     cVhd);
    addToggle("hiZ",          "11K",     cVhd);

    addToggle("hpfOn",        "HPF",     cFilt);
    addToggle("lpfOn",        "LPF",     cFilt);
    addToggle("filtToInput",  "INP",     cFilt);
    addToggle("filtToSC",     "F-SC",    cVhd);

    addToggle("compOn",       "COMP",    cDyn);
    addToggle("compFastAtk",  "FAST",    cDyn);
    addToggle("compPeak",     "PEAK",    cDyn);
    addToggle("compHardKnee", "HARD",    cDyn);

    addToggle("gateOn",       "GATE",    cGate);
    addToggle("gateFastAtk",  "G-FST",   cGate);
    addToggle("gateExp",      "EXP",     cGate);

    addToggle("eqOn",         "EQ IN",   cEq);
    addToggle("eqBlack242",   "242 E",   juce::Colour(0xff20242a));
    addToggle("eqToSC",       "EQ-SC",   cVhd);
    addToggle("lfBell",       "LF BL",   cEq);
    addToggle("lmfDiv3",      "/3",      cEq);
    addToggle("hmfMul3",      "x3",      cEq);
    addToggle("hfBell",       "HF BL",   cEq);

    addToggle("dynPostEq",    "POST EQ", cVhd);
    addToggle("bypass",       "BYPASS",  cPre);

    setSize(1120, 320);
    startTimerHz(30);
    updateEqKnobColors();
}

Super9000AudioProcessorEditor::~Super9000AudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

Super9000AudioProcessorEditor::KnobItem&
Super9000AudioProcessorEditor::addKnob(const juce::String& paramId,
                                       const juce::String& labelText,
                                       juce::Colour capColour)
{
    auto item = std::make_unique<KnobItem>();
    item->slider = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag,
                                                  juce::Slider::NoTextBox);
    item->slider->setColour(juce::Slider::rotarySliderFillColourId, capColour);
    item->slider->setPopupDisplayEnabled(true, false, this);
    addAndMakeVisible(*item->slider);

    item->label = std::make_unique<juce::Label>("", labelText);
    item->label->setJustificationType(juce::Justification::centred);
    item->label->setFont(juce::FontOptions(10.5f, juce::Font::bold));
    item->label->setColour(juce::Label::textColourId, juce::Colour(0xffcfd4dc));
    addAndMakeVisible(*item->label);

    item->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, paramId, *item->slider);

    knobs.push_back(std::move(item));
    return *knobs.back();
}

Super9000AudioProcessorEditor::ToggleItem&
Super9000AudioProcessorEditor::addToggle(const juce::String& paramId,
                                         const juce::String& text,
                                         juce::Colour onColour)
{
    auto item = std::make_unique<ToggleItem>();
    item->button = std::make_unique<juce::TextButton>(text);
    item->button->setClickingTogglesState(true);
    item->button->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff252930));
    item->button->setColour(juce::TextButton::buttonOnColourId, onColour);
    item->button->setColour(juce::TextButton::textColourOffId, juce::Colour(0xffb8bec9));
    item->button->setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    addAndMakeVisible(*item->button);

    item->attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.apvts, paramId, *item->button);

    toggles.push_back(std::move(item));
    return *toggles.back();
}

void Super9000AudioProcessorEditor::updateEqKnobColors()
{
    const bool isBlack = audioProcessor.apvts.getRawParameterValue("eqBlack242")->load() > 0.5f;
    const auto cap = isBlack ? juce::Colour(0xff1e2228) : juce::Colour(0xffde6d98);
    for (auto* k : eqKnobs)
        k->slider->setColour(juce::Slider::rotarySliderFillColourId, cap);
}

void Super9000AudioProcessorEditor::timerCallback()
{
    meterIn     = meterIn     * 0.75f + audioProcessor.getInputLevelDb()  * 0.25f;
    meterOut    = meterOut    * 0.75f + audioProcessor.getOutputLevelDb() * 0.25f;
    meterCompGr = meterCompGr * 0.70f + audioProcessor.getCompGrDb()      * 0.30f;
    meterGateGr = meterGateGr * 0.70f + audioProcessor.getGateGrDb()      * 0.30f;
    updateEqKnobColors();
    repaint();
}

void Super9000AudioProcessorEditor::paint(juce::Graphics& g)
{
    // Brushed dark SSL 1U rack background
    juce::ColourGradient bg(juce::Colour(0xff1d2127), 0, 0,
                            juce::Colour(0xff15181d), 0, static_cast<float>(getHeight()), false);
    g.setGradientFill(bg);
    g.fillAll();

    // Header strip
    g.setColour(juce::Colour(0xff0f1115));
    g.fillRect(0, 0, getWidth(), 38);

    g.setColour(juce::Colour(0xffedf0f5));
    g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
    g.drawText("SUPER 9000", 18, 6, 180, 26, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff8e97a6));
    g.setFont(juce::FontOptions(11.0f, juce::Font::plain));
    g.drawText("SUPERANALOGUE CHANNEL STRIP  |  VHD  |  292 / 242 EQ  |  THAT 2181A DYNAMICS",
               148, 8, 560, 24, juce::Justification::centredLeft);

    // Section panels
    auto drawSection = [&](int x, int w, const juce::String& title, juce::Colour accent)
    {
        juce::Rectangle<int> r(x, 48, w, 258);
        g.setColour(juce::Colour(0xff20242b));
        g.fillRoundedRectangle(r.toFloat(), 6.0f);
        g.setColour(juce::Colour(0xff343a46));
        g.drawRoundedRectangle(r.toFloat(), 6.0f, 1.0f);

        g.setColour(accent);
        g.fillRect(x + 10, 56, w - 20, 2);

        g.setColour(juce::Colour(0xffcfd4dc));
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText(title, x + 10, 60, w - 20, 16, juce::Justification::centred);
    };

    drawSection(12,  112, "PREAMP / VHD", juce::Colour(0xffc9423a));
    drawSection(132, 112, "FILTERS",      juce::Colour(0xffcfd4dc));
    drawSection(252, 178, "COMPRESSOR",   juce::Colour(0xff3b78b8));
    drawSection(438, 178, "GATE / EXP",   juce::Colour(0xff46966b));

    const bool isBlack = audioProcessor.apvts.getRawParameterValue("eqBlack242")->load() > 0.5f;
    drawSection(624, 344, isBlack ? "EQ  [242 E BLACK]" : "EQ  [292 G PINK]",
                isBlack ? juce::Colour(0xff707885) : juce::Colour(0xffde6d98));

    drawSection(976, 132, "MASTER / METER", juce::Colour(0xffe5e8ed));

    // Simple LED meters in Master section
    auto drawBar = [&](int x, int y, int w, int h, float norm, juce::Colour col, const char* lbl)
    {
        g.setColour(juce::Colour(0xff111317));
        g.fillRect(x, y, w, h);
        const int fillH = static_cast<int>(juce::jlimit(0.0f, 1.0f, norm) * h);
        g.setColour(col);
        g.fillRect(x, y + h - fillH, w, fillH);
        g.setColour(juce::Colour(0xff9aa3b2));
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.drawText(lbl, x - 3, y + h + 2, w + 6, 12, juce::Justification::centred);
    };

    drawBar(992, 180, 14, 96, (meterIn  + 60.0f) / 60.0f, juce::Colour(0xff45c47b), "IN");
    drawBar(1018, 180, 14, 96, meterCompGr / 24.0f,       juce::Colour(0xffde8f37), "C-GR");
    drawBar(1044, 180, 14, 96, meterGateGr / 40.0f,       juce::Colour(0xffc9423a), "G-GR");
    drawBar(1070, 180, 14, 96, (meterOut + 60.0f) / 60.0f, juce::Colour(0xff45c47b), "OUT");
}

void Super9000AudioProcessorEditor::resized()
{
    auto placeKnob = [&](size_t idx, int cx, int y, int sz = 58)
    {
        knobs[idx]->slider->setBounds(cx - sz / 2, y, sz, sz);
        knobs[idx]->label->setBounds(cx - sz / 2 - 4, y + sz - 2, sz + 8, 14);
    };

    auto placeBtn = [&](size_t idx, int x, int y, int w = 44, int h = 22)
    {
        toggles[idx]->button->setBounds(x, y, w, h);
    };

    // Preamp / VHD
    placeKnob(0, 68, 86);
    placeKnob(1, 68, 168);
    placeBtn(0, 22, 246, 42); // PAD
    placeBtn(1, 70, 246, 42); // POL
    placeBtn(2, 22, 274, 42); // VHD
    placeBtn(3, 70, 274, 42); // 11K

    // Filters
    placeKnob(2, 188, 86);
    placeKnob(3, 188, 168);
    placeBtn(4, 142, 246, 42); // HPF
    placeBtn(5, 190, 246, 42); // LPF
    placeBtn(6, 142, 274, 42); // INP
    placeBtn(7, 190, 274, 42); // F-SC

    // Compressor
    placeKnob(4, 300, 86);
    placeKnob(5, 382, 86);
    placeKnob(6, 300, 168);
    placeKnob(7, 382, 168);
    placeBtn(8,  262, 246, 76); // COMP
    placeBtn(9,  344, 246, 76); // FAST
    placeBtn(10, 262, 274, 76); // PEAK
    placeBtn(11, 344, 274, 76); // HARD

    // Gate / Expander
    placeKnob(8,  486, 86);
    placeKnob(9,  568, 86);
    placeKnob(10, 486, 168);
    placeKnob(11, 568, 168);
    placeBtn(12, 448, 246, 158); // GATE
    placeBtn(13, 448, 274, 76);  // G-FST
    placeBtn(14, 530, 274, 76);  // EXP

    // 4-Band EQ (5 columns x 2 rows)
    const int eqXs[5] = { 662, 728, 796, 864, 930 };
    placeKnob(12, eqXs[0], 86,  52); // LF Gain
    placeKnob(13, eqXs[0], 162, 52); // LF Freq
    placeKnob(14, eqXs[1], 86,  52); // LMF Gain
    placeKnob(15, eqXs[1], 162, 52); // LMF Freq
    placeKnob(16, eqXs[2], 124, 52); // LMF Q
    placeKnob(17, eqXs[3], 86,  52); // HMF Gain
    placeKnob(18, eqXs[3], 162, 52); // HMF Freq
    placeKnob(19, eqXs[2], 200, 48); // HMF Q
    placeKnob(20, eqXs[4], 86,  52); // HF Gain
    placeKnob(21, eqXs[4], 162, 52); // HF Freq

    placeBtn(15, 636, 246, 56); // EQ IN
    placeBtn(16, 698, 246, 56); // 242 E
    placeBtn(17, 760, 246, 56); // EQ-SC
    placeBtn(18, 636, 274, 56); // LF BL
    placeBtn(19, 698, 274, 48); // /3
    placeBtn(20, 752, 274, 48); // x3
    placeBtn(21, 806, 274, 56); // HF BL
    placeBtn(22, 868, 246, 86); // POST EQ

    // Master
    placeKnob(22, 1042, 86, 58);
    placeBtn(23, 992, 152, 100, 22); // BYPASS
}
