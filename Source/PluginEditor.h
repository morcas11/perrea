#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Presets.h"
#include <array>

class Perreo2KSynthAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit Perreo2KSynthAudioProcessorEditor(Perreo2KSynthAudioProcessor&);
    ~Perreo2KSynthAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void applyPreset(int index);
    void refreshBankButtons();
    void setupKnob(juce::Slider& slider, juce::Label& label, const juce::String& text, juce::Colour accent);

    Perreo2KSynthAudioProcessor& audioProcessor;
    int currentBank = 0;
    int activePresetIdx = 0;

    juce::ComboBox engineBox;
    juce::ToggleButton monoBtn { "MONO" };
    juce::TextButton bank2KBtn { "PERREO 2K" };
    juce::TextButton bankHybridBtn { "HYBRID X" };
    std::array<juce::TextButton, 16> presetButtons;

    juce::Slider cutoffKnob, resoKnob, fltEnvKnob, detuneKnob, punchKnob, glideKnob;
    juce::Slider attackKnob, decayKnob, sustainKnob, releaseKnob;
    juce::Slider driveKnob, delayKnob, reverbKnob, volumeKnob;

    cutoffLbl, resoLbl, fltEnvLbl, detuneLbl, punchLbl, glideLbl;, decayLbl, sustainLbl, releaseLbl;
    juce::Label driveLbl, delayLbl, reverbLbl, volumeLbl;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BtnAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<ComboAtt> engineAtt;
    std::unique_ptr<BtnAtt> monoAtt;
    std::unique_ptr<SliderAtt> cutoffAtt, resoAtt, fltEnvAtt, detuneAtt, punchAtt, glideAtt;
    std::unique_ptr<SliderAtt> attackAtt, decayAtt, sustainAtt, releaseAtt;
    std::unique_ptr<SliderAtt> driveAtt, delayAtt, reverbAtt, volumeAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Perreo2KSynthAudioProcessorEditor)
};
