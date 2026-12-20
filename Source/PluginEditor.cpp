#include "PluginEditor.h"

using namespace kwilm::ui;

namespace
{
    constexpr int kWidth = 760, kHeight = 490;
    constexpr int kHeaderH = 64, kStripeH = 12;
}

KwilmKlipperAudioProcessorEditor::KwilmKlipperAudioProcessorEditor (KwilmKlipperAudioProcessor& p)
    : juce::AudioProcessorEditor (p),
      proc (p),
      presetBar (p),
      display (p),
      height  (p.apvts, "height",  "Height"),
      flatTop (p.apvts, "flatTop", "Flat top"),
      fade    (p.apvts, "fade",    "Fade"),
      edge    (p.apvts, "edge",    "Edge"),
      mix     (p.apvts, "mix",     "Mix"),
      curve        (p.apvts, "curve",        juce::StringArray { "Tanh", "Cubic", "Arctan" }),
      oversampling (p.apvts, "oversampling", juce::StringArray { "Off", "2x", "4x", "8x" })
{
    setLookAndFeel (&laf);

    addAndMakeVisible (presetBar);
    addAndMakeVisible (display);
    addAndMakeVisible (meters);
    addAndMakeVisible (height);
    addAndMakeVisible (flatTop);
    addAndMakeVisible (fade);
    addAndMakeVisible (edge);
    addAndMakeVisible (mix);
    addAndMakeVisible (curve);
    addAndMakeVisible (oversampling);

    setSize (kWidth, kHeight);
    startTimerHz (30);
}

KwilmKlipperAudioProcessorEditor::~KwilmKlipperAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void KwilmKlipperAudioProcessorEditor::timerCallback()
{
    const float in     = proc.takeInputPeak();
    const float out    = proc.takeOutputPeak();
    const float shaved = proc.takeShavedDb();

    display.pushLevel (in);
    meters.push (in, out, shaved);
    display.repaint();

    // keep value read-outs fresh when the host automates a parameter
    height.repaint(); flatTop.repaint(); fade.repaint(); edge.repaint(); mix.repaint();
    presetBar.repaint();
}

void KwilmKlipperAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (paper());

    // header
    g.setColour (ink());
    g.fillRect (0, 0, getWidth(), kHeaderH);
    drawStripes (g, juce::Rectangle<float> (0.0f, (float) kHeaderH, (float) getWidth(), (float) kStripeH));
    drawLogo (g, juce::Rectangle<float> (22.0f, 13.0f, 40.0f, 38.0f));

    g.setColour (cream());
    g.setFont (juce::Font (juce::FontOptions ("Segoe UI Black", 27.0f, juce::Font::plain)));
    g.drawText ("Kwilm Klipper", 76, 8, 320, 34, juce::Justification::centredLeft);
    g.setColour (denimSoft());
    g.setFont (font (13.0f));
    g.drawText ("Soft clipper", 78, 37, 200, 18, juce::Justification::centredLeft);

    // trays under the controls
    g.setColour (panel());
    g.fillRoundedRectangle (20.0f, 340.0f, 520.0f, 132.0f, 12.0f);
    g.fillRoundedRectangle (556.0f, 340.0f, 184.0f, 132.0f, 12.0f);

    g.setColour (ink());
    g.setFont (font (14.0f, true));
    g.drawText ("Curve",        566, 346, 164, 18, juce::Justification::centredLeft);
    g.drawText ("Oversampling", 566, 404, 164, 18, juce::Justification::centredLeft);
}

void KwilmKlipperAudioProcessorEditor::resized()
{
    presetBar.setBounds (getWidth() - 20 - 270, 14, 270, 36);

    display.setBounds (20, 92, 520, 232);
    meters.setBounds  (556, 92, 184, 232);

    const int knobY = 340, knobW = 104, knobH = 132;
    height.setBounds  (20 + knobW * 0, knobY, knobW, knobH);
    flatTop.setBounds (20 + knobW * 1, knobY, knobW, knobH);
    fade.setBounds    (20 + knobW * 2, knobY, knobW, knobH);
    edge.setBounds    (20 + knobW * 3, knobY, knobW, knobH);
    mix.setBounds     (20 + knobW * 4, knobY, knobW, knobH);

    curve.setBounds        (566, 366, 164, 32);
    oversampling.setBounds (566, 424, 164, 32);
}
