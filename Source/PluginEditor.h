#pragma once
#include <JuceHeader.h>
#include <array>
#include <cstdint>
#include <utility>
#include <vector>

struct SynthVoice
{
    bool active = false;
    int midiNote = -1;
    uint64_t age = 0;
    float velocity = 0.0f;
    float currentFreq = 220.0f;
    float targetFreq = 220.0f;

    float sawPhase[4] = { 0.f, 0.f, 0.f, 0.f };
    float subPhase = 0.f;
    float sqPhase = 0.f;
    float triPhase = 0.f;
    float fmCarPhase = 0.f;
    float fmModPhase = 0.f;
    float fmMod2Phase = 0.f;
    float vibPhase = 0.f;
    float orgPhase[4] = { 0.f, 0.f, 0.f, 0.f };
    float hybPhase[3] = { 0.f, 0.f, 0.f };

    juce::ADSR ampEnv;
    juce::ADSR fltEnv;
    juce::ADSR pitchEnv;
    juce::dsp::StateVariableTPTFilter<float> filterL;
    juce::dsp::StateVariableTPTFilter<float> filterR;
};

class Perreo2KSjuce::AudioProcessor();
    ~Perreo2KSynthAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void handleNoteOn(int note, int vel, bool isMono);
    void handleNoteOff(int note, bool isMono);

    static constexpr int kNumVoices = 8;
    std::array<SynthVoice, kNumVoices> voices;
    uint64_t noteCounter = 0;

    std::vector<std::pair<int, int>> monoStack;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayL { 192000 };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayR { 192000 };
    float delayFbL = 0.0f;
    float delayFbR = 0.0f;

    juce::Reverb reverb;
    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Perreo2KSynthAudioProcessor)
};
