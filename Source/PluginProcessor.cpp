#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout KwilmKlipperAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    const auto& d = kwilm::kPresets[0];   // "Murfee" is the default sound

    auto dbText   = [] (float v, int) { return String (v, 1) + " dB"; };
    auto pctText  = [] (float v, int) { return String (roundToInt (v)) + "%"; };
    auto fromText = [] (const String& t) { return t.getFloatValue(); };

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "height", 1 }, "Height",
                    NormalisableRange<float> (0.0f, 30.0f, 0.01f), d.height,
                    AudioParameterFloatAttributes().withStringFromValueFunction (dbText).withValueFromStringFunction (fromText)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "flatTop", 1 }, "Flat Top",
                    NormalisableRange<float> (-24.0f, 0.0f, 0.01f), d.flatTop,
                    AudioParameterFloatAttributes().withStringFromValueFunction (dbText).withValueFromStringFunction (fromText)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "fade", 1 }, "Fade",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), d.fade,
                    AudioParameterFloatAttributes().withStringFromValueFunction (pctText).withValueFromStringFunction (fromText)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "edge", 1 }, "Edge",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), d.edge,
                    AudioParameterFloatAttributes().withStringFromValueFunction (pctText).withValueFromStringFunction (fromText)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), d.mix,
                    AudioParameterFloatAttributes().withStringFromValueFunction (pctText).withValueFromStringFunction (fromText)));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "curve", 1 }, "Curve",
                    StringArray { "Tanh", "Cubic", "Arctan" }, d.curve));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "oversampling", 1 }, "Oversampling",
                    StringArray { "Off", "2x", "4x", "8x" }, d.os));

    return layout;
}

//==============================================================================
KwilmKlipperAudioProcessor::KwilmKlipperAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "KwilmKlipperState", createLayout())
{
    pHeight  = apvts.getRawParameterValue ("height");
    pFlatTop = apvts.getRawParameterValue ("flatTop");
    pFade    = apvts.getRawParameterValue ("fade");
    pEdge    = apvts.getRawParameterValue ("edge");
    pMix     = apvts.getRawParameterValue ("mix");
    pCurve   = apvts.getRawParameterValue ("curve");
    pOs      = apvts.getRawParameterValue ("oversampling");
}

kk::KlipperEngine::Params KwilmKlipperAudioProcessor::readParams() const
{
    kk::KlipperEngine::Params p;
    p.heightDb  = pHeight->load();
    p.flatTopDb = pFlatTop->load();
    p.fade      = pFade->load() * 0.01f;
    p.edge      = pEdge->load() * 0.01f;
    p.mix       = pMix->load() * 0.01f;
    p.curve     = juce::jlimit (0, 2, (int) (pCurve->load() + 0.5f));
    p.osIndex   = juce::jlimit (0, 3, (int) (pOs->load() + 0.5f));
    return p;
}

//==============================================================================
bool KwilmKlipperAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void KwilmKlipperAudioProcessor::prepareToPlay (double sampleRate, int)
{
    engine.setParams (readParams());
    engine.prepare (sampleRate, juce::jmax (1, getTotalNumOutputChannels()));
    reportedLatency = engine.getLatencySamples();
    setLatencySamples (reportedLatency);
}

void KwilmKlipperAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numIn      = getTotalNumInputChannels();
    const int numOut     = getTotalNumOutputChannels();

    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, numSamples);

    engine.setParams (readParams());

    if (engine.getLatencySamples() != reportedLatency)
    {
        reportedLatency = engine.getLatencySamples();
        setLatencySamples (reportedLatency);
    }

    engine.process (buffer.getArrayOfWritePointers(), juce::jmin (numIn, buffer.getNumChannels()), numSamples);

    // meters (UI side takes + resets the peaks)
    inPeak.store     (juce::jmax (inPeak.load(),     engine.getBlockInPeak()));
    outPeak.store    (juce::jmax (outPeak.load(),    engine.getBlockOutPeak()));
    shavedDb.store   (juce::jmax (shavedDb.load(),   engine.getBlockShavedDb()));
}

//==============================================================================
void KwilmKlipperAudioProcessor::setParameterReal (const char* id, float realValue)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (realValue));
        p->endChangeGesture();
    }
}

void KwilmKlipperAudioProcessor::applyPreset (int index)
{
    if (index < 0 || index >= (int) kwilm::kPresets.size())
        return;

    const auto& p = kwilm::kPresets[(size_t) index];
    setParameterReal ("height",       p.height);
    setParameterReal ("flatTop",      p.flatTop);
    setParameterReal ("fade",         p.fade);
    setParameterReal ("edge",         p.edge);
    setParameterReal ("mix",          p.mix);
    setParameterReal ("curve",        (float) p.curve);
    setParameterReal ("oversampling", (float) p.os);
    currentPreset.store (index);
}

bool KwilmKlipperAudioProcessor::isPresetModified() const
{
    const auto& p = kwilm::kPresets[(size_t) juce::jlimit (0, (int) kwilm::kPresets.size() - 1, currentPreset.load())];
    auto differs = [] (const std::atomic<float>* a, float b, float tol) { return std::abs (a->load() - b) > tol; };

    return differs (pHeight, p.height, 0.05f) || differs (pFlatTop, p.flatTop, 0.05f)
        || differs (pFade, p.fade, 0.5f)      || differs (pEdge, p.edge, 0.5f)
        || differs (pMix, p.mix, 0.5f)
        || differs (pCurve, (float) p.curve, 0.5f) || differs (pOs, (float) p.os, 0.5f);
}

//==============================================================================
void KwilmKlipperAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void KwilmKlipperAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentPreset.store (juce::jlimit (0, (int) kwilm::kPresets.size() - 1, (int) tree.getProperty ("preset", 0)));
            apvts.replaceState (tree);
        }
    }
}

//==============================================================================
juce::AudioProcessorEditor* KwilmKlipperAudioProcessor::createEditor()
{
    return new KwilmKlipperAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KwilmKlipperAudioProcessor();
}
