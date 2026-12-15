// VELVET 0.5 — plugin minimo (Fase 2): interfaz generica, motor VelvetDSP.h
#include <juce_audio_processors/juce_audio_processors.h>
#include "VelvetDSP.h"

class VelvetProcessor : public juce::AudioProcessor {
public:
    VelvetProcessor()
        : AudioProcessor (BusesProperties()
              .withInput ("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          state (*this, nullptr, "VELVET", layout()) {}

    static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
        using P = juce::AudioParameterFloat; using R = juce::NormalisableRange<float>;
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        l.add (std::make_unique<P> (juce::ParameterID { "breathe", 1 }, "Respiracion", R (0, 100, 1), 70.0f,
                   juce::AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<P> (juce::ParameterID { "mix", 1 }, "Mezcla", R (0, 100, 1), 25.0f,
                   juce::AudioParameterFloatAttributes().withLabel ("%")));
        l.add (std::make_unique<P> (juce::ParameterID { "decay", 1 }, "Decay", R (0.8f, 8.0f, 0.01f, 0.5f), 3.5f,
                   juce::AudioParameterFloatAttributes().withLabel ("s")));
        l.add (std::make_unique<P> (juce::ParameterID { "predelay", 1 }, "Pre-delay", R (0, 150, 1), 20.0f,
                   juce::AudioParameterFloatAttributes().withLabel ("ms")));
        l.add (std::make_unique<P> (juce::ParameterID { "tone", 1 }, "Tono", R (2000, 16000, 1, 0.4f), 7000.0f,
                   juce::AudioParameterFloatAttributes().withLabel ("Hz")));
        l.add (std::make_unique<P> (juce::ParameterID { "hold", 1 }, "Retencion", R (40, 400, 1), 100.0f,
                   juce::AudioParameterFloatAttributes().withLabel ("ms")));
        l.add (std::make_unique<P> (juce::ParameterID { "bloom", 1 }, "Floracion", R (100, 1000, 1), 300.0f,
                   juce::AudioParameterFloatAttributes().withLabel ("ms")));
        return l;
    }

    const juce::String getName() const override { return "VELVET"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    bool isBusesLayoutSupported (const BusesLayout& l) const override {
        auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
        if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
        return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
    }

    void prepareToPlay (double sr, int block) override {
        engine.prepare (sr, block); engine.setParams (read(), true);
    }
    void releaseResources() override {}

    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override {
        juce::ScopedNoDenormals noDenormals;
        const int ins = getTotalNumInputChannels(), outs = getTotalNumOutputChannels(), n = buf.getNumSamples();
        if (ins == 1 && outs == 2) buf.copyFrom (1, 0, buf, 0, 0, n);
        engine.setParams (read());
        engine.process (buf.getWritePointer (0), outs > 1 ? buf.getWritePointer (1) : nullptr, n);
    }

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override { return new juce::GenericAudioProcessorEditor (*this); }

    void getStateInformation (juce::MemoryBlock& dest) override {
        if (auto xml = state.copyState().createXml()) copyXmlToBinary (*xml, dest);
    }
    void setStateInformation (const void* data, int size) override {
        if (auto xml = getXmlFromBinary (data, size))
            if (xml->hasTagName (state.state.getType())) state.replaceState (juce::ValueTree::fromXml (*xml));
    }

private:
    velvet::Params read() const {
        velvet::Params p;
        p.breathe = state.getRawParameterValue ("breathe")->load() * 0.01f;
        p.mix = state.getRawParameterValue ("mix")->load() * 0.01f;
        p.decay = state.getRawParameterValue ("decay")->load();
        p.predelayMs = state.getRawParameterValue ("predelay")->load();
        p.toneHz = state.getRawParameterValue ("tone")->load();
        p.shape.holdMs = state.getRawParameterValue ("hold")->load();
        p.shape.bloomMs = state.getRawParameterValue ("bloom")->load();
        return p;
    }
    juce::AudioProcessorValueTreeState state;
    velvet::Engine engine;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VelvetProcessor)
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VelvetProcessor(); }
