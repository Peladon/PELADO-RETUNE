#include "PluginEditor.h"

ReTuneAudioProcessorEditor::ReTuneAudioProcessorEditor (ReTuneAudioProcessor& p)
 : AudioProcessorEditor (&p), processor (p)
{
    setSize (760, 590);
    auto setupKnob = [this](juce::Slider& s, juce::Label& l, const juce::String& name)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
        s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffe34b50));
        s.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff55545a));
        s.setColour (juce::Slider::thumbColourId, juce::Colour (0xffff7777));
        s.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff17171b));
        s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible (s);
        l.setText (name, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, juce::Colour (0xffeeeeef));
        l.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        addAndMakeVisible (l);
    };
    setupKnob (transpose, transposeLabel, "TRANSPOSE");
    setupKnob (blend, blendLabel, "BLEND");
    setupKnob (focus, focusLabel, "FOCUS DRIVE");
    setupKnob (threshold, thresholdLabel, "THRESHOLD");
    setupKnob (amount, amountLabel, "GATE AMOUNT");
    setupKnob (denoise, denoiseLabel, "PICKUP DENOISE");
    setupKnob (input, inputLabel, "INPUT");
    setupKnob (mix, mixLabel, "MIX");
    setupKnob (output, outputLabel, "OUTPUT");

    aTranspose = std::make_unique<Attachment>(processor.parameters, "transpose", transpose);
    aBlend = std::make_unique<Attachment>(processor.parameters, "blend", blend);
    aFocus = std::make_unique<Attachment>(processor.parameters, "focus", focus);
    aThreshold = std::make_unique<Attachment>(processor.parameters, "threshold", threshold);
    aAmount = std::make_unique<Attachment>(processor.parameters, "amount", amount);
    aDenoise = std::make_unique<Attachment>(processor.parameters, "denoise", denoise);
    aInput = std::make_unique<Attachment>(processor.parameters, "input", input);
    aMix = std::make_unique<Attachment>(processor.parameters, "mix", mix);
    aOutput = std::make_unique<Attachment>(processor.parameters, "output", output);

    title.setText (processor.getName(), juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (27.0f, juce::Font::bold)));
    title.setColour (juce::Label::textColourId, juce::Colour (0xffff555b));
    addAndMakeVisible (title);
    preset.setText ("METAL / DEFAULT", juce::dontSendNotification);
    preset.setColour (juce::Label::textColourId, juce::Colours::white);
    preset.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (preset);
    for (auto* b : { &presetPrev, &presetNext, &saveButton, &powerButton }) addAndMakeVisible (b);
    presetPrev.setButtonText ("<");
    presetNext.setButtonText (">");
    saveButton.setButtonText ("RESET");
    powerButton.setButtonText ("EFFECT ON");
    powerButton.setClickingTogglesState (true);
    powerButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff8f2028));
    aBypass = std::make_unique<ReTuneAudioProcessor::APVTS::ButtonAttachment>(processor.parameters, "effectOn", powerButton);
    auto setParameter = [this] (const juce::String& id, float value)
    {
        if (auto* parameter = processor.parameters.getParameter (id))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
    };
    auto loadMetal = [setParameter] (bool deep)
    {
        setParameter ("transpose", -12.0f);
        setParameter ("blend", 1.0f);
        setParameter ("focus", deep ? 0.20f : 0.12f);
        setParameter ("threshold", deep ? -50.0f : -55.0f);
        setParameter ("amount", deep ? 0.85f : 0.75f);
        setParameter ("denoise", deep ? 0.30f : 0.20f);
        setParameter ("input", 0.0f);
        setParameter ("mix", 1.0f);
        setParameter ("output", 0.0f);
    };
    presetPrev.onClick = [this, loadMetal] { loadMetal (false); preset.setText ("METAL / RHYTHM  -12", juce::dontSendNotification); };
    presetNext.onClick = [this, loadMetal] { loadMetal (true); preset.setText ("METAL / DEEP  -12", juce::dontSendNotification); };
    saveButton.onClick = [this, setParameter]
    {
        setParameter ("transpose", -12.0f);
        setParameter ("blend", 1.0f);
        setParameter ("focus", 0.15f);
        setParameter ("threshold", -55.0f);
        setParameter ("amount", 0.75f);
        setParameter ("denoise", 0.20f);
        setParameter ("input", 0.0f);
        setParameter ("mix", 1.0f);
        setParameter ("output", 0.0f);
        preset.setText ("DEFAULT SETTINGS", juce::dontSendNotification);
    };
}
void ReTuneAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff09090b));
    g.setColour (juce::Colour (0xff1b1b20));
    g.fillRoundedRectangle (juce::Rectangle<float>(115, 112, 530, 435), 16.0f);
    g.setColour (juce::Colour (0xff38383f));
    g.drawRoundedRectangle (juce::Rectangle<float>(119, 116, 522, 427), 14.0f, 2.0f);
    g.setColour (juce::Colour (0xff24242b));
    for (int x = 135; x < 630; x += 58)
        g.drawLine ((float)x, 130.0f, (float)(x + 210), 520.0f, 1.0f);
    g.setColour (juce::Colour (0xffff4b52));
    g.setFont (juce::Font (juce::FontOptions (39.0f, juce::Font::bold)));
    g.drawFittedText (processor.getName(), 150, 460, 460, 52, juce::Justification::centred, 1);
    g.setColour (juce::Colour (0xffeeeeee));
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawFittedText ("UNDER MUSIC AUDIO  •  CLEAN DI PITCH TRANSPOSER", 150, 520, 460, 18, juce::Justification::centred, 1);
}
void ReTuneAudioProcessorEditor::resized()
{
    title.setBounds (22, 18, 220, 42);
    presetPrev.setBounds (330, 22, 30, 28);
    preset.setBounds (365, 22, 170, 28);
    presetNext.setBounds (540, 22, 30, 28);
    saveButton.setBounds (585, 22, 70, 28);
    inputLabel.setBounds (650, 4, 80, 20); input.setBounds (650, 20, 80, 75);
    mixLabel.setBounds (650, 82, 80, 20); mix.setBounds (650, 96, 80, 75);
    outputLabel.setBounds (650, 158, 80, 20); output.setBounds (650, 172, 80, 75);
    const int w = 145, h = 140, x0 = 145, y0 = 135;
    transpose.setBounds (x0, y0, w, 100); transposeLabel.setBounds (x0, y0+98, w, 22);
    blend.setBounds (x0+w, y0, w, 100); blendLabel.setBounds (x0+w, y0+98, w, 22);
    focus.setBounds (x0+2*w, y0, w, 100); focusLabel.setBounds (x0+2*w, y0+98, w, 22);
    threshold.setBounds (x0, y0+h, w, 100); thresholdLabel.setBounds (x0, y0+h+98, w, 22);
    amount.setBounds (x0+w, y0+h, w, 100); amountLabel.setBounds (x0+w, y0+h+98, w, 22);
    denoise.setBounds (x0+2*w, y0+h, w, 100); denoiseLabel.setBounds (x0+2*w, y0+h+98, w, 22);
    powerButton.setBounds (330, 550, 100, 28);
}
