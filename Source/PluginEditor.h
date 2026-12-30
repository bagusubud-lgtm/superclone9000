#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class SSLKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;
};

class Super9000AudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit Super9000AudioProcessorEditor(Super9000AudioProcessor&);
    ~Super9000AudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateEqKnobColors();

    struct KnobItem
    {
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    struct ToggleItem
    {
        std::unique_ptr<juce::TextButton> button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
    };

    KnobItem& addKnob(const juce::String& paramId, const juce::String& labelText, juce::Colour capColour);
    ToggleItem& addToggle(const juce::String& paramId, const juce::String& text, juce::Colour onColour);

    Super9000AudioProcessor& audioProcessor;
    SSLKnobLookAndFeel sslLAF;

    std::vector<std::unique_ptr<KnobItem>> knobs;
    std::vector<std::unique_ptr<ToggleItem>> toggles;
    std::vector<KnobItem*> eqKnobs;

    // Live meter values smoothed for display
    float meterIn = -60.0f;
    float meterOut = -60.0f;
    float meterCompGr = 0.0f;
    float meterGateGr = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Super9000AudioProcessorEditor)
};
