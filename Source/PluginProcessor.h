// VELVET 1.0 — procesador: parametros, motor, medidores para la interfaz, presets y A/B.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "VelvetDSP.h"

struct VelvetPreset {
    const char* category; const char* name;
    float breathe, decay, mix; const char* info;
};

class VelvetProcessor : public juce::AudioProcessor {
public:
    VelvetProcessor();

    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    static const std::vector<VelvetPreset>& presets();

    const juce::String getName() const override { return "VELVET"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return (int) presets().size(); }
    int getCurrentProgram() override { return currentPreset(); }
    void setCurrentProgram (int i) override { applyPreset (i); }
    const juce::String getProgramName (int i) override;
    void changeProgramName (int, const juce::String&) override {}

    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void prepareToPlay (double sr, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    void getStateInformation (juce::MemoryBlock& dest) override;
    void setStateInformation (const void* data, int size) override;

    // presets y comparacion A/B (hilo de mensajes)
    void applyPreset (int index);
    int currentPreset() const { return (int) state.state.getProperty ("preset", 0); }
    void selectSlot (int slot);
    int currentSlot() const { return slot; }

    juce::AudioProcessorValueTreeState state;

    // lo que la interfaz lee (escrito por el hilo de audio)
    struct Meters {
        std::atomic<float> inPeak[2] { 0, 0 }, inRms[2] { 0, 0 }, outPeak[2] { 0, 0 }, outRms[2] { 0, 0 };
        std::atomic<float> phrase { 0 }, bloom { 0 };
    } meters;

private:
    velvet::Params read() const;
    juce::ValueTree slots[2];
    int slot = 0;
    velvet::Engine engine;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VelvetProcessor)
};
