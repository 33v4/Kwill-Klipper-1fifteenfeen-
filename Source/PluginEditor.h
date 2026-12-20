#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UI.h"

class KwilmKlipperAudioProcessorEditor : public juce::AudioProcessorEditor,
                                         private juce::Timer
{
public:
    explicit KwilmKlipperAudioProcessorEditor (KwilmKlipperAudioProcessor&);
    ~KwilmKlipperAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    KwilmKlipperAudioProcessor& proc;

    kwilm::ui::KwilmLookAndFeel laf;       // declared first => destroyed last
    kwilm::ui::PresetBar        presetBar;
    kwilm::ui::CurveDisplay     display;
    kwilm::ui::MeterPanel       meters;
    kwilm::ui::KnobComponent    height, flatTop, fade, edge, mix;
    kwilm::ui::SegmentedChoice  curve, oversampling;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KwilmKlipperAudioProcessorEditor)
};
