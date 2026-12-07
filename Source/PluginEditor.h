#pragma once

#include <array>
#include <memory>
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace sk
{
    const juce::Colour ink   (0xff0b0a0c);
    const juce::Colour blood (0xff8c1420);
    const juce::Colour bone  (0xffd9d2c3);
    const juce::Colour ash   (0xff6f6a68);
    const juce::Colour dusk  (0xff5a2f70);

    inline juce::Font mono (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions ("Courier New", size, bold ? juce::Font::bold : juce::Font::plain));
    }
}

// Jagged, scratched-up knobs
class GrungeLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GrungeLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, sk::bone.withAlpha (0.7f));
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId, sk::bone);
    }

    juce::Font getLabelFont (juce::Label&) override { return sk::mono (13.0f, true); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float a0, float a1, juce::Slider& s) override
    {
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
        const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float ang = a0 + pos * (a1 - a0);

        auto pt = [&] (float a, float rad)
        {
            return juce::Point<float> (c.x + rad * std::sin (a), c.y - rad * std::cos (a));
        };

        juce::Random rnd (s.getName().hashCode()); // same wobble every repaint

        // ragged tick ring: lit in dried blood up to the current value
        const int ticks = 40;
        for (int i = 0; i < ticks; ++i)
        {
            const float t = (float) i / (float) (ticks - 1);
            const float a = a0 + t * (a1 - a0);
            const float len = 3.0f + rnd.nextFloat() * 8.0f;
            const bool lit = a <= ang + 0.001f;
            g.setColour (lit ? sk::blood.brighter (0.4f) : sk::ash.withAlpha (0.45f));
            g.drawLine (juce::Line<float> (pt (a, R - len), pt (a, R)), lit ? 1.8f : 1.0f);
        }

        // cracked, uneven knob body
        const float br = R * 0.62f;
        juce::Path body;
        const int n = 22;
        for (int i = 0; i < n; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / (float) n;
            const float rad = br * (0.93f + rnd.nextFloat() * 0.14f);
            auto p = pt (a, rad);
            if (i == 0) body.startNewSubPath (p);
            else        body.lineTo (p);
        }
        body.closeSubPath();

        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1f1b20), c.x - br * 0.4f, c.y - br * 0.5f,
                                                 juce::Colour (0xff050405), c.x + br * 0.6f, c.y + br * 0.7f, false));
        g.fillPath (body);
        g.setColour (sk::bone.withAlpha (0.35f));
        g.strokePath (body, juce::PathStrokeType (1.2f));

        // pointer: bone-white scratch with a blood dot
        g.setColour (sk::bone);
        g.drawLine (juce::Line<float> (pt (ang, br * 0.15f), pt (ang, br * 0.92f)), 2.6f);
        g.setColour (sk::blood.brighter (0.3f));
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (pt (ang, br * 0.92f)));
    }
};

class SigilkoreAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SigilkoreAudioProcessorEditor (SigilkoreAudioProcessor&);
    ~SigilkoreAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };

    void buildBackground();

    SigilkoreAudioProcessor& proc;
    GrungeLookAndFeel laf;
    juce::Image bg;
    std::array<Knob, 8> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SigilkoreAudioProcessorEditor)
};
