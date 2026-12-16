// Mide el efecto de cada parametro sobre la voz (energia de reverb = salida - seca).
// uso: velvet_params <entrada mono float32 48k>
#include "../Source/PluginProcessor.h"
#include <fstream>
#include <cmath>
#include <string>

static std::vector<float> load (const char* path)
{
    std::ifstream f (path, std::ios::binary | std::ios::ate); const auto bytes = (size_t) f.tellg(); f.seekg (0);
    std::vector<float> x (bytes / 4); f.read ((char*) x.data(), (std::streamsize) (x.size() * 4)); return x;
}

struct Result { double wetDb, wetPausesDb, wetSingDb, outDb, sideDb; };

static Result run (const std::vector<float>& x, std::function<void (VelvetProcessor&)> setup)
{
    juce::ScopedJuceInitialiser_GUI gui;
    VelvetProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512);
    setup (p);
    p.prepareToPlay (48000, 512); // fija los valores sin rampa
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
    double wet = 0, wetP = 0, wetS = 0, out = 0, side = 0, outP = 0, outS = 0; size_t nP = 0, nS = 0;
    // envolvente de la voz para separar pausas y canto
    float env = 0;
    for (size_t pos = 0; pos + 512 <= x.size(); pos += 512) {
        for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, x.data() + pos, 512);
        p.processBlock (b, m);
        for (int i = 0; i < 512; ++i) {
            const float d = x[pos + (size_t) i], l = b.getSample (0, i), r = b.getSample (1, i);
            env = std::max (std::abs (d), env * 0.9995f);
            const double w = 0.5 * ((l - d) * (l - d) + (r - d) * (r - d));
            wet += w; out += 0.5 * (l * l + r * r); side += 0.25 * (l - r) * (l - r);
            const double o = 0.5 * (l * l + r * r);
            if (env < 0.003f) { wetP += w; outP += o; ++nP; } else { wetS += w; outS += o; ++nS; }
        }
    }
    auto db = [] (double e, double n) { return 10.0 * std::log10 (e / std::max (1.0, n) + 1e-20); };
    const double n = (double) x.size();
    return { db (wet, n), db (wetP, (double) nP), db (wetS, (double) nS), db (out, n), db (side, n) };
}

int main (int argc, char** argv)
{
    if (argc < 2) return 1;
    auto x = load (argv[1]);
    auto set = [] (const char* id, float v) { return [id, v] (VelvetProcessor& p) {
        auto* prm = p.state.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); }; };
    struct Case { const char* name; std::function<void (VelvetProcessor&)> f; };
    if (argc > 2 && std::string (argv[2]) == "cfg") { // velvet_params in cfg id=v id=v ...
        std::vector<std::pair<std::string, float>> kv;
        for (int i = 3; i < argc; ++i) { std::string a = argv[i]; auto e = a.find ('='); kv.push_back ({ a.substr (0, e), std::stof (a.substr (e + 1)) }); }
        auto r = run (x, [&] (VelvetProcessor& p) { for (auto& [id, v] : kv) { auto* prm = p.state.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); } });
        std::printf ("reverb %.1f  pausas %.1f  cantando %.1f  salida %.1f\n", r.wetDb, r.wetPausesDb, r.wetSingDb, r.outDb);
        return 0;
    }
    if (argc > 2) { // curva de compensacion: mezcla 100 (solo reverb), respiracion 0..100
        std::printf ("%-6s %8s %9s %9s\n", "resp", "total", "pausas", "cantando");
        for (float br : { 0.f, 25.f, 50.f, 55.f, 75.f, 100.f }) {
            auto r = run (x, [br] (VelvetProcessor& p) { for (auto [id, v] : { std::pair { "mix", 100.f }, std::pair { "breathe", br } }) {
                auto* prm = p.state.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); } });
            std::printf ("%-6.0f %8.1f %9.1f %9.1f\n", br, r.outDb, r.wetPausesDb, r.wetSingDb);
        }
        return 0;
    }
    std::vector<Case> cases {
        { "defecto", [] (VelvetProcessor&) {} },
        { "mezcla 0", set ("mix", 0) }, { "mezcla 100", set ("mix", 100) },
        { "respiracion 0", set ("breathe", 0) }, { "respiracion 100", set ("breathe", 100) },
        { "cola 0.8", set ("decay", 0.8f) }, { "cola 8", set ("decay", 8) },
        { "predelay 150", set ("predelay", 150) },
        { "brillo 0", set ("bright", 0) }, { "brillo 100", set ("bright", 100) },
        { "retencion 400", set ("hold", 400) }, { "floracion 1000", set ("bloom", 1000) },
        { "anchura 0", set ("width", 0) }, { "anchura 120", set ("width", 120) },
        { "calor 30", set ("warmth", 30) }, { "cuerpo 0", set ("body", 0) }, { "cuerpo 30", set ("body", 30) },
        { "salida -12", set ("out", -12) }, { "apagado", set ("power", 0) },
    };
    std::printf ("%-18s %8s %9s %9s %8s %8s\n", "caso", "reverb", "en pausas", "cantando", "salida", "lado");
    for (auto& c : cases) {
        auto r = run (x, c.f);
        std::printf ("%-18s %8.1f %9.1f %9.1f %8.1f %8.1f\n", c.name, r.wetDb, r.wetPausesDb, r.wetSingDb, r.outDb, r.sideDb);
    }
    return 0;
}
