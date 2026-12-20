#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "KlipperDSP.h"
#include "Presets.h"

class KwilmKlipperAudioProcessor : public juce::AudioProcessor
{
public:
    KwilmKlipperAudioProcessor();
    ~KwilmKlipperAudioProcessor() override = default;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    //==============================================================================
    const juce::String getName() const override { return "Kwilm Klipper"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    // Presets live inside the plug-in UI (not exposed as host programs, so a host can
    // never overwrite your knob settings by re-sending a program number on load).
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    kk::KlipperEngine::Params readParams() const;

    void applyPreset (int index);
    int  getCurrentPreset() const { return currentPreset.load(); }
    bool isPresetModified() const;

    // Meter hand-off (audio thread -> UI). Each "take" returns the peak since the last call.
    float takeInputPeak()  { return inPeak.exchange (0.0f); }
    float takeOutputPeak() { return outPeak.exchange (0.0f); }
    float takeShavedDb()   { return shavedDb.exchange (0.0f); }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void setParameterReal (const char* id, float realValue);

    kk::KlipperEngine engine;
    int reportedLatency = -1;

    std::atomic<float>* pHeight  = nullptr;
    std::atomic<float>* pFlatTop = nullptr;
    std::atomic<float>* pFade    = nullptr;
    std::atomic<float>* pEdge    = nullptr;
    std::atomic<float>* pMix     = nullptr;
    std::atomic<float>* pCurve   = nullptr;
    std::atomic<float>* pOs      = nullptr;

    std::atomic<int>   currentPreset { 0 };
    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f }, shavedDb { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KwilmKlipperAudioProcessor)
};
