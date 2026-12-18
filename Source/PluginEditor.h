#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class ReTuneAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ReTuneAudioProcessorEditor (ReTuneAudioProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    ReTuneAudioProcessor& processor;
    juce::Label title, preset;
    juce::TextButton presetPrev, presetNext, saveButton, powerButton;
    juce::Slider transpose, blend, focus, threshold, amount, denoise, input, mix, output;
    juce::Label transposeLabel, blendLabel, focusLabel, thresholdLabel, amountLabel, denoiseLabel, inputLabel, mixLabel, outputLabel;
    using Attachment = ReTuneAudioProcessor::APVTS::SliderAttachment;
    std::unique_ptr<Attachment> aTranspose, aBlend, aFocus, aThreshold, aAmount, aDenoise, aInput, aMix, aOutput;
    std::unique_ptr<ReTuneAudioProcessor::APVTS::ButtonAttachment> aBypass;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReTuneAudioProcessorEditor)
};
