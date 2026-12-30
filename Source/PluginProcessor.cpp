#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

Super9000AudioProcessor::Super9000AudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout Super9000AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // --- Input / Preamp / VHD ---
    p.push_back(std::make_unique<juce::AudioParameterFloat>("inGain", "Input Gain",
        juce::NormalisableRange<float>(-20.0f, 40.0f, 0.1f), 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("pad20", "Pad -20dB", false));
    p.push_back(std::make_unique<juce::AudioParameterBool>("polInvert", "Polarity Invert", false));
    p.push_back(std::make_unique<juce::AudioParameterBool>("vhdOn", "VHD Enable", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("vhdBlend", "VHD 2nd/3rd",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.25f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("hiZ", "Hi-Z 11k", false));

    // --- Filters ---
    p.push_back(std::make_unique<juce::AudioParameterBool>("hpfOn", "HPF Enable", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("hpfFreq", "HPF Freq",
        juce::NormalisableRange<float>(20.0f, 500.0f, 1.0f, 0.4f), 80.0f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("lpfOn", "LPF Enable", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("lpfFreq", "LPF Freq",
        juce::NormalisableRange<float>(3000.0f, 22000.0f, 10.0f, 0.5f), 18000.0f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("filtToInput", "Filters to Input", true));
    p.push_back(std::make_unique<juce::AudioParameterBool>("filtToSC", "Filters to S/C", false));

    // --- Compressor ---
    p.push_back(std::make_unique<juce::AudioParameterBool>("compOn", "Comp Enable", true));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("compThresh", "Comp Thresh",
        juce::NormalisableRange<float>(-30.0f, 10.0f, 0.1f), -12.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("compRatio", "Comp Ratio",
        juce::NormalisableRange<float>(1.0f, 20.0f, 0.1f, 0.5f), 4.0f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("compFastAtk", "Comp Fast Atk", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("compRel", "Comp Release",
        juce::NormalisableRange<float>(0.1f, 4.0f, 0.01f, 0.45f), 0.35f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("compPeak", "Comp Peak", false));
    p.push_back(std::make_unique<juce::AudioParameterBool>("compHardKnee", "Comp Hard Knee", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("compMakeup", "Comp Makeup",
        juce::NormalisableRange<float>(0.0f, 24.0f, 0.1f), 0.0f));

    // --- Gate / Expander ---
    p.push_back(std::make_unique<juce::AudioParameterBool>("gateOn", "Gate Enable", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("gateThresh", "Gate Thresh",
        juce::NormalisableRange<float>(-50.0f, 10.0f, 0.1f), -32.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("gateRange", "Gate Range",
        juce::NormalisableRange<float>(0.0f, 40.0f, 0.5f), 24.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("gateHold", "Gate Hold",
        juce::NormalisableRange<float>(0.01f, 4.0f, 0.01f, 0.4f), 0.1f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("gateFastAtk", "Gate Fast Atk", true));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("gateRel", "Gate Release",
        juce::NormalisableRange<float>(0.1f, 4.0f, 0.01f, 0.45f), 0.35f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("gateExp", "Gate/Exp Mode", false));

    // --- 4-Band EQ (292 Pink / 242 Black) ---
    p.push_back(std::make_unique<juce::AudioParameterBool>("eqOn", "EQ Enable", true));
    p.push_back(std::make_unique<juce::AudioParameterBool>("eqBlack242", "242 Black Mode", false));
    p.push_back(std::make_unique<juce::AudioParameterBool>("eqToSC", "EQ to S/C", false));

    p.push_back(std::make_unique<juce::AudioParameterFloat>("lfGain", "LF Gain",
        juce::NormalisableRange<float>(-15.0f, 15.0f, 0.1f), 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("lfFreq", "LF Freq",
        juce::NormalisableRange<float>(30.0f, 450.0f, 1.0f, 0.45f), 100.0f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("lfBell", "LF Bell", false));

    p.push_back(std::make_unique<juce::AudioParameterFloat>("lmfGain", "LMF Gain",
        juce::NormalisableRange<float>(-15.0f, 15.0f, 0.1f), 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("lmfFreq", "LMF Freq",
        juce::NormalisableRange<float>(200.0f, 2500.0f, 1.0f, 0.4f), 600.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("lmfQ", "LMF Q",
        juce::NormalisableRange<float>(0.5f, 5.0f, 0.05f, 0.5f), 1.2f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("lmfDiv3", "LMF /3", false));

    p.push_back(std::make_unique<juce::AudioParameterFloat>("hmfGain", "HMF Gain",
        juce::NormalisableRange<float>(-15.0f, 15.0f, 0.1f), 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("hmfFreq", "HMF Freq",
        juce::NormalisableRange<float>(600.0f, 7000.0f, 1.0f, 0.4f), 2500.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("hmfQ", "HMF Q",
        juce::NormalisableRange<float>(0.5f, 5.0f, 0.05f, 0.5f), 1.2f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("hmfMul3", "HMF x3", false));

    p.push_back(std::make_unique<juce::AudioParameterFloat>("hfGain", "HF Gain",
        juce::NormalisableRange<float>(-15.0f, 15.0f, 0.1f), 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("hfFreq", "HF Freq",
        juce::NormalisableRange<float>(1500.0f, 16000.0f, 10.0f, 0.45f), 8000.0f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("hfBell", "HF Bell", false));

    // --- Routing & Master ---
    p.push_back(std::make_unique<juce::AudioParameterBool>("dynPostEq", "Dyn Post EQ", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("outTrim", "Output Trim",
        juce::NormalisableRange<float>(-20.0f, 20.0f, 0.1f), 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("bypass", "Bypass", false));

    return { p.begin(), p.end() };
}

void Super9000AudioProcessor::prepareToPlay(double sampleRate, int)
{
    preamp.prepare(sampleRate);
    filters.prepare(sampleRate);
    scFilters.prepare(sampleRate);
    eq.prepare(sampleRate);
    scEq.prepare(sampleRate);
    dynamics.prepare(sampleRate);
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool Super9000AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto outSet = layouts.getMainOutputChannelSet();
    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == outSet;
}
#endif

void Super9000AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    if (numCh == 0 || numSamples == 0)
        return;

    auto getF = [this](const char* id) { return apvts.getRawParameterValue(id)->load(); };
    auto getB = [this](const char* id) { return apvts.getRawParameterValue(id)->load() > 0.5f; };

    if (getB("bypass"))
        return;

    // Update DSP states once per block
    preamp.setParameters(getF("inGain"), getB("pad20"), getB("polInvert"),
                         getB("vhdOn"), getF("vhdBlend"), getB("hiZ") ? 1.0f : 0.0f);

    const bool hpfOn = getB("hpfOn");
    const float hpfFreq = getF("hpfFreq");
    const bool lpfOn = getB("lpfOn");
    const float lpfFreq = getF("lpfFreq");
    const bool filtToInput = getB("filtToInput");
    const bool filtToSC = getB("filtToSC");
    const bool eqToSC = getB("eqToSC");
    const bool dynPostEq = getB("dynPostEq");

    filters.setParameters(hpfFreq, hpfOn, lpfFreq, lpfOn);
    scFilters.setParameters(hpfFreq, hpfOn, lpfFreq, lpfOn);

    super9000::EQ9000::Params ep;
    ep.enabled = getB("eqOn");
    ep.isBlack242 = getB("eqBlack242");
    ep.lfGain = getF("lfGain");   ep.lfFreq = getF("lfFreq");   ep.lfBell = getB("lfBell");
    ep.lmfGain = getF("lmfGain"); ep.lmfFreq = getF("lmfFreq"); ep.lmfQ = getF("lmfQ"); ep.lmfDiv3 = getB("lmfDiv3");
    ep.hmfGain = getF("hmfGain"); ep.hmfFreq = getF("hmfFreq"); ep.hmfQ = getF("hmfQ"); ep.hmfMul3 = getB("hmfMul3");
    ep.hfGain = getF("hfGain");   ep.hfFreq = getF("hfFreq");   ep.hfBell = getB("hfBell");
    eq.setParameters(ep);
    scEq.setParameters(ep);

    super9000::Dynamics9000::Params dp;
    dp.compEnabled = getB("compOn");
    dp.compThreshDb = getF("compThresh");
    dp.compRatio = getF("compRatio");
    dp.compFastAttack = getB("compFastAtk");
    dp.compReleaseSec = getF("compRel");
    dp.compPeakMode = getB("compPeak");
    dp.compHardKnee = getB("compHardKnee");
    dp.compMakeupDb = getF("compMakeup");
    dp.gateEnabled = getB("gateOn");
    dp.gateThreshDb = getF("gateThresh");
    dp.gateRangeDb = getF("gateRange");
    dp.gateHoldSec = getF("gateHold");
    dp.gateFastAttack = getB("gateFastAtk");
    dp.gateReleaseSec = getF("gateRel");
    dp.gateExpMode = getB("gateExp");
    dynamics.setParameters(dp);

    const float outTrimLin = std::pow(10.0f, getF("outTrim") / 20.0f);

    float inPeak = 0.0f;
    float outPeak = 0.0f;
    float maxCompGr = 0.0f;
    float maxGateGr = 0.0f;

    auto* leftPtr = buffer.getWritePointer(0);
    auto* rightPtr = numCh > 1 ? buffer.getWritePointer(1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        float L = leftPtr[i];
        float R = rightPtr ? rightPtr[i] : L;

        inPeak = std::max(inPeak, std::max(std::abs(L), std::abs(R)));

        // 1. Preamp / VHD
        L = preamp.processSample(L, 0);
        R = preamp.processSample(R, 1);

        // 2. Filters at Input (if not routed to S/C only)
        if (filtToInput && !filtToSC)
        {
            L = filters.processSample(L, 0);
            R = filters.processSample(R, 1);
        }

        auto runDyn = [&](float& sL, float& sR)
        {
            float scL = sL;
            float scR = sR;
            if (filtToSC)
            {
                scL = scFilters.processSample(scL, 0);
                scR = scFilters.processSample(scR, 1);
            }
            if (eqToSC)
            {
                scL = scEq.processSample(scL, 0);
                scR = scEq.processSample(scR, 1);
            }
            dynamics.processStereoFrame(sL, sR, scL, scR);
            maxCompGr = std::max(maxCompGr, dynamics.getCompGrDb());
            maxGateGr = std::max(maxGateGr, dynamics.getGateGrDb());
        };

        auto runEq = [&](float& sL, float& sR)
        {
            if (!eqToSC)
            {
                sL = eq.processSample(sL, 0);
                sR = eq.processSample(sR, 1);
            }
        };

        // 3. Dynamics & EQ ordering
        if (dynPostEq)
        {
            runEq(L, R);
            if (!filtToInput && !filtToSC)
            {
                L = filters.processSample(L, 0);
                R = filters.processSample(R, 1);
            }
            runDyn(L, R);
        }
        else
        {
            runDyn(L, R);
            if (!filtToInput && !filtToSC)
            {
                L = filters.processSample(L, 0);
                R = filters.processSample(R, 1);
            }
            runEq(L, R);
        }

        // 4. Master Trim
        L *= outTrimLin;
        R *= outTrimLin;

        outPeak = std::max(outPeak, std::max(std::abs(L), std::abs(R)));

        leftPtr[i] = L;
        if (rightPtr)
            rightPtr[i] = R;
    }

    auto toDb = [](float lin) { return lin > 1.0e-5f ? 20.0f * std::log10(lin) : -60.0f; };
    inputLevelDb.store(toDb(inPeak));
    outputLevelDb.store(toDb(outPeak));
    compGrDb.store(maxCompGr);
    gateGrDb.store(maxGateGr);
}

juce::AudioProcessorEditor* Super9000AudioProcessor::createEditor()
{
    return new Super9000AudioProcessorEditor(*this);
}

void Super9000AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void Super9000AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Super9000AudioProcessor();
}
