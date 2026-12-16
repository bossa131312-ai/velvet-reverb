// VELVET 1.0 — interfaz "Espacio": nebulosa, planeta que respira, paneles Deteccion / Espacio / Salida.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace vui {

struct Fonts {
    juce::Typeface::Ptr light, regular, medium, semibold;
    Fonts();
    juce::Font get (juce::Typeface::Ptr t, float h) const { return juce::Font (juce::FontOptions (t).withHeight (h)); }
};

class LookAndFeel : public juce::LookAndFeel_V4 {
public:
    explicit LookAndFeel (const Fonts& f) : fonts (f) {}
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override { return fonts.regular; }
private:
    const Fonts& fonts;
};

// Mando con nombre y valor debajo
class Knob : public juce::Component {
public:
    Knob (VelvetProcessor&, const juce::String& paramId, const juce::String& title, bool pink, const Fonts&,
          std::function<void (const juce::String&)> onHint);
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::Slider slider;
    juce::String paramId, title;
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    bool pink; const Fonts& fonts;
    std::function<void (const juce::String&)> hint;
};

// El planeta y el aro de Respiracion (el aro es el mando)
class Orbit : public juce::Component {
public:
    Orbit (VelvetProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void tick (float dt, float phrase, float bloom, float level);
    float value() const { return value01; }
private:
    void render();
    void ensureSize (int n);
    float valueFromAngle (juce::Point<float>, float previous) const;
    int nImg = 0; float sc = 1; bool ringDrag = false;
    struct Pt { float x, y, z, k, ph; };
    struct RingPt { float r, th, k, j; };
    struct DustPt { float a, r, k, y; };
    std::vector<Pt> pts; std::vector<RingPt> ring; std::vector<DustPt> dust;
    std::vector<float> acc; // RGBA premultiplicado
    juce::Image img;
    juce::ParameterAttachment attachment;
    float value01 = 0.55f, dragStart = 0, dragY = 0;
    float rotY = 0, ringA = 0, sb = 0, sl = 0, clock = 0;
};

} // namespace vui

class VelvetEditor : public juce::AudioProcessorEditor, public juce::Timer {
public:
    explicit VelvetEditor (VelvetProcessor&);
    ~VelvetEditor() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void timerCallback() override;
private:
    void buildSky();
    void setHint (const juce::String& id);
    void showPresetMenu();
    void stepPreset (int d);

    VelvetProcessor& proc;
    vui::Fonts fonts;
    vui::LookAndFeel lnf { fonts };
    juce::Image sky; float skyScale = 1.0f;
    vui::Orbit orbit;
    std::vector<std::unique_ptr<vui::Knob>> knobs;
    juce::String hintTitle, hintText;
    // estado visual
    float inLvl = 0, outRms[2] {}, outPk[2] {}, outHold[2] {}, holdAge[2] {}, phrase = 0, bloom = 0, sincePhrase = 100;
    juce::int64 lastTick = 0;
    // zonas
    juce::Rectangle<int> rDet, rCenter, rEsp, rOut, rPresetPrev, rPresetNext, rPresetName, rA, rB, rPower;
    int hover = -1, lastPreset = -1, lastSlot = -1;
    float lastPower = 1.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VelvetEditor)
};
