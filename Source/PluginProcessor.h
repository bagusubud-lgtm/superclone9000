#pragma once
#include <JuceHeader.h>
#include "DSP/PreampVHD.h"
#include "DSP/Filters9000.h"
#include "DSP/EQ9000.h"
#include "DSP/Dynamics9000.h"
#include <atomic>

class Super9000AudioProcessor : public juce::AudioProcessor
{
public:
    Super9000AudioProcessor();
    ~Super9000AudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
#endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Thread-safe meter getters for GUI
    float getInputLevelDb() const { return inputLevelDb.load(); }
    float getOutputLevelDb() const { return outputLevelDb.load(); }
    float getCompGrDb() const { return compGrDb.load(); }
    float getGateGrDb() const { return gateGrDb.load(); }

private:
    super9000::PreampVHD preamp;
    super9000::Filters9000 filters;
    super9000::Filters9000 scFilters;
    super9000::EQ9000 eq;
    super9000::EQ9000 scEq;
    super9000::Dynamics9000 dynamics;

    std::atomic<float> inputLevelDb { -60.0f };
    std::atomic<float> outputLevelDb { -60.0f };
    std::atomic<float> compGrDb { 0.0f };
    std::atomic<float> gateGrDb { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Super9000AudioProcessor)
};
