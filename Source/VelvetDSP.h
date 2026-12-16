// VELVET — reverb vocal que respira con la frase.
// Motor en tiempo real, sin dependencias (se prueba fuera de JUCE).
// Placa: difusores + FDN de 8 lineas (port de plate.py de VocalPlate 0.22).
// Hall: primeras reflexiones + FDN de 8 lineas largo.
// Detector de frase: envolvente + retencion; "Respiracion" mueve placa/hall segun la frase.
#pragma once
#include <cmath>
#include <vector>
#include <array>
#include <algorithm>

namespace velvet {

constexpr float kPi = 3.14159265358979f;

inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }

struct Delay {
    std::vector<float> buf; int w = 0, mask = 0;
    void prepare (int maxSamples) {
        int n = 1; while (n < maxSamples + 4) n <<= 1;
        buf.assign ((size_t) n, 0.0f); mask = n - 1; w = 0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    float tap (int d) const { return buf[(size_t) ((w - 1 - d) & mask)]; }
    float tapFrac (float d) const {
        int i = (int) d; float f = d - (float) i;
        return tap (i) * (1.0f - f) + tap (i + 1) * f;
    }
};

struct OnePoleLP {
    float a = 0, z = 0;
    void set (float hz, float fs) { a = std::exp (-2.0f * kPi * hz / fs); }
    void setMs (float ms, float fs) { a = std::exp (-1.0f / (fs * ms * 0.001f)); }
    float process (float x) { z = a * z + (1.0f - a) * x; return z; }
    void reset() { z = 0; }
};

struct OnePoleHP {
    OnePoleLP lp;
    void set (float hz, float fs) { lp.set (hz, fs); }
    float process (float x) { return x - lp.process (x); }
    void reset() { lp.reset(); }
};

struct Allpass {
    Delay d; int len = 1; float g = 0.7f;
    void prepare (int n, float gain) { len = std::max (1, n); g = gain; d.prepare (len + 1); }
    float process (float x) {
        float y = d.tap (len - 1);
        float v = x + g * y;
        d.push (v);
        return y - g * v;
    }
    void clear() { d.clear(); }
};

// Sigue un objetivo con ataque/relajacion distintos (como slew() del motor 0.22).
struct Slew {
    float up = 0, down = 0, z = 0;
    void set (float attackMs, float releaseMs, float fs) {
        up = std::exp (-1.0f / (fs * attackMs * 0.001f));
        down = std::exp (-1.0f / (fs * releaseMs * 0.001f));
    }
    float process (float t) { float k = t > z ? up : down; z = k * z + (1.0f - k) * t; return z; }
};

// FDN de 8 lineas, matriz Householder, amortiguacion y modulacion lenta.
class FDN8 {
public:
    void prepare (float sampleRate, const std::array<float, 8>& timesSec, float modDepthMs, float baseRate) {
        fs = sampleRate; times = timesSec;
        modDepth = modDepthMs * 0.001f * fs;
        for (int k = 0; k < 8; ++k) {
            len[k] = timesSec[k] * fs;
            lines[k].prepare ((int) (len[k] + modDepth + 8));
            phase[k] = 1.7f * (float) k;
            rate[k] = 2.0f * kPi * (baseRate + 0.037f * (float) k) / fs;
        }
        reset();
    }
    void setDecay (float rt60) {
        for (int k = 0; k < 8; ++k) gain[k] = std::pow (10.0f, -3.0f * times[k] / std::max (0.1f, rt60));
    }
    void setDamping (float hz) { for (auto& l : lp) l.set (hz, fs); }
    void reset() { for (auto& l : lines) l.clear(); for (auto& l : lp) l.reset(); }
    // in: excitacion mono; devuelve L/R decorrelados
    void process (float in, float& outL, float& outR) {
        static constexpr float sgn[8] = { 1, -1, 1, 1, -1, 1, -1, -1 };
        static constexpr float lft[8] = { 1, -1, 1, -1, 0, 0, 0, 0 };
        static constexpr float rgt[8] = { 0, 0, 0, 0, 1, -1, 1, -1 };
        float v[8]; float sum = 0;
        for (int k = 0; k < 8; ++k) {
            phase[k] += rate[k]; if (phase[k] > 2 * kPi) phase[k] -= 2 * kPi;
            float d = len[k] + modDepth * (1.0f + std::sin (phase[k]));
            v[k] = lines[k].tapFrac (d);
            sum += v[k];
        }
        float l = 0, r = 0;
        for (int k = 0; k < 8; ++k) { l += v[k] * lft[k]; r += v[k] * rgt[k]; }
        const float norm = 0.35355339f; // 1/sqrt(8)
        outL = l * 0.5f * 1.41421356f; outR = r * 0.5f * 1.41421356f;
        float mean = 2.0f * sum / 8.0f;
        for (int k = 0; k < 8; ++k) {
            float z = lp[k].process (v[k] - mean);
            lines[k].push (in * sgn[k] * norm + gain[k] * z + 1.0e-20f);
        }
    }
private:
    float fs = 48000, modDepth = 0;
    std::array<float, 8> times {}, len {}, gain {}, phase {}, rate {};
    std::array<Delay, 8> lines; std::array<OnePoleLP, 8> lp;
};

// Forma de la respiracion (dB y tiempos). Por defecto = "exagerada" (acertada a ciegas el 15-12-2026).
struct BreathShape {
    float platePhDb = -1.0f, plateEndDb = 0.0f;
    float earlyPhDb = -20.0f;
    float latePhDb = -20.0f, lateEndDb = 12.0f; // 1.0.2: el hall ya no desaparece del todo al cantar
    float bloomMs = 300.0f, holdMs = 100.0f;
};

struct Params {
    float mix = 0.25f;        // 0..1
    float decay = 3.5f;       // s (hall); la placa usa una fraccion
    float predelayMs = 20.0f; // 0..150
    float breathe = 0.7f;     // 0..1 (0 = reverb normal)
    float toneHz = 7000.0f;   // amortiguacion
    float width = 1.0f;       // 0..1.2 anchura estereo de la cola (M/S)
    float warmth = 0.10f;     // 0..0.3 saturacion suave de la cola (Calor)
    float bodyDb = 0.0f;      // -3.6..+5.4 dB estante de graves de la cola a 250 Hz (Cuerpo)
    float outDb = 0.0f;       // -12..+12 dB salida
    bool on = true;           // false = senal seca (bypass suave)
    BreathShape shape;
};

class Engine {
public:
    void prepare (double sampleRate, int /*maxBlock*/) {
        fs = (float) sampleRate;
        pre.prepare ((int) (0.2f * fs) + 4);
        inHP.set (120.0f, fs); inLP.set (11000.0f, fs);
        const float apMs[4] = { 3.1f, 4.7f, 7.3f, 11.9f }; const float apG[4] = { 0.72f, 0.70f, 0.65f, 0.61f };
        for (int i = 0; i < 4; ++i) diff[(size_t) i].prepare ((int) std::round (apMs[i] * 0.001f * fs), apG[i]);
        plate.prepare (fs, { .0297f, .0371f, .0411f, .0437f, .0533f, .0617f, .0719f, .0797f }, 0.35f, 0.13f);
        hall.prepare (fs, { .0531f, .0677f, .0793f, .0907f, .1031f, .1171f, .1297f, .1453f }, 0.6f, 0.09f);
        const float erMs[8]  = { 7.1f, 11.3f, 17.9f, 23.5f, 31.7f, 41.3f, 53.9f, 67.1f };
        const float erG[8]   = { .80f, .70f, .62f, .55f, .47f, .40f, .33f, .27f };
        const float erPan[8] = { -.8f, .7f, -.4f, .9f, -.9f, .3f, .6f, -.5f };
        early.prepare ((int) (0.08f * fs));
        for (int i = 0; i < 8; ++i) { erTap[(size_t) i] = (int) (erMs[i] * 0.001f * fs); erGain[(size_t) i] = erG[i]; erP[(size_t) i] = erPan[i]; }
        outHP[0].set (150.0f, fs); outHP[1].set (150.0f, fs);
        bodyLP[0].set (250.0f, fs); bodyLP[1].set (250.0f, fs);
        env.setMs (8.0f, fs);
        refFall = 6.0f / fs;
        phSlew.set (30.0f, 60.0f, fs);
        bloomSlew.set (params.shape.bloomMs / 3.0f, 40.0f, fs);
        for (auto* s : { &gPlate, &gEarly, &gLate, &gMix, &gWidth, &gBody, &gOut, &gOn, &gMakeup }) s->set (20.0f, 20.0f, fs);
        holdSamples = (int) (params.shape.holdMs * 0.001f * fs);
        reset();
        setParams (params, true);
    }
    void reset() {
        pre.clear(); for (auto& a : diff) a.clear(); plate.reset(); hall.reset(); early.clear();
        inHP.reset(); inLP.reset(); outHP[0].reset(); outHP[1].reset(); bodyLP[0].reset(); bodyLP[1].reset();
        env.reset(); refLevel = -60.0f; phSlew.z = 0; bloomSlew.z = 1; sinceActive = 1 << 30;
    }
    void setParams (const Params& p, bool snap = false) {
        params = p;
        plate.setDecay (std::clamp (p.decay * 0.45f, 0.5f, 3.0f));
        hall.setDecay (p.decay);
        plate.setDamping (std::min (p.toneHz, 0.45f * fs));
        hall.setDamping (std::min (p.toneHz * 0.8f, 0.45f * fs));
        bloomSlew.set (std::clamp (p.shape.bloomMs, 20.0f, 2000.0f) / 3.0f, 40.0f, fs); // llega al 95 % en bloomMs
        holdSamples = (int) (std::clamp (p.shape.holdMs, 10.0f, 1000.0f) * 0.001f * fs);
        if (snap) { gMakeup.z = dbToGain (makeupDb (p.breathe)); gMix.z = p.mix; gWidth.z = p.width; gBody.z = dbToGain (p.bodyDb); gOut.z = dbToGain (p.outDb); gOn.z = p.on ? 1.0f : 0.0f; }
    }
    // Compensacion: al respirar, la cola baja mientras cantas; esta ganancia devuelve la reverb
    // total al nivel de Respiracion 0, como en la prueba a ciegas (medido con la voz de Esty, 16-12-2026; recalibrada en 1.0.2 con el hall a -20 dB al cantar).
    // Sin ella, mas Respiracion daba MENOS reverb en las pausas que un reverb normal.
    static float makeupDb (float b) {
        static constexpr float xs[5] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f }, ys[5] = { 0.0f, 2.7f, 4.1f, 4.7f, 4.7f };
        b = std::clamp (b, 0.0f, 1.0f);
        for (int i = 0; i < 4; ++i)
            if (b <= xs[i + 1]) return ys[i] + (ys[i + 1] - ys[i]) * (b - xs[i]) / (xs[i + 1] - xs[i]);
        return ys[4];
    }
    // Indicadores para la interfaz (0..1)
    float phraseLevel() const { return phSlew.z; }
    float bloomLevel() const { return bloomSlew.z; }

    void process (float* L, float* R, int n) {
        const float pdel = std::clamp (params.predelayMs, 0.0f, 150.0f) * 0.001f * fs;
        const float b = std::clamp (params.breathe, 0.0f, 1.0f);
        const float makeupDb_ = dbToGain (makeupDb (b));
        for (int i = 0; i < n; ++i) {
            const float dryL = L[i], dryR = R != nullptr ? R[i] : L[i];
            const float mono = 0.5f * (dryL + dryR);

            // --- detector de frase (causal) ---
            float e = std::sqrt (env.process (mono * mono) + 1.0e-12f);
            float lvl = 20.0f * std::log10 (e);
            refLevel = std::max (lvl, refLevel - refFall);    // pico de la voz, cae 6 dB por segundo
            float ref = refLevel;
            bool active = lvl > -50.0f && lvl > ref - 20.0f;   // ruido de fondo y respiraciones flojas no cuentan
            sinceActive = active ? 0 : std::min (sinceActive + 1, 1 << 30);
            float phrase = sinceActive < holdSamples ? 1.0f : 0.0f; // huecos < 150 ms no cuentan
            float ph = phSlew.process (phrase);                     // 1 = cantando
            float bloom = bloomSlew.process (1.0f - ph);            // crece despacio al acabar la frase

            // --- ganancias de respiracion (dB) escaladas por el mando ---
            const auto& sh = params.shape;
            // Mezcla lineal (no en dB) entre "cantando" y "final de frase": asi el hall sube
            // de verdad al principio de la pausa, antes de que su cola se apague.
            auto lin = [] (float a, float bb, float t) { return a * (1.0f - t) + bb * t; };
            float tp = gPlate.process (lin (dbToGain (b * sh.plateEndDb), dbToGain (b * sh.platePhDb), ph));
            float te = gEarly.process (lin (1.0f, dbToGain (b * sh.earlyPhDb), ph));
            float tl = gLate.process  (lin (dbToGain (b * sh.latePhDb), dbToGain (b * sh.lateEndDb), bloom));
            float mix = gMix.process (params.mix);
            float wid = gWidth.process (std::clamp (params.width, 0.0f, 1.5f));
            float body = gBody.process (dbToGain (std::clamp (params.bodyDb, -12.0f, 12.0f)));
            float og = gOut.process (dbToGain (std::clamp (params.outDb, -24.0f, 24.0f)));
            float on = gOn.process (params.on ? 1.0f : 0.0f);
            float mk = gMakeup.process (makeupDb_);

            // --- excitacion ---
            pre.push (mono);
            float x = pre.tapFrac (pdel);
            x = inLP.process (inHP.process (x));
            float xd = x; for (auto& a : diff) xd = a.process (xd);

            float pL, pR, hL, hR;
            plate.process (xd, pL, pR);
            hall.process (x, hL, hR);
            early.push (x);
            float eL = 0, eR = 0;
            for (size_t k = 0; k < 8; ++k) {
                float t = early.tap (erTap[k]) * erGain[k];
                eL += t * (0.5f - 0.5f * erP[k]); eR += t * (0.5f + 0.5f * erP[k]);
            }
            float wL = 0.55f * tp * pL + 0.65f * (0.45f * te * eL + 0.9f * tl * hL);
            float wR = 0.55f * tp * pR + 0.65f * (0.45f * te * eR + 0.9f * tl * hR);
            wL = outHP[0].process (wL) * mk; wR = outHP[1].process (wR) * mk;
            // Cuerpo: estante de graves (250 Hz) solo en la cola
            wL += (body - 1.0f) * bodyLP[0].process (wL); wR += (body - 1.0f) * bodyLP[1].process (wR);
            // Calor: saturacion suave con ganancia unidad en senal pequena
            const float drive = 1.0f + 80.0f * std::clamp (params.warmth, 0.0f, 0.3f); // la cola es floja (~-30 dBFS): hace falta empuje para que se note
            if (drive > 1.001f) { wL = std::tanh (drive * wL) / drive; wR = std::tanh (drive * wR) / drive; }
            // Anchura: lado (S) escalado
            const float m = 0.5f * (wL + wR), s = 0.5f * (wL - wR) * wid;
            wL = m + s; wR = m - s;

            const float wetL = dryL * (1.0f - mix) + mix * 2.0f * wL, wetR = dryR * (1.0f - mix) + mix * 2.0f * wR;
            L[i] = og * (on * wetL + (1.0f - on) * dryL);
            if (R != nullptr) R[i] = og * (on * wetR + (1.0f - on) * dryR);
        }
    }
private:
    float fs = 48000; Params params;
    Delay pre, early; OnePoleHP inHP; OnePoleLP inLP; std::array<Allpass, 4> diff;
    FDN8 plate, hall; std::array<OnePoleHP, 2> outHP;
    std::array<int, 8> erTap {}; std::array<float, 8> erGain {}, erP {};
    OnePoleLP env; float refLevel = -60.0f, refFall = 0.000125f; Slew phSlew, bloomSlew, gPlate, gEarly, gLate, gMix, gWidth, gBody, gOut, gOn, gMakeup;
    std::array<OnePoleLP, 2> bodyLP;
    int holdSamples = 7200, sinceActive = 1 << 30;
};

} // namespace velvet
