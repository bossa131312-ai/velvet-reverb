// Prueba: crea la interfaz sin anfitrion, le pasa audio y guarda capturas PNG.
// uso: velvet_snapshot <entrada mono float32 48k> <carpeta salida> <seg1> [seg2 ...]
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <fstream>

int main (int argc, char** argv)
{
    if (argc < 4) return 1;
    juce::ScopedJuceInitialiser_GUI gui;
    std::ifstream f (argv[1], std::ios::binary);
    std::vector<float> in ((std::istreambuf_iterator<char> (f)), {}); // bytes
    const size_t n = in.size() / 4; std::vector<float> x (n); std::memcpy (x.data(), in.data(), 0);
    { std::ifstream f2 (argv[1], std::ios::binary); f2.read ((char*) x.data(), (std::streamsize) (n * 4)); }
    VelvetProcessor proc; proc.setPlayConfigDetails (2, 2, 48000, 512); proc.prepareToPlay (48000, 512);
    std::unique_ptr<VelvetEditor> ed (dynamic_cast<VelvetEditor*> (proc.createEditor()));
    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi; size_t pos = 0;
    for (int a = 3; a < argc; ++a) {
        const size_t target = (size_t) (std::atof (argv[a]) * 48000.0);
        // avanzar audio hasta 2 s antes, luego 2 s a ritmo de interfaz (30 fps)
        const size_t pre = target > 96000 ? target - 96000 : 0;
        while (pos + 512 <= pre) { for (int c = 0; c < 2; ++c) buf.copyFrom (c, 0, x.data() + pos, 512); proc.processBlock (buf, midi); pos += 512; }
        while (pos + 512 <= target) {
            for (int b = 0; b < 3 && pos + 512 <= target; ++b) { for (int c = 0; c < 2; ++c) buf.copyFrom (c, 0, x.data() + pos, 512); proc.processBlock (buf, midi); pos += 512; }
            juce::Thread::sleep (32); ed->timerCallback();
        }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        juce::File out (juce::String (argv[2]) + "/velvet_" + juce::String (argv[a]) + ".png");
        out.deleteFile(); juce::FileOutputStream os (out); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("%s phrase=%.2f bloom=%.2f\n", out.getFullPathName().toRawUTF8(), proc.meters.phrase.load(), proc.meters.bloom.load());
    }
    { const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 30; ++i) ed->timerCallback(); auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
      std::printf ("30 cuadros de interfaz: %.1f ms\n", juce::Time::getMillisecondCounterHiRes() - t0); }
    ed.reset();
    return 0;
}
