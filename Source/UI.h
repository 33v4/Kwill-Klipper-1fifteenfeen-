// Kwilm Klipper - UI building blocks (header-only).
// Look: studio-backdrop grey, black "hair", denim blue accents, wavy shirt stripes in the header.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "KlipperDSP.h"
#include "Presets.h"
#include "PluginProcessor.h"

namespace kwilm::ui
{

//==============================================================================
// Palette
inline juce::Colour ink()       { return juce::Colour (0xff090909); }   // the hair
inline juce::Colour paper()     { return juce::Colour (0xffe3e2de); }   // studio backdrop
inline juce::Colour panel()     { return juce::Colour (0xfff3f2ee); }
inline juce::Colour panelEdge() { return juce::Colour (0xffd0cec8); }
inline juce::Colour cream()     { return juce::Colour (0xfffaf8f2); }   // shirt stripes
inline juce::Colour denim()     { return juce::Colour (0xff2b4c7a); }   // the overalls
inline juce::Colour denimSoft() { return juce::Colour (0xff8ea7ca); }
inline juce::Colour denimPale() { return juce::Colour (0xffcbd5e2); }

inline juce::Font font (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions ("Segoe UI", height, bold ? juce::Font::bold : juce::Font::plain));
}

//==============================================================================
// Wavy cream stripes on black, a nod to the striped shirt.
inline void drawStripes (juce::Graphics& g, juce::Rectangle<float> area)
{
    g.setColour (ink());
    g.fillRect (area);

    const float thickness[3] = { 2.4f, 1.5f, 2.4f };
    const float baseY[3]     = { area.getY() + 2.6f, area.getY() + 6.0f, area.getY() + 9.4f };

    g.setColour (cream());
    for (int i = 0; i < 3; ++i)
    {
        juce::Path p;
        for (float x = area.getX(); x <= area.getRight() + 4.0f; x += 4.0f)
        {
            const float y = baseY[i] + std::sin (x * 0.05f + (float) i * 1.4f) * 1.1f;
            if (x <= area.getX()) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        g.strokePath (p, juce::PathStrokeType (thickness[i], juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    }
}

// Logo mark: a flat-top block of hair with a fade underneath.
inline void drawLogo (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (cream());
    juce::Path block;
    block.addRoundedRectangle (r.getX() + 5.0f, r.getY(), r.getWidth() - 10.0f, 17.0f, 3.5f);
    g.fillPath (block);

    const float alphas[4] = { 0.95f, 0.65f, 0.40f, 0.20f };
    for (int i = 0; i < 4; ++i)
    {
        const float inset = 8.0f + (float) i * 1.5f;
        g.setColour (cream().withAlpha (alphas[i]));
        g.fillRoundedRectangle (r.getX() + inset, r.getY() + 21.0f + (float) i * 4.2f, r.getWidth() - inset * 2.0f, 2.2f, 1.1f);
    }
}

//==============================================================================
class KwilmLookAndFeel : public juce::LookAndFeel_V4
{
public:
    KwilmLookAndFeel()
    {
        setColour (juce::PopupMenu::backgroundColourId,            ink());
        setColour (juce::PopupMenu::textColourId,                  cream());
        setColour (juce::PopupMenu::headerTextColourId,            denimSoft());
        setColour (juce::PopupMenu::highlightedBackgroundColourId, denim());
        setColour (juce::PopupMenu::highlightedTextColourId,       cream());
    }

    juce::Font getPopupMenuFont() override { return font (15.0f); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                           float startAngle, float endAngle, juce::Slider&) override
    {
        const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
        const float diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
        const auto area = bounds.withSizeKeepingCentre (diameter, diameter);
        const float cx = area.getCentreX(), cy = area.getCentreY();

        const float thickness = 4.5f;
        const float arcRadius = diameter * 0.5f - thickness * 0.5f;
        const float angle = startAngle + sliderPos * (endAngle - startAngle);

        // track + value arc
        juce::Path track;
        track.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
        g.setColour (denimPale());
        g.strokePath (track, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (sliderPos > 0.001f)
        {
            juce::Path value;
            value.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f, startAngle, angle, true);
            g.setColour (denim());
            g.strokePath (value, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // knob body (black, like the hair)
        const float bodyR = arcRadius - thickness - 3.5f;
        g.setColour (ink());
        g.fillEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);
        g.setColour (cream().withAlpha (0.16f));
        g.drawEllipse (cx - bodyR + 0.5f, cy - bodyR + 0.5f, bodyR * 2.0f - 1.0f, bodyR * 2.0f - 1.0f, 1.0f);

        // pointer
        juce::Path pointer;
        pointer.addRoundedRectangle (-1.8f, -bodyR + 5.0f, 3.6f, bodyR * 0.46f, 1.8f);
        g.setColour (cream());
        g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (cx, cy));
    }
};

//==============================================================================
class KnobComponent : public juce::Component
{
public:
    KnobComponent (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramID, const juce::String& labelText)
        : param (*apvts.getParameter (paramID)),
          label (labelText),
          attachment (apvts, paramID, slider)
    {
        slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        slider.setMouseDragSensitivity (180);
        slider.setDoubleClickReturnValue (true, (double) param.convertFrom0to1 (param.getDefaultValue()));
        slider.onValueChange = [this] { repaint(); };
        addAndMakeVisible (slider);
    }

    void resized() override { slider.setBounds (10, 6, 84, 84); }

    void paint (juce::Graphics& g) override
    {
        const int w = getWidth();
        g.setColour (ink());
        g.setFont (font (15.0f, true));
        g.drawText (label, 0, 94, w, 18, juce::Justification::centred);

        g.setColour (denim());
        g.setFont (font (13.0f));
        g.drawText (param.getCurrentValueAsText(), 0, 112, w, 16, juce::Justification::centred);
    }

private:
    juce::RangedAudioParameter& param;
    juce::String label;
    juce::Slider slider;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KnobComponent)
};

//==============================================================================
// Capsule with 2-4 options bound to a choice parameter.
class SegmentedChoice : public juce::Component
{
public:
    SegmentedChoice (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramID, const juce::StringArray& options)
        : choices (options),
          attachment (*apvts.getParameter (paramID), [this] (float v) { selected = juce::roundToInt (v); repaint(); })
    {
        attachment.sendInitialUpdate();
    }

    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        g.setColour (denimPale().withAlpha (0.6f));
        g.fillRoundedRectangle (b, b.getHeight() * 0.5f);

        const float segW = b.getWidth() / (float) choices.size();
        for (int i = 0; i < choices.size(); ++i)
        {
            const auto seg = juce::Rectangle<float> (b.getX() + segW * (float) i, b.getY(), segW, b.getHeight()).reduced (3.0f);
            const bool on = (i == selected);

            if (on)
            {
                g.setColour (ink());
                g.fillRoundedRectangle (seg, seg.getHeight() * 0.5f);
            }
            g.setColour (on ? cream() : ink().withAlpha (0.78f));
            g.setFont (font (13.5f, on));
            g.drawText (choices[i], seg.toNearestInt(), juce::Justification::centred);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const float segW = (float) getWidth() / (float) choices.size();
        const int idx = juce::jlimit (0, choices.size() - 1, (int) (e.position.x / segW));
        attachment.setValueAsCompleteGesture ((float) idx);
    }

private:
    juce::StringArray choices;
    int selected = 0;
    juce::ParameterAttachment attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SegmentedChoice)
};

//==============================================================================
class PresetBar : public juce::Component
{
public:
    explicit PresetBar (KwilmKlipperAudioProcessor& p) : proc (p) {}

    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        g.setColour (cream().withAlpha (0.09f));
        g.fillRoundedRectangle (b, 9.0f);
        g.setColour (cream().withAlpha (0.30f));
        g.drawRoundedRectangle (b.reduced (0.5f), 9.0f, 1.0f);

        const float cy = b.getCentreY();
        juce::Path left, right;
        left.addTriangle  (b.getX() + 23.0f,     cy - 6.0f, b.getX() + 23.0f,     cy + 6.0f, b.getX() + 14.0f,     cy);
        right.addTriangle (b.getRight() - 23.0f, cy - 6.0f, b.getRight() - 23.0f, cy + 6.0f, b.getRight() - 14.0f, cy);
        g.setColour (cream());
        g.fillPath (left);
        g.fillPath (right);

        const int idx = juce::jlimit (0, (int) kwilm::kPresets.size() - 1, proc.getCurrentPreset());
        g.setFont (font (16.0f, true));
        g.drawText (juce::String (kwilm::kPresets[(size_t) idx].name), getLocalBounds().reduced (38, 0), juce::Justification::centred);

        if (proc.isPresetModified())   // small dot = knobs moved since the preset was loaded
        {
            g.setColour (denimSoft());
            g.fillEllipse (b.getRight() - 44.0f, cy - 3.0f, 6.0f, 6.0f);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const int n = (int) kwilm::kPresets.size();
        const int cur = proc.getCurrentPreset();

        if (e.x < 38)                   proc.applyPreset ((cur + n - 1) % n);
        else if (e.x > getWidth() - 38) proc.applyPreset ((cur + 1) % n);
        else                            showMenu();
        repaint();
    }

private:
    void showMenu()
    {
        juce::PopupMenu menu;
        const int cur = proc.getCurrentPreset();
        for (int i = 0; i < (int) kwilm::kPresets.size(); ++i)
            menu.addItem (i + 1, kwilm::kPresets[(size_t) i].name, true, i == cur);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()),
                            [safe = juce::Component::SafePointer<PresetBar> (this)] (int result)
                            {
                                if (result > 0 && safe != nullptr)
                                {
                                    safe->proc.applyPreset (result - 1);
                                    safe->repaint();
                                }
                            });
    }

    KwilmKlipperAudioProcessor& proc;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBar)
};

//==============================================================================
// The transfer curve drawn as a high-top silhouette:
//   - the flat top is the ceiling (Flat top)
//   - the steepness of the front is the drive (Height)
//   - the rounding of the corner is the knee (Fade)
//   - the thin blue line is the negative half, which departs from the black one when Edge > 0
class CurveDisplay : public juce::Component
{
public:
    explicit CurveDisplay (KwilmKlipperAudioProcessor& p) : proc (p) { makeTexture(); }

    void pushLevel (float rawInput) { live = juce::jmax (rawInput, live * 0.88f); }

    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        g.setColour (panel());
        g.fillRoundedRectangle (b, 12.0f);

        const auto plot = b.reduced (24.0f, 20.0f).withTrimmedBottom (16.0f);
        auto toX = [&] (float v) { return plot.getX() + v * plot.getWidth(); };
        auto toY = [&] (float v) { return plot.getBottom() - v * plot.getHeight(); };

        const auto prm = proc.readParams();
        kk::Shaper shaper;
        shaper.set (kk::dbToLin (prm.heightDb), kk::dbToLin (prm.flatTopDb), prm.fade, prm.edge, prm.curve);

        auto transfer    = [&] (float x) { const float wet =  shaper.process ( x); return x + prm.mix * (wet - x); };
        auto transferNeg = [&] (float x) { const float wet = -shaper.process (-x); return x + prm.mix * (wet - x); };

        // grid
        g.setColour (panelEdge().withAlpha (0.8f));
        for (int i = 1; i < 4; ++i)
        {
            const float t = (float) i * 0.25f;
            g.drawLine (toX (t), toY (0.0f), toX (t), toY (1.0f), 1.0f);
            g.drawLine (toX (0.0f), toY (t), toX (1.0f), toY (t), 1.0f);
        }
        g.drawLine (toX (0.0f), toY (0.0f), toX (1.0f), toY (0.0f), 1.5f);

        // silhouette
        constexpr int N = 200;
        juce::Path hair, top;
        hair.startNewSubPath (toX (0.0f), toY (0.0f));
        for (int i = 0; i <= N; ++i)
        {
            const float x = (float) i / (float) N;
            const float px = toX (x), py = toY (transfer (x));
            hair.lineTo (px, py);
            if (i == 0) top.startNewSubPath (px, py); else top.lineTo (px, py);
        }
        hair.lineTo (toX (1.0f), toY (0.0f));
        hair.closeSubPath();

        g.saveState();
        g.setTiledImageFill (texture, 0, 0, 1.0f);
        g.fillPath (hair);
        g.restoreState();

        // fade: the hair thins out towards the bottom
        g.setGradientFill (juce::ColourGradient (panel().withAlpha (0.0f), 0.0f, plot.getY() + plot.getHeight() * 0.30f,
                                                 panel().withAlpha (0.93f), 0.0f, plot.getBottom(), false));
        g.fillPath (hair);

        g.setColour (ink());
        g.strokePath (top, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // negative half (mirrored), only interesting when Edge > 0
        if (prm.edge > 0.005f)
        {
            juce::Path neg;
            for (int i = 0; i <= N; ++i)
            {
                const float x = (float) i / (float) N;
                if (i == 0) neg.startNewSubPath (toX (x), toY (transferNeg (x)));
                else        neg.lineTo (toX (x), toY (transferNeg (x)));
            }
            g.setColour (denim());
            g.strokePath (neg, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // flat top line + label
        const float ceilY = toY (kk::dbToLin (prm.flatTopDb));
        juce::Path ceilLine, dashed;
        ceilLine.startNewSubPath (plot.getX(), ceilY);
        ceilLine.lineTo (plot.getRight(), ceilY);
        const float dashes[] = { 5.0f, 4.0f };
        juce::PathStrokeType (1.2f).createDashedStroke (dashed, ceilLine, dashes, 2);
        g.setColour (denim());
        g.fillPath (dashed);

        g.setFont (font (13.0f, true));
        g.drawText ("Flat top " + juce::String (prm.flatTopDb, 1) + " dB",
                    juce::Rectangle<float> (plot.getX(), ceilY - 22.0f, plot.getWidth(), 18.0f).toNearestInt(),
                    juce::Justification::centredRight);

        // live level marker
        const float lx = juce::jlimit (0.0f, 1.0f, live);
        if (lx > 0.003f)
        {
            const float cx = toX (lx), cy = toY (transfer (lx));
            g.setColour (denim().withAlpha (0.5f));
            g.drawLine (cx, toY (0.0f), cx, cy, 1.5f);
            g.setColour (cream());
            g.fillEllipse (cx - 7.5f, cy - 7.5f, 15.0f, 15.0f);
            g.setColour (denim());
            g.fillEllipse (cx - 5.0f, cy - 5.0f, 10.0f, 10.0f);
        }

        // axis captions
        g.setColour (denim().withAlpha (0.8f));
        g.setFont (font (12.5f));
        g.drawText ("Input", juce::Rectangle<float> (plot.getX(), plot.getBottom() + 3.0f, 120.0f, 16.0f).toNearestInt(), juce::Justification::centredLeft);
        g.drawText ("Output", juce::Rectangle<float> (b.getX() + 24.0f, b.getY() + 3.0f, 120.0f, 16.0f).toNearestInt(), juce::Justification::centredLeft);
    }

private:
    void makeTexture()
    {
        texture = juce::Image (juce::Image::ARGB, 160, 160, true);
        juce::Graphics tg (texture);
        tg.fillAll (ink());
        juce::Random rng (2024);
        for (int i = 0; i < 1500; ++i)
        {
            const float x = rng.nextFloat() * 160.0f, y = rng.nextFloat() * 160.0f;
            tg.setColour (juce::Colour (0xff30333a).withAlpha (0.30f + rng.nextFloat() * 0.5f));
            tg.fillRect (x, y, 0.9f + rng.nextFloat() * 2.2f, 1.2f);
        }
    }

    KwilmKlipperAudioProcessor& proc;
    juce::Image texture;
    float live = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CurveDisplay)
};

//==============================================================================
class MeterPanel : public juce::Component
{
public:
    MeterPanel() = default;

    void push (float inLin, float outLin, float shaved)
    {
        auto toDb = [] (float lin) { return juce::Decibels::gainToDecibels (lin, -60.0f); };
        inDb   = juce::jmax (toDb (inLin),  inDb  - 1.8f);
        outDb  = juce::jmax (toDb (outLin), outDb - 1.8f);
        shaveDb = juce::jmax (shaved, shaveDb - 0.6f);
        inHold.update (inDb);
        outHold.update (outDb);
        shaveHold.update (shaveDb, 0.0f);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        g.setColour (panel());
        g.fillRoundedRectangle (b, 12.0f);

        const float barW = 34.0f, gap = 24.0f;
        const float x0 = b.getCentreX() - (barW * 3.0f + gap * 2.0f) * 0.5f;
        const float top = b.getY() + 22.0f, bottom = b.getBottom() - 62.0f;
        const float h = bottom - top;

        const char* names[3] = { "In", "Shaved", "Out" };

        for (int i = 0; i < 3; ++i)
        {
            const float x = x0 + (barW + gap) * (float) i;
            const juce::Rectangle<float> trackR (x, top, barW, h);
            g.setColour (denimPale().withAlpha (0.65f));
            g.fillRoundedRectangle (trackR, 7.0f);

            if (i == 1)   // shaved: hangs from the top, 0..18 dB
            {
                const float f = juce::jlimit (0.0f, 1.0f, shaveDb / 18.0f);
                if (f > 0.004f)
                {
                    g.setColour (denim());
                    g.fillRoundedRectangle (x, top, barW, juce::jmax (6.0f, h * f), 7.0f);
                }
            }
            else          // in / out: grows from the bottom, -48..0 dB
            {
                const float db = (i == 0 ? inDb : outDb);
                const float f = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
                if (f > 0.004f)
                {
                    g.setColour (ink());
                    g.fillRoundedRectangle (x, bottom - juce::jmax (6.0f, h * f), barW, juce::jmax (6.0f, h * f), 7.0f);
                }
            }

            g.setColour (ink());
            g.setFont (font (14.0f, true));
            g.drawText (names[i], juce::Rectangle<float> (x - 14.0f, bottom + 8.0f, barW + 28.0f, 18.0f).toNearestInt(), juce::Justification::centred);

            const float held = (i == 0 ? inHold.v : (i == 1 ? shaveHold.v : outHold.v));
            juce::String text = (i != 1 && held <= -59.5f) ? juce::String ("-inf") : juce::String (held, 1);
            g.setColour (denim());
            g.setFont (font (12.5f));
            g.drawText (text, juce::Rectangle<float> (x - 14.0f, bottom + 27.0f, barW + 28.0f, 16.0f).toNearestInt(), juce::Justification::centred);
        }

        g.setColour (denim().withAlpha (0.8f));
        g.setFont (font (12.5f));
        g.drawText ("dB", b.toNearestInt().withTrimmedTop (4).removeFromTop (16).reduced (14, 0), juce::Justification::centredLeft);
    }

private:
    struct Hold
    {
        float v = -60.0f;
        int ticks = 0;
        void update (float current, float floorValue = -60.0f)
        {
            if (current >= v) { v = current; ticks = 75; }
            else if (--ticks <= 0) { v = juce::jmax (current, floorValue); }
        }
    };

    float inDb = -60.0f, outDb = -60.0f, shaveDb = 0.0f;
    Hold inHold, outHold, shaveHold;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeterPanel)
};

} // namespace kwilm::ui
