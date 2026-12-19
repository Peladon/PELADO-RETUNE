#pragma once
#include <JuceHeader.h>

class ReTuneAudioProcessor final : public juce::AudioProcessor
{
public:
    ReTuneAudioProcessor();
    ~ReTuneAudioProcessor() override = default;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override
    {
       #if defined(RETUNE_BASS_PROFILE)
        return "RE-TUNE BASS";
       #else
        return "RE-TUNE GUITAR";
       #endif
    }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    using APVTS = juce::AudioProcessorValueTreeState;
    APVTS parameters;
    static APVTS::ParameterLayout createParameterLayout();
private:
    struct PitchChannel
    {
        juce::AudioBuffer<float> delay;
        int write = 0;
        double phase = 0.0;
        float envelope = 0.0f;
        float gateGain = 1.0f;
        float denoiseGain = 1.0f;
        juce::dsp::IIR::Filter<float> lowPass;
    };
    std::array<PitchChannel, 2> pitch;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> transposeSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> inputGainSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> outputGainSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> focusSmooth;
    double sr = 44100.0;
    int delaySize = 8192;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReTuneAudioProcessor)
};
