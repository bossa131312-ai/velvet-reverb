// Prueba offline del motor: lee f32 estereo crudo por stdin, escribe por stdout.
// uso: render_cli <fs> <block> <breathe 0..1> [mix] [decay] < in.f32 > out.f32
#include "../Source/VelvetDSP.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
int main (int argc, char** argv) {
    if (argc < 4) return 2;
    double fs = atof (argv[1]); int block = atoi (argv[2]);
    velvet::Params p; p.breathe = (float) atof (argv[3]);
    if (argc > 4) p.mix = (float) atof (argv[4]);
    if (argc > 5) p.decay = (float) atof (argv[5]);
    if (getenv ("VELVET_EXTREME")) { auto& s = p.shape; s.plateEndDb = (float) atof (getenv ("VELVET_PLATEEND") ? getenv ("VELVET_PLATEEND") : "0"); s.earlyPhDb = -20; s.latePhDb = -40; s.lateEndDb = 12; s.bloomMs = (float) atof (getenv ("VELVET_BLOOM") ? getenv ("VELVET_BLOOM") : "700"); s.holdMs = (float) atof (getenv ("VELVET_HOLD") ? getenv ("VELVET_HOLD") : "200"); }
    velvet::Engine e; e.setParams (p, true); e.prepare (fs, block); e.setParams (p, true);
    std::vector<float> in ((size_t) block * 2), L ((size_t) block), R ((size_t) block);
    size_t got; long bad = 0;
    while ((got = fread (in.data(), sizeof (float) * 2, (size_t) block, stdin)) > 0) {
        for (size_t i = 0; i < got; ++i) { L[i] = in[2 * i]; R[i] = in[2 * i + 1]; }
        if (argc > 6) { // modo debug: escribe frase/bloom por muestra
            for (size_t i = 0; i < got; ++i) { float a = L[i], b = R[i]; e.process (&a, &b, 1); L[i] = e.phraseLevel(); R[i] = e.bloomLevel(); }
        } else
        e.process (L.data(), R.data(), (int) got);
        for (size_t i = 0; i < got; ++i) { if (!std::isfinite (L[i]) || !std::isfinite (R[i])) ++bad; in[2 * i] = L[i]; in[2 * i + 1] = R[i]; }
        fwrite (in.data(), sizeof (float) * 2, got, stdout);
    }
    fprintf (stderr, "nonfinite=%ld\n", bad);
    return bad ? 1 : 0;
}
