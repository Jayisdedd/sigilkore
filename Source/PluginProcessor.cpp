#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

SigilkoreAudioProcessor::SigilkoreAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout SigilkoreAudioProcessor::createLayout()
{
    using F = juce::AudioParameterFloat;
    using R = juce::NormalisableRange<float>;
    using ID = juce::ParameterID;

    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<F> (ID { "drive", 1 },  "Pain",   R (0.0f, 1.0f, 0.001f), 0.55f));
    layout.add (std::make_unique<F> (ID { "bits", 1 },   "Rot",    R (1.0f, 16.0f, 0.01f), 6.0f));
    layout.add (std::make_unique<F> (ID { "rate", 1 },   "Decay",  R (1.0f, 64.0f, 0.01f, 0.4f), 4.0f));
    layout.add (std::make_unique<F> (ID { "grit", 1 },   "Static", R (0.0f, 1.0f, 0.001f), 0.15f));
    layout.add (std::make_unique<F> (ID { "tone", 1 },   "Murk",   R (400.0f, 20000.0f, 1.0f, 0.35f), 9000.0f));
    layout.add (std::make_unique<F> (ID { "glitch", 1 }, "Glitch", R (0.0f, 1.0f, 0.001f), 0.12f));
    layout.add (std::make_unique<F> (ID { "mix", 1 },    "Ghost",  R (0.0f, 1.0f, 0.001f), 1.0f));
    layout.add (std::make_unique<F> (ID { "out", 1 },    "Void",   R (-24.0f, 6.0f, 0.1f), -4.0f));
    return layout;
}

bool SigilkoreAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& o = layouts.getMainOutputChannelSet();
    if (o != juce::AudioChannelSet::mono() && o != juce::AudioChannelSet::stereo())
        return false;
    return o == layouts.getMainInputChannelSet();
}

void SigilkoreAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };

    lp.prepare (spec);
    lp.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    lp.reset();

    hp.prepare (spec);
    hp.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    hp.setCutoffFrequency (35.0f);
    hp.reset();

    sliceLen = juce::jmax (64, (int) (sampleRate * 0.07)); // ~70 ms stutter slices
    for (auto& b : stutterBuf)
        b.assign ((size_t) sliceLen, 0.0f);

    slicePos = 0;
    frozen = false;
    held = { 0.0f, 0.0f };
    rateAcc = 0.0f;

    driveSm.reset (sampleRate, 0.02);
    mixSm.reset (sampleRate, 0.02);
    outSm.reset (sampleRate, 0.02);
    driveSm.setCurrentAndTargetValue (apvts.getRawParameterValue ("drive")->load());
    mixSm.setCurrentAndTargetValue (apvts.getRawParameterValue ("mix")->load());
    outSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("out")->load()));
}

void SigilkoreAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    for (int c = numCh; c < buffer.getNumChannels(); ++c)
        buffer.clear (c, 0, numSamples);

    auto param = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    driveSm.setTargetValue (param ("drive"));
    mixSm.setTargetValue (param ("mix"));
    outSm.setTargetValue (juce::Decibels::decibelsToGain (param ("out")));

    const float bits   = param ("bits");
    const float rate   = juce::jmax (1.0f, param ("rate"));
    const float grit   = param ("grit");
    const float glitch = param ("glitch");
    lp.setCutoffFrequency (param ("tone"));

    const float step = 2.0f / std::pow (2.0f, bits); // quantiser step across -1..1

    for (int i = 0; i < numSamples; ++i)
    {
        const float drv  = driveSm.getNextValue();
        const float mix  = mixSm.getNextValue();
        const float outG = outSm.getNextValue();

        const float preGain = 1.0f + drv * 6.0f + drv * drv * 60.0f;
        const float bias    = 0.3f * drv; // asymmetry = uglier harmonics

        // sample-rate reduction clock (shared across channels)
        rateAcc += 1.0f;
        const bool grab = rateAcc >= rate;
        if (grab)
            rateAcc = std::fmod (rateAcc, rate);

        // glitch: at each slice boundary, maybe freeze and repeat the previous slice
        if (++slicePos >= sliceLen)
        {
            slicePos = 0;
            frozen = rng.nextFloat() < glitch * 0.5f;
        }

        for (int ch = 0; ch < numCh; ++ch)
        {
            float* d = buffer.getWritePointer (ch);
            const float dry = d[i];

            // pain: asymmetric saturation into a hard clip
            float x = std::tanh (dry * preGain + bias) - std::tanh (bias);
            x = juce::jlimit (-0.85f, 0.85f, x * 1.3f);

            // decay: sample & hold decimation
            if (grab) held[(size_t) ch] = x;
            x = held[(size_t) ch];

            // static: noise injected right before quantising so it crackles
            x += (rng.nextFloat() * 2.0f - 1.0f) * grit * 0.2f;

            // rot: bitcrush
            x = step * std::floor (x / step + 0.5f);

            // murk: kill the sub rumble and tame the fizz
            x = hp.processSample (ch, x);
            x = lp.processSample (ch, x);

            // glitch stutter
            auto& sb = stutterBuf[(size_t) ch];
            if (frozen) x = sb[(size_t) slicePos];
            else        sb[(size_t) slicePos] = x;

            d[i] = juce::jlimit (-1.0f, 1.0f, (dry * (1.0f - mix) + x * mix) * outG);
        }
    }
}

juce::AudioProcessorEditor* SigilkoreAudioProcessor::createEditor()
{
    return new SigilkoreAudioProcessorEditor (*this);
}

void SigilkoreAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void SigilkoreAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SigilkoreAudioProcessor();
}
