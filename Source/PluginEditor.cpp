#include "PluginEditor.h"

namespace
{
    // occult-ish scribble: double circle, inverted triangle, a few random slashes
    void drawSigil (juce::Graphics& g, juce::Rectangle<float> a, int seed, juce::Colour col)
    {
        juce::Random r (seed);
        const auto c = a.getCentre();
        const float R = a.getWidth() * 0.5f;

        juce::Path p;
        p.addEllipse (a);
        p.addEllipse (a.reduced (R * 0.12f));

        juce::Path tri;
        for (int i = 0; i < 3; ++i)
        {
            const float ang = juce::MathConstants<float>::halfPi + (float) i * juce::MathConstants<float>::twoPi / 3.0f;
            const juce::Point<float> pt (c.x + R * 0.88f * std::cos (ang), c.y + R * 0.88f * std::sin (ang));
            if (i == 0) tri.startNewSubPath (pt);
            else        tri.lineTo (pt);
        }
        tri.closeSubPath();
        p.addPath (tri);

        for (int i = 0; i < 6; ++i)
        {
            const float a1 = r.nextFloat() * juce::MathConstants<float>::twoPi;
            const float a2 = r.nextFloat() * juce::MathConstants<float>::twoPi;
            p.startNewSubPath (c.x + R * 0.88f * std::cos (a1), c.y + R * 0.88f * std::sin (a1));
            p.lineTo          (c.x + R * 0.88f * std::cos (a2), c.y + R * 0.88f * std::sin (a2));
        }

        // little cross on top
        p.startNewSubPath (c.x, a.getY() - R * 0.18f);
        p.lineTo          (c.x, a.getY() + R * 0.02f);
        p.startNewSubPath (c.x - R * 0.06f, a.getY() - R * 0.12f);
        p.lineTo          (c.x + R * 0.06f, a.getY() - R * 0.12f);

        g.setColour (col);
        g.strokePath (p, juce::PathStrokeType (1.2f));
    }

    enum Kind { Pct, Bits, Rate, Hz, Db };
    struct Spec { const char* id; const char* name; Kind kind; };

    const Spec specs[] = {
        { "drive",  "pain",   Pct  },
        { "bits",   "rot",    Bits },
        { "rate",   "decay",  Rate },
        { "grit",   "static", Pct  },
        { "tone",   "murk",   Hz   },
        { "glitch", "glitch", Pct  },
        { "mix",    "ghost",  Pct  },
        { "out",    "void",   Db   },
    };
}

SigilkoreAudioProcessorEditor::SigilkoreAudioProcessorEditor (SigilkoreAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        const auto& sp = specs[i];

        k.slider.setName (sp.id);
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 18);
        k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                      juce::MathConstants<float>::pi * 2.8f, true);

        switch (sp.kind)
        {
            case Pct:
                k.slider.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + "%"; };
                k.slider.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue() / 100.0; };
                break;
            case Bits:
                k.slider.setNumDecimalPlacesToDisplay (1);
                k.slider.setTextValueSuffix (" bit");
                break;
            case Rate:
                k.slider.textFromValueFunction = [] (double v) { return "/" + juce::String (v, 1); };
                k.slider.valueFromTextFunction = [] (const juce::String& t) { return t.fromFirstOccurrenceOf ("/", false, false).getDoubleValue(); };
                break;
            case Hz:
                k.slider.textFromValueFunction = [] (double v)
                {
                    return v >= 1000.0 ? juce::String (v / 1000.0, 1) + "k" : juce::String (juce::roundToInt (v)) + "hz";
                };
                k.slider.valueFromTextFunction = [] (const juce::String& t)
                {
                    return t.getDoubleValue() * (t.containsIgnoreCase ("k") ? 1000.0 : 1.0);
                };
                break;
            case Db:
                k.slider.setNumDecimalPlacesToDisplay (1);
                k.slider.setTextValueSuffix (" db");
                break;
        }

        k.label.setText (sp.name, juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centred);

        addAndMakeVisible (k.slider);
        addAndMakeVisible (k.label);

        k.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, sp.id, k.slider);
    }

    setSize (720, 440);
}

SigilkoreAudioProcessorEditor::~SigilkoreAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void SigilkoreAudioProcessorEditor::buildBackground()
{
    const int w = getWidth(), h = getHeight();
    if (w <= 0 || h <= 0)
        return;

    bg = juce::Image (juce::Image::RGB, w, h, false);
    juce::Random r (1337);

    {   // film grain
        juce::Image::BitmapData d (bg, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                int v = 10 + r.nextInt (16);
                if (r.nextInt (400) == 0) v += 40; // dust specks
                d.setPixelColour (x, y, juce::Colour ((juce::uint8) v, (juce::uint8) (v - 2), (juce::uint8) (v + 3)));
            }
    }

    juce::Graphics g (bg);

    // vignette
    g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, w * 0.5f, h * 0.5f,
                                             juce::Colours::black.withAlpha (0.88f), 0.0f, 0.0f, true));
    g.fillAll();

    // scratches
    for (int i = 0; i < 70; ++i)
    {
        g.setColour (sk::bone.withAlpha (r.nextFloat() * 0.08f));
        const float x1 = r.nextFloat() * (float) w, y1 = r.nextFloat() * (float) h;
        g.drawLine (x1, y1, x1 + (r.nextFloat() - 0.5f) * 160.0f, y1 + (r.nextFloat() - 0.5f) * 40.0f, 0.6f);
    }

    // drips from the top edge
    for (int i = 0; i < 14; ++i)
    {
        const float x = r.nextFloat() * (float) w;
        const float len = 10.0f + r.nextFloat() * r.nextFloat() * 120.0f;
        const float t = 1.0f + r.nextFloat() * 2.5f;
        g.setColour (sk::blood.withAlpha (0.55f));
        g.fillRect (x, 0.0f, t, len);
        g.fillEllipse (x - t * 0.5f, len - t * 0.5f, t * 2.0f, t * 2.0f);
    }
}

void SigilkoreAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.drawImageAt (bg, 0, 0);

    // huge faint sigil behind the knobs
    drawSigil (g, juce::Rectangle<float> ((float) getWidth() * 0.5f - 170.0f, 105.0f, 340.0f, 340.0f),
               666, sk::blood.withAlpha (0.14f));

    // title with a misregistered, glitchy print look
    const auto title = juce::Rectangle<int> (24, 14, 420, 56);
    g.setFont (sk::mono (46.0f, true));
    g.setColour (sk::blood.withAlpha (0.85f));
    g.drawText ("sigilkore", title.translated (-2, 1), juce::Justification::centredLeft);
    g.setColour (sk::dusk.withAlpha (0.7f));
    g.drawText ("sigilkore", title.translated (2, -1), juce::Justification::centredLeft);
    g.setColour (sk::bone);
    g.drawText ("sigilkore", title, juce::Justification::centredLeft);

    g.setFont (sk::mono (12.0f));
    g.setColour (sk::ash);
    g.drawText ("bitcrush // 2020 // i miss everyone", 26, 66, 420, 16, juce::Justification::centredLeft);

    // small sigil by the title
    drawSigil (g, juce::Rectangle<float> ((float) getWidth() - 86.0f, 14.0f, 62.0f, 62.0f), 13, sk::bone.withAlpha (0.55f));

    // ragged divider
    juce::Random r (42);
    juce::Path rule;
    rule.startNewSubPath (16.0f, 88.0f);
    for (float x = 16.0f; x < (float) getWidth() - 16.0f; x += 6.0f + r.nextFloat() * 10.0f)
        rule.lineTo (x, 88.0f + (r.nextFloat() - 0.5f) * 4.0f);
    g.setColour (sk::blood.withAlpha (0.7f));
    g.strokePath (rule, juce::PathStrokeType (1.4f));

    g.setFont (sk::mono (11.0f));
    g.setColour (sk::ash.withAlpha (0.8f));
    g.drawText ("x_x   nobody is coming   x_x", 0, getHeight() - 24, getWidth(), 18, juce::Justification::centred);
}

void SigilkoreAudioProcessorEditor::resized()
{
    buildBackground();

    auto area = getLocalBounds();
    area.removeFromTop (92);
    area.removeFromBottom (26);
    area = area.reduced (10, 0);

    const int cw = area.getWidth() / 4;
    const int rh = area.getHeight() / 2;

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int row = (int) i / 4, col = (int) i % 4;
        auto cell = juce::Rectangle<int> (area.getX() + col * cw, area.getY() + row * rh, cw, rh).reduced (6);
        knobs[i].label.setBounds (cell.removeFromTop (20));
        knobs[i].slider.setBounds (cell);
    }
}
