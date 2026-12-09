#include "PluginEditor.h"

Perreo2KSynthAudioProcessorEditor::Perreo2KSynthAudioProcessorEditor(Perreo2KSynthAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(800, 600);

    engineBox.addItemList({ "Supersaw", "Pluck", "Brass Stab", "FM Bell", "Perreo Bass", "Strings", "Whistle", "Organ", "Hybrid Pad", "Bi-Timbral" }, 1);
    addAndMakeVisible(engineBox);
    engineAtt = std::make_unique<ComboAtt>(audioProcessor.apvts, "engine", engineBox);

    addAndMakeVisible(monoBtn);
    monoAtt = std::make_unique<BtnAtt>(audioProcessor.apvts, "mono", monoBtn);

    addAndMakeVisible(bank2KBtn);
    addAndMakeVisible(bankHybridBtn);
    bank2KBtn.onClick = [this] { currentBank = 0; refreshBankButtons(); };
    bankHybridBtn.onClick = [this] { currentBank = 1; refreshBankButtons(); };

    for (int i = 0; i < 16; ++i)
    {
        addAndMakeVisible(presetButtons[i]);
        presetButtons[i].onClick = [this, i] { applyPreset(currentBank * 16 + i); };
    }

    const auto cyan = juce::Colour::fromRGB(34, 211, 238);
    const auto amber = juce::Colour::fromRGB(245, 158, 11);
    const auto emerald = juce::Colour::fromRGB(52, 211, 153);
    const auto violet = juce::Colour::fromRGB(167, 139, 250);

    setupKnob(cutoffKnob, cutoffLbl, "CUTOFF", cyan);
    setupKnob(resoKnob, resoLbl, "RESO", cyan);
    setupKnob(fltEnvKnob, fltEnvLbl, "FLT ENV", cyan);
    setupKnob(detuneKnob, detuneLbl, "DETUNE", amber);
    setupKnob(punchKnob, punchLbl, "PUNCH", amber);
    setupKnob(glideKnob, glideLbl, "GLIDE", amber);

    setupKnob(attackKnob, attackLbl, "ATTACK", emerald);
    setupKnob(decayKnob, decayLbl, "DECAY", emerald);
    setupKnob(sustainKnob, sustainLbl, "SUSTAIN", emerald);
    setupKnob(releaseKnob, releaseLbl, "RELEASE", emerald);

    setupKnob(driveKnob, driveLbl, "DRIVE", juce::Colour::fromRGB(251, 113, 133));
    setupKnob(delayKnob, delayLbl, "DELAY", violet);
    setupKnob(reverbKnob, reverbLbl, "REVERB", violet);
    setupKnob(volumeKnob, volumeLbl, "VOLUME", amber);

    cutoffAtt = std::make_unique<SliderAtt>(audioProcessor.apvts, "cutoff", cutoffKnob);
    resoAtt = std::make_unique<SliderAtt>(audioProcessor.apvts, "resonance", resoKnob);
    fltEnvAtt = std::make_unique<SliderAtt>(audioProcessor.apvts, "filterEnv", fltEnvKnob);
    detuneAtt = std::make_unique<SliderAtt>(audioProcessor.apvts, "detune", detuneKnob);
    punchAtt = std::make_unique<SliderAtt>(audioProcessor.apvts, "punch", punchKnob);
    glideAtt = std::make_unique<SliderAtt>(audioProcessor.apvts, "glide", glideKnob);
    attackAtt = std::make_unique<SliderAtt>(audioProcessor.apvts, "attack", attackKnob);
    decayAtt = std::make_unique<SliderAtt>(audioProcessor.apvts, "decay", decayKnob);
    sustainAtt = std::make_unique<SliderAtt>(audioProcessor.apvts, "sustain", sustainKnob);
    releaseAtt = std::make_unique<SliderAtt>(audioProcessor.apvts, "release", releaseKnob);
    driveAtt = std::make_unique<SliderAtt>(audioProcessor.apvts, "drive", driveKnob);
    delayAtt = std::make_unique<SliderAtt>(audioProcessor.apvts, "delay", delayKnob);
    reverbAtt = std::make_unique<SliderAtt>(audioProcessor.apvts, "reverb", reverbKnob);
    volumeAtt = std::make_unique<SliderAtt>(audioProcessor.apvts, "volume", volumeKnob);

    refreshBankButtons();
}

void Perreo2KSynthAudioProcessorEditor::setupKnob(juce::Slider& slider, juce::Label& label, const juce::String& text, juaccent)
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 68, 16);
    slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
    slider.setColour(juce::Slider::thumbColourId, accent);
    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::label.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    label.setColour(juce::Label::textColourId,addAndMakeVisible(label);
}

void Perreo2KSynthAudioProcessorEditor::refreshBankButtons()
{
    const auto& presets = getFactoryPresets();
    bank2KBtn.setColour(juce::TextButton::buttonColourId, currentBank == 0 ? juce::Colour::fromRGB(180, 110, 15) : juce::Colour::fromRGB(30, 34, 42));
    bankHybridBtn.setColour(juce::TextButton::buttonColourId, currentBank == 1 ? juce::Colour::fromRGB(79, 70, 229) : juce::Colour::fromRGB(30, 34, 42));

    for (int i = 0; i < 16; ++i)
    {
        const int idx = currentBank * 16 + i;
        presetButtons[i].setButtonText(presets[idx].name);
        presetButtons[i].setColour(juce::TextButton::buttonColourId,
                                   idx == activePresetIdx ? juce::Colour::fromRGB(63, 63, 70) : juce::Colour::fromRGB(22, 24, 30));
    }
}

void Perreo2KSynthAudioProcessorEditor::applyPreset(int index)
{
    const auto& p = getFactoryPresets()[index];
    activePresetIdx = index;

    auto setParam = [this](const juce::String& id, float realVal)
    {
        if (auto* param = audioProcessor.apvts.getParameter(id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost(param->convertTo0to1(realVal));
            param->endChangeGesture();
        }
    };

    setParam("engine", static_cast<float>(p.engine));
    setParam("cutoff", p.cutoff);
    setParam("resonance", p.resonance);
    setParam("filterEnv", p.filterEnv);
    setParam("detune", p.detune);
    setParam("punch", p.punch);
    setParam("drive", p.drive);
    setParam("attack", p.attack);
    setParam("decay", p.decay);
    setParam("sustain", p.sustain);
    setParam("release", p.release);
    setParam("delay", p.delay);
    setParam("reverb", p.reverb);
    setParam("glide", p.glide);
    setParam("mono", p.mono ? 1.0f : 0.0f);

    refreshBankButtons();
    repaint();
}

void Perreo2KSynthAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour::fromRGB(16, 18, 24));
    g.setColour(juce::Colour::fromRGB(26, 29, 38));
    g.fillRoundedRectangle(14.f, 12.f, 772.f, 44.f, 8.f);
    g.fillRoundedRectangle(14.f, 68.f, 772.f, 200.f, 10.f);
    g.fillRoundedRectangle(14.f, 280.f, 316.f, 306.f, 10.f);
    g.fillRoundedRectangle(342.f, 280.f, 218.f, 306.f, 10.f);
    g.fillRoundedRectangle(572.f, 280.f, 214.f, 306.f, 10.f);

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(17.0f, juce::Font::bold)));
    g.drawText("PERREO 2K SYNTH", 26, 20, 220, 28, juce::Justification::centredLeft);

    const auto& preset = getFactoryPresets()[activePresetIdx];
    g.setColour(juce::Colour::fromRGB(245, 158, 11));
    g.setFont(juce::Font(juce::FontOptions(14.0f, juce::Font::bold)));
    g.drawText(preset.name, 26, 78, 230, 24, juce::Justification::centredLeft);

    g.setColour(juce::Colours::grey);
    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    g.drawText("FILTER & TONE", 26, 288, 200, 18, juce::Justification::centredLeft);
    g.drawText("AMP ENVELOPE", 354, 288, 180, 18, juce::Justification::centredLeft);
    g.drawText("FX & OUTPUT", 584, 288, 180, 18, juce::}

void Perreo2KSynthAudioProcessorEditor::resized()
{
    engineBox.setBounds(26, 114, 220, 28);
    monoBtn.setBounds(696, 20, 78, 28);
    bank2KBtn.setBounds(268, 76, 110, 24);
    bankHybridBtn.setBounds(386, 76, 110, 24);

    for (int i = 0; i < 16; ++i)
    {
        const int col = i % 4;
        const int row = i / 4;
        presetButtons[i].setBounds(268 + col * 127, 108 + row * 38, 121, 32);
    }

    auto placeKnob = [](juce::Slider& s, juce::Label& l, int x, int y)
    {
        l.setBounds(x, y, 86, 16);
        s.setBounds(x + 4, y + 18, 78, 88);
    };

    placeKnob(cutoffKnob, cutoffLbl, 24, 320);
    placeKnob(resoKnob, resoLbl, 128, 320);
    placeKnob(fltEnvKnob, fltEnvLbl, 232, 320);
    placeKnob(detuneKnob, detuneLbl, 24, 445);
    placeKnob(punchKnob, punchLbl, 128, 445);
    placeKnob(glideKnob, glideLbl, 232, 445);

    placeKnob(attackKnob, attackLbl, 354, 320);
    placeKnob(decayKnob, decayLbl, 460, 320);
    placeKnob(sustainKnob, sustainLbl, 354, 445);
    placeKnob(releaseKnob, releaseLbl, 460, 445);

    placeKnob(driveKnob, driveLbl, 582, 320);
    placeKnob(delayKnob, delayLbl, 686, 320);
    placeKnob(reverbKnob, reverbLbl, 582, 445);
    placeKnob(volumeKnob, volumeLbl, 686, 445);
}
