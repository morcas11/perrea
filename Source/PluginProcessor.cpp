#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
constexpr float kTwoPi = 6.28318530718f;

inline float polyBlep(float t, float dt)
{
    if (t < dt)
    {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt)
    {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

inline float nextSaw(float& phase, float freq, float sr)
{
    const float dt = freq / sr;
    phase += dt;
    if (phase >= 1.0f) phase -= 1.0f;
    float y = 2.0f * phase - 1.0f;
    y -= polyBlep(phase, dt);
    return y;
}

inline float nextPulse(float& phase, float freq, float sr, float pw)
{
    const float dt = freq / sr;
    phase += dt;
    if (phase >= 1.0f) phase -= 1.0f;
    float y = (phase < pw) ? 1.0f : -1.0f;
    y += polyBlep(phase, dt);
    float p2 = phase + (1.0f - pw);
    if (p2 >= 1.0f) p2 -= 1.0f;
    y -= polyBlep(p2, dt);
    return y;
}

inline float nextTri(float& phase, float freq, float sr)
{
    phase += freq / sr;
    if (phase >= 1.0f) phase -= 1.0f;
    return 1.0f - 4.0f * std::abs(phase - 0.5f);
}

inline float nextSine(float& phase, float freq, float sr)
{
    phase += freq / sr;
    if (phase >= 1.0f) phase -= 1.0f;
    return std::sin(phase * kTwoPi);
}

inline float midiToHz(int note)
{
    return 440.0f * std::pow(2.0f, (static_cast<float>(note) - 69.0f) / 12.0f);
}
} // namespace

Perreo2KSynthAudioProcessor::Perreo2KSynthAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    monoStack.reserve(16);
}

juce::AudioProcessorValueTreeState::ParameterLayout Perreo2KSynthAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "engine", 1 }, "Engine",
        juce::StringArray { "Supersaw", "Pluck", "Brass Stab", "FM Bell", "Perreo Bass", "Strings", "Whistle", "Organ", "Hybrid Pad", "Bi-Timbral" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "volume", 1 }, "Volume", juce::NormalisableRange<float>(-60.f, 12.f, 0.1f), -6.f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "cutoff", 1 }, "Cutoff", juce::NormalisableRange<float>(20.f, 20000.f, 1.f, 0.25f), 9500.f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "resonance", 1 }, "Resonance", juce::NormalisableRange<float>(0.f, 100.f, 0.1f), 20.f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "filterEnv", 1 }, "FilterEnv", juce::NormalisableRange<float>(0.f, 100.f, 0.1f), 45.f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
{ "detune", 1 }, "Detune", juce::NormalisableRange<float>(0.f, 100.f, 0.1f), 38.f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "punch", 1 }, "Punch", juce::NormalisableRange<float>(0.f, 100.f, 0.1f), 20.f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "drive", 1 }, "Drive", juce::NormalisableRange<float>(0.f, 100.f, 0.1f), 15.f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "attack", 1 }, "Attack", juce::NormalisableRange<float>(0.f, 2000.f, 1.f, 0.4f), 5.f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "decay", 1 }, "Decay", juce::NormalisableRange<float>(10.f, 3000.f, 1.f, 0.4f), 320.f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "sustain", 1 }, "Sustain", juce::NormalisableRange<float>(0.f, 100.f, 0.1f), 70.f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "release", 1 }, "Release", juce::NormalisableRange<float>(10.f, 4000.f, 1.f, 0.4f), 250.f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "delay", 1 }, "Delay", juce::NormalisableRange<float>(0.f, 100.f, 0.1f), 20.f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "reverb", 1 }, "Reverb", juce::NormalisableRange<float>(0.f, 100.f, 0.1f), 25.f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "glide", 1 }, "Glide", juce::NormalisableRange<float>(0.f, 400.f, 1.f, 0.5f), 0.f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "mono", 1 }, "Mono", false));

    return { params.begin(), params.end() };
}

void Perreo2KSynthAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    juce::dsp::ProcessSpec monoSpec { sampleRate, static_cast<juce::uint32>(samplesPerBlock), 1 };

    for (auto& v : voices)
    {
        v.active = false;
        v.midiNote = -1;
        v.ampEnv.setSampleRate(sampleRate);
        v.fltEnv.setSampleRate(sampleRate);
        v.pitchEnv.setSampleRate(sampleRate);
        v.ampEnv.reset();
        v.fltEnv.reset();
        v.pitchEnv.reset();
        v.filterL.prepare(monoSpec);
        v.filterR.prepare(monoSpec);
        v.filterL.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        v.filterR.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        v.filterL.reset();
        v.filterR.reset();
    }

    delayL.prepare(monoSpec);
    delayR.prepare(monoSpec);
    delayL.reset();
    delayR.reset();
    delayFbL = 0.0f;
    delayFbR = 0.0f;

    reverb.setSampleRate(sampleRate);
    reverb.reset();
    monoStack.clear();
}

void Perreo2KSynthAudioProcessor::releaseResources() {}

bool Perreo2KSynthAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void Perreo2KSynthAudioProcessor::handleNoteOn(int note, int vel, bool isMono)
{
    const float hz = midiToHz(note);
    const float vNorm = static_cast<float>(vel) / 127.0f;

    if (isMono)
    {
        for (int i = 1; i < kNumVoices; ++i)
        {
            voices[i].active = false;
            voices[i].ampEnv.reset();
        }
        if (monoStack.size() < 16)
            monoStack.push_back({ note, vel });

        auto& v = voices[0];
        const bool legato = (monoStack.size() > 1 && v.ampEnv.isActive());
        v.active = true;
        v.midiNote = note;
        v.velocity = vNorm;
        v.targetFreq = hz;
        if (!legato)
        {
            v.currentFreq = hz;
            v.ampEnv.noteOn();
            v.fltEnv.noteOn();
            v.pitchEnv.noteOn();
        }
        return;
    }

    int chosen = -1;
    uint64_t oldestAge = UINT64_MAX;
    int oldestIdx = 0;

    for (int i = 0; i < kNumVoices; ++i)
    {
        if (!voices[i].active)
        {
            chosen = i;
            break;
        }
        if (voices[i].age < oldestAge)
        {
            oldestAge = voices[i].age;
            oldestIdx = i;
        }
    }
    if (chosen < 0) chosen = oldestIdx;

    auto& v = voices[chosen];
    v.active = true;
    v.midiNote = note;
    v.age = ++noteCounter;
    v.velocity = vNorm;
    v.currentFreq = hz;
    v.targetFreq = hz;
    v.ampEnv.noteOn();
    v.fltEnv.noteOn();
    v.pitchEnv.noteOn();
}

void Perreo2KSynthAudioProcessor::handleNoteOff(int note, bool isMono)
{
    if (isMono && !monoStack.empty())
    {
        monoStack.erase(
            std::remove_if(monoStack.begin(), monoStack.end(),
                           [note](const std::pair<int, int>& item) { return item.first == note; }),
            monoStack.end());

        auto& v0 = voices[0];
        if (!monoStack.empty())
        {
            v0.targetFreq = midiToHz(monoStack.back().first);
            v0.velocity = static_cast<float>(monoStack.back().second) / 127.0f;
        }
        else
        {
            v0.ampEnv.noteOff();
            v0.fltEnv.noteOff();
            v0.pitchEnv.noteOff();
        }
        return;
    }

    for (auto& v : voices)
    {
        if (v.active && v.midiNote == note)
        {
            v.ampEnv.noteOff();
            v.fltEnv.noteOff();
            v.pitchEnv.noteOff();
        }
    }
}

void Perreo2KSynthAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,midiMessages)buffer.clear();

    const int numSamples = buffer.getNumSamples();
    const float sr = static_cast<float>(currentSampleRate);

    const int engine = static_cast<int>(apvts.getRawParameterValue("engine")->load());
    const float volume = juce::Decibels::decibelsToGain(apvts.getRawParameterValue("volume")->load());
    const float baseCutoff = apvts.getRawParameterValue("cutoff")->load();
    const float resPct = apvts.getRawParameterValue("resonance")->load() * 0.01f;
    const float fltEnvAmt = apvts.getRawParameterValue("filterEnv")->load() * 0.01f;
    const float detuneNorm = apvts.getRawParameterValue("detune")->load() * 0.01f;
    const float punchNorm = apvts.getRawParameterValue("punch")->load() * 0.01f;
    const float driveNorm = apvts.getRawParameterValue("drive")->load() * 0.01f;
    const float attackS = std::max(0.001f, apvts.getRawParameterValue("attack")->load() * 0.001f);
    const float decayS = std::max(0.01f, apvts.getRawParameterValue("decay")->load() * 0.001f);
    const float sustain = apvts.getRawParameterValue("sustain")->load() * 0.01f;
    const float releaseS = std::max(0.01f, apvts.getRawParameterValue("release")->load() * 0.001f);
    const float delayMix = apvts.getRawParameterValue("delay")->load() * 0.01f;
    const float reverbMix = apvts.getRawParameterValue("reverb")->load() * 0.01f;
    const float glideMs = apvts.getRawParameterValue("glide")->load();
    const bool isMono = apvts.getRawParameterValue("mono")->load() >= 0.5f;

    juce::ADSR::Parameters ampParams { attackS, decayS, sustain, releaseS };
    juce::fltParams { 0.001f, juce::jlimit(0.02f, 1.8f, decayS * 0.72f), sustain * 0.35f, releaseS };
    juce::ADSR::Parameters pitchParams { 0.0f, engine == 4 ? 0.075f : 0.028f, 0.0f, 0.02f };

    for (auto& v : voices)
    {
        v.ampEnv.setParameters(ampParams);
        v.fltEnv.setParameters(fltParams);
        v.pitchEnv.setParameters(pitchParams);
    }

    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm())
                if (*b > 1.0) bpm = *b;

    const float spb = sr * (60.0f / static_cast<float>(bpm));
    delayL.setDelay(juce::jlimit(1.0f, 190000.0f, spb * 0.75f));
    delayR.setDelay(juce::jlimit(1.0f, 190000.0f, spb * 0.50f));

    const float glideCoeff = glideMs > 0.5f ? std::exp(-1.0f / (glideMs * 0.001f * sr)) : 0.0f;
    const float resQ = 0.65f + resPct * 6.5f;
    const float fltOctaves = fltEnvAmt * 4.5f;
    const float detuneRatio = 0.002f + detuneNorm * 0.022f;

    auto midiIt = midiMessages.cbegin();
    auto* outL = buffer.getWritePointer(0);
    auto* outR = buffer.getWritePointer(1);

    for (int i = 0; i < numSamples; ++i)
    {
        while (midiIt != midiMessages.cend() && (*midiIt).samplePosition <= i)
        {
            const auto msg = (*midiIt).getMessage();
            if (msg.isNoteOn())       handleNoteOn(msg.getNoteNumber(), msg.getVelocity(), isMono);
            else if (msg.isNoteOff()) handleNoteOff(msg.getNoteNumber(), isMono);
            ++midiIt;
        }

        float mixL = 0.0f;
        float mixR = 0.0f;
        const int limit = isMono ? 1 : kNumVoices;

        for (int vIdx = 0; vIdx < limit; ++vIdx)
        {
            auto& v = voices[vIdx];
            if (!v.active) continue;

            const float amp = v.ampEnv.getNextSample();
            const float flt = v.fltEnv.getNextSample();
            const float pEnv = v.pitchEnv.getNextSample();

            if (!v.ampEnv.isActive())
            {
                v.active = false;
                continue;
            }

            if (glideCoeff > 0.0f)
                v.currentFreq = v.targetFreq + (v.currentFreq - v.targetFreq) * glideCoeff;
            else
                v.currentFreq = v.targetFreq;

            const float pMult = (engine == 4) ? (1.0f + pEnv * punchNorm * 2.5f) : (1.0f + pEnv * punchNorm * 0.35f);
            const float freq = juce::jlimit(20.0f, 18000.0f, v.currentFreq * pMult);

            if ((i & 15) == 0)
            {
                const float modCutoff = juce::jlimit(25.0f, 18500.0f, baseCutoff * std::pow(2.0f, flt * fltOctaves));
                v.filterL.setCutoffFrequency(modCutoff);
                v.filterR.setCutoffFrequency(modCutoff);
                v.filterL.setResonance(resQ);
                v.filterR.setResonance(resQ);
            }

            float sigL = 0.0f;
            float sigR = 0.0f;

            switch (engine)
            {
                case 0: // Supersaw
                {
                    const float s1 = nextSaw(v.sawPhase[0], freq * (1.0f - detuneRatio), sr);
                    const float s2 = nextSaw(v.sawPhase[1], freq * (1.0f - detuneRatio * 0.35f), sr);
                    const float s3 = nextSaw(v.sawPhase[2], freq * (1.0f + detuneRatio * 0.35f), sr);
                    const float s4 = nextSaw(v.sawPhase[3], freq * (1.0f + detuneRatio), sr);
                    const float sub = nextSine(v.subPhase, freq * 0.5f, sr) * 0.32f;
                    sigL = (s1 * 0.45f + s2 * 0.35f + s3 * 0.15f + s4 * 0.08f + sub) * 0.65f;
                    sigR = (s4 * 0.45f + s3 * 0.35f + s2 * 0.15f + s1 * 0.08f + sub) * 0.65f;
                    break;
                }
                case 1: // Pluck
                {
                    const float s1 = nextSaw(v.sawPhase[0], freq * (1.0f - detuneRatio * 0.5f), sr);
                    const float s2 = nextSaw(v.sawPhase[1], freq * (1.0f + detuneRatio * 0.5f), sr);
                    const float sq = nextPulse(v.sqPhase, freq, sr, 0.32f) * 0.45f;
                    sigL = (s1 * 0.65f + s2 * 0.25f + sq) * 0.60f;
                    sigR = (s2 * 0.65f + s1 * 0.25f + sq) * 0.60f;
                    break;
                }
                case 2: // Brass Stab
                {
                    const float s1 = nextSaw(v.sawPhase[0], freq * (1.0f - detuneRatio * 0.7f), sr);
                    const float s2 = nextSaw(v.sawPhase[1], freq, sr);
                    const float s3 = nextSaw(v.sawPhase[2], freq * (1.0f + detuneRatio * 0.7f), sr);
                    const float subSq = nextPulse(v.sqPhase, freq * 0.5f, sr, 0.45f) * 0.45f;
                    sigL = (s1 * 0.50f + s2 * 0.35f + s3 * 0.20f + subSq) * 0.62f;
                    sigR = (s3 * 0.50f + s2 * 0.35f + s1 * 0.20f + subSq) * 0.62f;
                    break;
                }
                case 3: // FM Bell
                {
                    v.fmModPhase += (freq * 2.0f) / sr;
                    if (v.fmModPhase >= 1.0f) v.fmModPhase -= 1.0f;
                    v.fmMod2Phase += (freq * 3.0f) / sr;
                    if (v.fmMod2Phase >= 1.0f) v.fmMod2Phase -= 1.0f;
                    const float fmIdx = (0.35f + 2.8f * flt) * (0.5f + detuneNorm);
                    const float modSig = std::sin(v.fmModPhase * kTwoPi) * fmIdx + std::sin(v.fmMod2Phase * kTwoPi) * (fmIdx * 0.4f);
                    v.fmCarPhase += freq / sr;
                    if (v.fmCarPhase >= 1.0f) v.fmCarPhase -= 1.0f;
                    sigL = std::sin(v.fmCarPhase * kTwoPi + modSig) * 0.75f;
                    sigR = std::sin((v.fmCarPhase + 0.004f * detuneNorm) * kTwoPi + modSig * 0.96f) * 0.75f;
                    break;
                }
                case 4: // Perreo Bass
                {
                    const float sub = nextSine(v.subPhase, freq, sr) * 0.75f;
                    const float tri = nextTri(v.triPhase, freq, sr) * 0.45f;
                    const float mL = nextSaw(v.sawPhase[0], freq * (1.0f - detuneRatio * 0.5f), sr) * 0.35f;
                    const float mR = nextSaw(v.sawPhase[1], freq * (1.0f + detuneRatio * 0.5f), sr) * 0.35f;
                    sigL = sub + tri + mL;
                    sigR = sub + tri + mR;
                    break;
                }
                case 5: // Strings
                {
                    v.vibPhase += 2.2f / sr;
                    if (v.vibPhase >= 1.0f) v.vibPhase -= 1.0f;
                    const float ch = std::sin(v.vibPhase * kTwoPi) * (0.002f * (0.3f + detuneNorm));
                    const float s1 = nextSaw(v.sawPhase[0], freq * (1.0f - detuneRatio * 0.9f + ch), sr);
                    const float s2 = nextSaw(v.sawPhase[1], freq * (1.0f - detuneRatio * 0.25f - ch), sr);
                    const float s3 = nextSaw(v.sawPhase[2], freq * (1.0f + detuneRatio * 0.25f + ch), sr);
                    const float s4 = nextSaw(v.sawPhase[3], freq * (1.0f + detuneRatio * 0.9f - ch), sr);
                    sigL = (s1 * 0.45f + s2 * 0.35f + s3 * 0.20f) * 0.58f;
                    sigR = (s4 * 0.45f + s3 * 0.35f + s2 * 0.20f) * 0.58f;
                    break;
                }
                case 6: // Whistle
                {
                    v.vibPhase += 5.5f / sr;
                    if (v.vibPhase >= 1.0f) v.vibPhase -= 1.0f;
                    const float vf = freq * (1.0f +* kTwoPi) * (0.005f + detuneNorm * 0.007f));
                    const float s = nextSine(v.subPhase, vf, sr) * 0.72f + nextTri(v.triPhase, vf, sr) * 0.28f;
                    sigL = s * 0.85f;
                    sigR = s * 0.85f;
                    break;
                }
                case 7: // Organ
                {
                    const float h1 = nextSine(v.orgPhase[0], freq, sr) * 0.55f;
                    const float h2 = nextSine(v.orgPhase[1], freq * 2.0f, sr) * 0.38f;
                    const float h3 = nextSine(v.orgPhase[2], freq * 3.0f, sr) * (0.22f + 0.35f * flt);
                    const float h4 = nextSine(v.orgPhase[3], freq * 4.0f * (1.0f + detuneRatio * 0.15f), sr) * 0.16f;
                    sigL = (h1 + h2 + h3 + h4 * 0.7f) * 0.65f;
                    sigR = (h1 + h2 + h3 * 0.9f + h4 * 1.1f) * 0.65f;
                    break;
                }
                case 8: // Hybrid Pad
                {
                    v.vibPhase += 0.45f / sr;
                    if (v.vibPhase >= 1.0f) v.vibPhase -= 1.0f;
                    const float lfo = std::sin(v.vibPhase * kTwoPi);
                    const float drift = lfo * (0.0025f + detuneNorm * 0.003f);
                    const float d1 = nextSine(v.hybPhase[0], freq * (1.0f + drift * 0.5f), sr);
                    const float d2 = nextSine(v.hybPhase[1], freq * 2.0f * (1.0f - drift), sr);
                    const float d3 = nextSine(v.hybPhase[2], freq * 3.01f * (1.0f + drift), sr);
                    const float digL = d1 * 0.45f + d2 * (0.24f + 0.14f * lfo) + d3 * 0.18f;
                    const float digR = d1 * 0.42f + d2 * (0.24f - 0.14f * lfo) + d3 * 0.20f;
                    const float sL = nextSaw(v.sawPhase[0], freq * (1.0f - detuneRatio * 0.75f + drift), sr);
                    const float sR = nextSaw(v.sawPhase[1], freq * (1.0f + detuneRatio * 0.75f - drift), sr);
                    const float sub = nextTri(v.triPhase, freq * 0.5f, sr) * 0.30f;
                    sigL = (digL * 0.52f + (sL * 0.42f + sub) * 0.58f) * 0.68f;
                    sigR = (digR * 0.52f + (sR * 0.42f + sub) * 0.58f) * 0.68f;
                    break;
                }
                default: // 9: Bi-Timbral
                {
                    v.vibPhase += 1.6f / sr;
                    if (v.vibPhase >= 1.0f) v.vibPhase -= 1.0f;
                    const float pwm = 0.32f + 0.18f * std::sin(v.vibPhase * kTwoPi);
                    v.hybPhase[0] += freq / sr;
                    if (v.hybPhase[0] >= 1.0f) v.hybPhase[0] -= 1.0f;
                    const float syncMult = 1.0f + flt * (1.5f + detuneNorm * 2.0f);
                    const float dig = std::sin(v.hybPhase[0] * syncMult * kTwoPi) * (1.0f - v.hybPhase[0] * 0.45f);
                    const float s1 = nextSaw(v.sawPhase[0], freq * (1.0f - detuneRatio * 0.5f), sr);
                    const float s2 = nextSaw(v.sawPhase[1], freq * (1.0f + detuneRatio * 0.5f), sr);
                    const float subSq = nextPulse(v.sqPhase, freq * 0.5f, sr, pwm) * 0.38f;
                    sigL = (dig * 0.44f + s1 * 0.46f + s2 * 0.14f + subSq) * 0.64f;
                    sigR = (dig * 0.44f + s2 * 0.46f + s1 * 0.14f + subSq) * 0.64f;
                    break;
                }
            }

            const float g = amp * v.velocity;
            mixL += v.filterL.processSample(0, sigL) * g;
            mixR += v.filterR.processSample(0, sigR) * g;
        }

        const float driveGain = 1.0f + driveNorm * 3.5f;
        const float comp = 1.0f / (1.0f + driveNorm * 0.45f);
        float dryL = std::tanh(mixL * 0.38f * driveGain) * comp;
        float dryR = std::tanh(mixR * 0.38f * driveGain) * comp;

        const float dL = delayL.popSample(0);
        const float dR = delayR.popSample(0);
        delayL.pushSample(0, dryL + delayFbR * 0.42f);
        delayR.pushSample(0, dryR + delayFbL * 0.42f);
        delayFbL = dL;
        delayFbR = dR;

        outL[i] = (dryL + dL * delayMix * 0.65f) * volume;
        outR[i] = (dryR + dR * delayMix * 0.65f) * volume;
    }

    if (reverbMix > 0.001f)
    {
        juce::Reverb::Parameters rParams;
        rParams.roomSize = 0.72f;
        rParams.damping = 0.38f;
        rParams.wetLevel = reverbMix * 0.65f;
        rParams.dryLevel = 1.0f - reverbMix * 0.30f;
        rParams.width = 1.0f;
        reverb.setParameters(rParams);
        reverb.processStereo(outL, outR, numSamples);
    }

    for (int i = 0; i < numSamples; ++i)
    {
        outL[i] = juce::jlimit(-1.0f, 1.0f, outL[i]);
        outR[i] = juce::jlimit(-1.0f, 1.0f, outR[i]);
    }
}

juce::AudioProcessorEditor* Perreo2KSynthAudioProcessor::createEditor()
{
    return new Perreo2KSynthAudioProcessorEditor(*this);
}

void Perreo2KSynthAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void Perreo2KSynthAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Perreo2KSynthAudioProcessor();
}
