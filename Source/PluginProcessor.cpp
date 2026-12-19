#include "PluginProcessor.h"
#include "PluginEditor.h"

ReTuneAudioProcessor::ReTuneAudioProcessor()
 : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                  .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
   parameters (*this, nullptr, "PARAMETERS", createParameterLayout())
{}

ReTuneAudioProcessor::APVTS::ParameterLayout ReTuneAudioProcessor::createParameterLayout()
{
    APVTS::ParameterLayout p;
    p.add (std::make_unique<juce::AudioParameterFloat>("transpose", "Transpose", juce::NormalisableRange<float>(-12.0f, 12.0f, 1.0f), 0.0f));
    p.add (std::make_unique<juce::AudioParameterFloat>("blend", "Blend", 0.0f, 1.0f, 1.0f));
    p.add (std::make_unique<juce::AudioParameterFloat>("focus", "Focus Drive", 0.0f, 1.0f, 0.15f));
    p.add (std::make_unique<juce::AudioParameterFloat>("threshold", "Threshold", -80.0f, 0.0f, -55.0f));
    p.add (std::make_unique<juce::AudioParameterFloat>("amount", "Gate Amount", 0.0f, 1.0f, 0.75f));
    p.add (std::make_unique<juce::AudioParameterFloat>("denoise", "Pickup Denoise", 0.0f, 1.0f, 0.2f));
    p.add (std::make_unique<juce::AudioParameterFloat>("input", "Input", -18.0f, 18.0f, 0.0f));
    p.add (std::make_unique<juce::AudioParameterFloat>("mix", "Mix", 0.0f, 1.0f, 1.0f));
    p.add (std::make_unique<juce::AudioParameterFloat>("output", "Output", -18.0f, 18.0f, 0.0f));
    p.add (std::make_unique<juce::AudioParameterBool>("effectOn", "Effect On", true));
    return p;
}

void ReTuneAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    delaySize = juce::jmax (4096, (int) (sr * 0.12));

    // Smooth user-controlled changes to avoid pitch and gain discontinuities.
    transposeSmooth.reset (sr, 0.02);
    wetSmooth.reset (sr, 0.01);
    inputGainSmooth.reset (sr, 0.01);
    outputGainSmooth.reset (sr, 0.01);
    focusSmooth.reset (sr, 0.01);
    transposeSmooth.setCurrentAndTargetValue (parameters.getRawParameterValue("transpose")->load());
    wetSmooth.setCurrentAndTargetValue (parameters.getRawParameterValue("blend")->load()
                                      * parameters.getRawParameterValue("mix")->load());
    inputGainSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue("input")->load()));
    outputGainSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue("output")->load()));
    focusSmooth.setCurrentAndTargetValue (parameters.getRawParameterValue("focus")->load());
    for (auto& ch : pitch)
    {
        ch.delay.setSize (1, delaySize);
        ch.delay.clear();
        ch.write = 0;
        ch.phase = 0.0;
        ch.gateGain = ch.denoiseGain = 1.0f;
        ch.envelope = 0.0f;
        ch.lowPass.reset();
        auto coeff = juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, 14500.0);
        ch.lowPass.coefficients = coeff;
    }
}

void ReTuneAudioProcessor::releaseResources() {}

bool ReTuneAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    const auto out = l.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && in == out;
}

void ReTuneAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused (midi);
    juce::ScopedNoDenormals noDenormals;

    const int channels = juce::jmin (2, buffer.getNumChannels());
    const int numSamples = buffer.getNumSamples();

    transposeSmooth.setTargetValue (parameters.getRawParameterValue("transpose")->load());
    wetSmooth.setTargetValue (parameters.getRawParameterValue("blend")->load()
                            * parameters.getRawParameterValue("mix")->load());
    inputGainSmooth.setTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue("input")->load()));
    outputGainSmooth.setTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue("output")->load()));
    focusSmooth.setTargetValue (parameters.getRawParameterValue("focus")->load());

    const float threshold = parameters.getRawParameterValue("threshold")->load();
    const float gateAmount = parameters.getRawParameterValue("amount")->load();
    const float denoise = parameters.getRawParameterValue("denoise")->load();
    const bool effectOn = parameters.getRawParameterValue("effectOn")->load() > 0.5f;
    const float gateOpen = juce::Decibels::decibelsToGain (threshold);

    // Coefficients are constant for the whole block, not recomputed per sample.
    const float attack = 1.0f - std::exp (-1.0f / (0.004f * (float) sr));
    const float release = 1.0f - std::exp (-1.0f / (0.075f * (float) sr));
    constexpr float windowSeconds = 0.020f; // 20 ms window: lower delay than the former 35 ms.
    const float window = windowSeconds * (float) sr;

    // Sample-major processing advances shared smoothers exactly once per sample.
    // This keeps both stereo channels time-aligned.
    for (int i = 0; i < numSamples; ++i)
    {
        const float semis = transposeSmooth.getNextValue();
        const float wetMix = wetSmooth.getNextValue();
        const float dryMix = 1.0f - wetMix;
        const float inGain = inputGainSmooth.getNextValue();
        const float outGain = outputGainSmooth.getNextValue();
        const float focus = focusSmooth.getNextValue();
        const float ratio = std::pow (2.0f, semis / 12.0f);
        const float advance = 1.0f - ratio;

        for (int c = 0; c < channels; ++c)
        {
            auto* data = buffer.getWritePointer (c);
            auto& state = pitch[(size_t) c];

            const float original = data[i];
            const float input = original * inGain;
            const float level = std::abs (input);
            state.envelope += (level > state.envelope ? attack : release) * (level - state.envelope);

            const float targetGate = state.envelope >= gateOpen ? 1.0f : (1.0f - gateAmount);
            state.gateGain += (targetGate - state.gateGain) * (targetGate > state.gateGain ? 0.035f : 0.0025f);
            const float denoiseFloor = juce::jlimit (0.015f, 1.0f, 1.0f - denoise * 0.88f);
            const float targetDenoise = state.envelope > gateOpen * 0.65f ? 1.0f : denoiseFloor;
            state.denoiseGain += (targetDenoise - state.denoiseGain) * 0.003f;

            state.delay.setSample (0, state.write, input);

            // Lightweight dual-head time-domain shifter. This is a low-CPU
            // prototype; the shorter window trades some low-note smoothness
            // for lower added delay. It still requires listening/measurement.
            const float phaseA = (float) state.phase;
            float phaseB = phaseA + 0.5f;
            if (phaseB >= 1.0f)
                phaseB -= 1.0f;

            auto readTap = [&] (float phase)
            {
                const float delaySamples = 8.0f + phase * window;
                float pos = (float) state.write - delaySamples;
                if (pos < 0.0f)
                    pos += (float) delaySize;
                const int idx = (int) pos;
                const int next = (idx + 1) % delaySize;
                const float frac = pos - (float) idx;
                return state.delay.getSample (0, idx) * (1.0f - frac)
                     + state.delay.getSample (0, next) * frac;
            };

            const float a = readTap (phaseA);
            const float b = readTap (phaseB);
            const float wa = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * phaseA);
            const float wb = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * phaseB);
            const float shifted = std::abs (semis) < 0.001f
                                ? input
                                : (a * wa + b * wb) / juce::jmax (0.001f, wa + wb);

            if (std::abs (semis) >= 0.001f)
            {
                state.phase += (double) (advance / window);
                if (state.phase >= 1.0)
                    state.phase -= 1.0;
                else if (state.phase < 0.0)
                    state.phase += 1.0;
            }

            state.write = (state.write + 1) % delaySize;

            float wet = state.lowPass.processSample (shifted);
            const float drive = 1.0f + focus * 8.0f;
            wet = std::tanh (wet * drive) / std::tanh (drive);
            wet *= state.gateGain * state.denoiseGain;

            const float processed = (input * dryMix + wet * wetMix) * outGain;
            data[i] = effectOn ? processed : original;
        }
    }
}
void ReTuneAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, dest);
}
void ReTuneAudioProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}
juce::AudioProcessorEditor* ReTuneAudioProcessor::createEditor() { return new ReTuneAudioProcessorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReTuneAudioProcessor(); }
