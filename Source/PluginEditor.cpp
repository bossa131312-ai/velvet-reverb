// VELVET 1.0 — interfaz "Espacio"
#include "PluginEditor.h"
#include "BinaryData.h"

namespace {
const juce::Colour cPink (0xffff6fb5), cTurq (0xff4fe3d6), cViolet (0xffb37bff), cBlueV (0xff6f8dff),
    cText (0xffe8ebff), cText2 (0xff9da3cf), cText3 (0xff7d83b0), cTitle (0xffd4d8fb), cWin (0xff05061a);

constexpr int W = 1200, H = 500;

struct Def { const char* id; const char* title; const char* hintTitle; const char* hint; };
const Def defs[] = {
    { "breathe", "RESPIRACIÓN", "Respiración:", "0 = reverb normal. Más alto: placa cerca mientras cantas, hall que florece al soltar." },
    { "hold", "RETENCIÓN", "Retención:", "silencio mínimo para dar la frase por terminada." },
    { "bloom", "FLORACIÓN", "Floración:", "lo que tarda el hall en abrirse al acabar la frase." },
    { "decay", "COLA", "Cola:", "duración del hall al apagarse." },
    { "predelay", "PRE-DELAY", "Pre-delay:", "espera antes de que entre el hall." },
    { "bright", "BRILLO", "Brillo:", "cuántos agudos tiene la cola." },
    { "mix", "MEZCLA", "Mezcla:", "cuánto reverb frente a voz seca." },
    { "width", "ANCHURA", "Anchura:", "apertura estéreo de la cola." },
    { "warmth", "CALOR", "Calor:", "saturación suave de la cola." },
    { "body", "CUERPO", "Cuerpo:", "graves de la cola." },
    { "out", "SALIDA", "Salida:", "nivel final del plugin." },
};
const Def* findDef (const juce::String& id)
{
    for (auto& d : defs) if (id == d.id) return &d;
    return &defs[0];
}
juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

juce::String formatValue (const juce::String& id, double v)
{
    auto comma = [] (juce::String s) { return s.replaceCharacter ('.', ','); };
    if (id == "decay") return comma (juce::String (v, 2)) + " s";
    if (id == "out") return (v > 0 ? "+" : "") + comma (juce::String (v, 1)) + " dB";
    if (id == "hold" || id == "bloom" || id == "predelay") return juce::String (juce::roundToInt (v)) + " ms";
    return juce::String (juce::roundToInt (v)) + "%";
}

float toDisplay (float lin) // 0..1 sobre -60..0 dB
{
    if (lin <= 1.0e-6f) return 0.0f;
    return juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (lin) + 60.0f) / 60.0f);
}
} // namespace

namespace vui {

Fonts::Fonts()
{
    light = juce::Typeface::createSystemTypefaceFor (BinaryData::SairaSemiCondensedLight_ttf, BinaryData::SairaSemiCondensedLight_ttfSize);
    regular = juce::Typeface::createSystemTypefaceFor (BinaryData::SairaSemiCondensedRegular_ttf, BinaryData::SairaSemiCondensedRegular_ttfSize);
    medium = juce::Typeface::createSystemTypefaceFor (BinaryData::SairaSemiCondensedMedium_ttf, BinaryData::SairaSemiCondensedMedium_ttfSize);
    semibold = juce::Typeface::createSystemTypefaceFor (BinaryData::SairaSemiCondensedSemiBold_ttf, BinaryData::SairaSemiCondensedSemiBold_ttfSize);
}

// ---------------------------------------------------------------- mando
void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const bool pink = (bool) s.getProperties().getWithDefault ("pink", true);
    const float size = (float) juce::jmin (w, h), k = size / 100.0f;
    const juce::Point<float> c ((float) x + (float) w * 0.5f, (float) y + (float) h * 0.5f);
    const float ang = a0 + pos * (a1 - a0);
    const bool hot = s.isMouseOverOrDragging();

    juce::Path track; track.addCentredArc (c.x, c.y, 41 * k, 41 * k, 0, a0, a1, true);
    g.setColour (juce::Colour (0xff262c5c));
    g.strokePath (track, juce::PathStrokeType (5 * k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const auto c0 = pink ? cPink : cTurq, c1 = pink ? cViolet : cBlueV;
    juce::ColourGradient grad (c0, c.x - 35 * k, c.y + 35 * k, c1, c.x + 35 * k, c.y - 35 * k, false);
    juce::Path arc; arc.addCentredArc (c.x, c.y, 41 * k, 41 * k, 0, a0, juce::jmax (a0 + 0.01f, ang), true);
    for (auto [wd, al] : { std::pair { 13.0f, 0.10f }, std::pair { 9.0f, 0.18f } }) {
        g.setGradientFill (grad); g.setOpacity (al * (hot ? 1.6f : 1.0f));
        g.strokePath (arc, juce::PathStrokeType (wd * k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setOpacity (1.0f); g.setGradientFill (grad);
    g.strokePath (arc, juce::PathStrokeType (5 * k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // cuerpo
    const float r = 31 * k;
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (c.x - r, c.y - r + 3 * k, 2 * r, 2 * r);
    juce::ColourGradient body (juce::Colour (0xff1d2356), c.x - 0.25f * r, c.y - 0.45f * r, juce::Colour (0xff070818), c.x + 0.6f * r, c.y + 0.9f * r, true);
    body.addColour (0.6, juce::Colour (0xff0d1030));
    g.setGradientFill (body); g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    g.setColour (juce::Colour (hot ? 0xff3a4290 : 0xff2a3066)); g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 1.0f);

    // punto indicador
    const auto p = c.getPointOnCircumference (23 * k, ang);
    g.setColour (c0.withAlpha (0.35f)); g.fillEllipse (p.x - 6 * k, p.y - 6 * k, 12 * k, 12 * k);
    g.setColour (c0); g.fillEllipse (p.x - 3.4f * k, p.y - 3.4f * k, 6.8f * k, 6.8f * k);
    g.setColour (juce::Colours::white.withAlpha (0.85f)); g.fillEllipse (p.x - 2.2f * k, p.y - 2.2f * k, 4.4f * k, 4.4f * k);
}

Knob::Knob (VelvetProcessor& proc, const juce::String& id, const juce::String& t, bool isPink, const Fonts& f,
            std::function<void (const juce::String&)> onHint)
    : paramId (id), title (t), pink (isPink), fonts (f), hint (std::move (onHint))
{
    slider.setSliderStyle (juce::Slider::RotaryVerticalDrag); // como dice la ayuda: arriba/abajo
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setMouseDragSensitivity (200);
    slider.getProperties().set ("pink", isPink);
    slider.onValueChange = [this] { repaint(); };
    slider.setTitle (title);
    addAndMakeVisible (slider);
    attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.state, id, slider);
    slider.textFromValueFunction = [id] (double v) { return formatValue (id, v); }; // despues del attachment, que pone el suyo
    slider.updateText();
    if (auto* prm = proc.state.getParameter (id))
        slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    slider.addMouseListener (this, false);
}

void Knob::resized()
{
    const int d = juce::jmin (getWidth(), getHeight() - 40);
    slider.setBounds ((getWidth() - d) / 2, 0, d, d);
}

void Knob::paint (juce::Graphics& g)
{
    const int d = slider.getHeight();
    g.setFont (fonts.get (fonts.medium, 15.0f)); g.setColour (juce::Colour (0xffdfe3ff));
    g.drawText (title, 0, d + 2, getWidth(), 18, juce::Justification::centred);
    g.setFont (fonts.get (fonts.medium, 14.0f)); g.setColour (pink ? juce::Colour (0xffff9fcf) : juce::Colour (0xff7deee5));
    g.drawText (slider.getTextFromValue (slider.getValue()), 0, d + 20, getWidth(), 18, juce::Justification::centred);
}

void Knob::mouseEnter (const juce::MouseEvent&) { if (hint) hint (paramId); }
void Knob::mouseDown (const juce::MouseEvent& e) { slider.setMouseDragSensitivity (e.mods.isShiftDown() ? 800 : 200); } // Mayus = ajuste fino

// ---------------------------------------------------------------- planeta

Orbit::Orbit (VelvetProcessor& proc)
    : attachment (*proc.state.getParameter ("breathe"), [this] (float v) { value01 = v / 100.0f; repaint(); }, nullptr)
{
    juce::Random rnd (7);
    const int N = 1150; const float ga = juce::MathConstants<float>::pi * (3.0f - std::sqrt (5.0f));
    for (int k = 0; k < N; ++k) {
        const float y = 1 - 2 * (k + 0.5f) / N, rr = std::sqrt (1 - y * y), th = ga * (float) k;
        pts.push_back ({ std::cos (th) * rr, y, std::sin (th) * rr, rnd.nextFloat(), rnd.nextFloat() * 6.28f });
    }
    const float bands[3][3] = { { 1.32f, 1.52f, 0.30f }, { 1.58f, 1.88f, 0.5f }, { 1.95f, 2.08f, 0.2f } };
    for (int k = 0; k < 1500; ++k) {
        float u = rnd.nextFloat(); int b = 0;
        for (int i = 0; i < 3; ++i) { if (u < bands[i][2]) { b = i; break; } u -= bands[i][2]; }
        ring.push_back ({ bands[b][0] + (bands[b][1] - bands[b][0]) * rnd.nextFloat(), rnd.nextFloat() * 6.2832f, rnd.nextFloat(), rnd.nextFloat() - 0.5f });
    }
    for (int k = 0; k < 220; ++k) dust.push_back ({ rnd.nextFloat() * 6.2832f, 1.2f + rnd.nextFloat() * 1.4f, rnd.nextFloat(), rnd.nextFloat() - 0.5f });
    ensureSize (340);
    attachment.sendInitialUpdate();
    setTitle ("Respiración");
}

void Orbit::ensureSize (int n)
{
    n = juce::jlimit (340, 680, n);
    if (n == nImg) return;
    nImg = n; sc = (float) n / 470.0f;
    acc.assign ((size_t) n * (size_t) n * 4, 0.0f);
    img = juce::Image (juce::Image::ARGB, n, n, true);
}

// Angulo del puntero sobre el aro -> valor (el aro va de -140 a +140 grados, hueco abajo)
float Orbit::valueFromAngle (juce::Point<float> p, float previous) const
{
    const auto c = getLocalBounds().toFloat().getCentre();
    float deg = juce::radiansToDegrees (std::atan2 (p.x - c.x, c.y - p.y)); // 0 arriba, horario
    if (deg > 140.0f || deg < -140.0f) return previous < 0.5f ? 0.0f : 1.0f; // en el hueco: se queda en el extremo
    return (deg + 140.0f) / 280.0f;
}

void Orbit::mouseDown (const juce::MouseEvent& e)
{
    attachment.beginGesture(); dragStart = value01; dragY = (float) e.position.y;
    const auto c = getLocalBounds().toFloat().getCentre();
    const float ringR = (float) getWidth() * 214.0f / 470.0f;
    // sobre el aro: se agarra y gira siguiendo el raton; en el planeta: arrastre vertical
    ringDrag = std::abs (e.position.getDistanceFrom (c) - ringR) < 36.0f;
    if (ringDrag) attachment.setValueAsPartOfGesture (std::round (valueFromAngle (e.position, value01) * 100.0f));
}
void Orbit::mouseDrag (const juce::MouseEvent& e)
{
    float v;
    if (ringDrag) v = valueFromAngle (e.position, value01);
    else v = juce::jlimit (0.0f, 1.0f, dragStart + (dragY - (float) e.position.y) / (e.mods.isShiftDown() ? 900.0f : 250.0f));
    attachment.setValueAsPartOfGesture (std::round (v * 100.0f));
}
void Orbit::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const float d = (w.deltaY != 0 ? w.deltaY : w.deltaX) * (w.isReversed ? -1.0f : 1.0f);
    attachment.setValueAsCompleteGesture (juce::jlimit (0.0f, 100.0f, std::round (value01 * 100.0f + (d > 0 ? 2.0f : -2.0f))));
}
void Orbit::mouseUp (const juce::MouseEvent&) { attachment.endGesture(); }
void Orbit::mouseDoubleClick (const juce::MouseEvent&) { attachment.setValueAsCompleteGesture (55.0f); }

void Orbit::tick (float dt, float phrase, float bloom, float level)
{
    clock += dt;
    const float r = value01, target = r > 0.04f ? bloom * (0.3f + 0.7f * r) : 0.0f;
    sb += (target - sb) * juce::jmin (1.0f, dt * 5.0f);
    sl += (level - sl) * juce::jmin (1.0f, dt * 10.0f);
    juce::ignoreUnused (phrase);
    rotY += dt * (0.18f + 0.7f * sb); ringA += dt * (0.25f + 0.9f * sb);
    render();
    repaint();
}

void Orbit::render()
{
    ensureSize (juce::roundToInt (340.0f * juce::jlimit (1.0f, 2.0f, juce::Component::getApproximateScaleFactorForComponent (this))));
    const int kImg = nImg; const float kS = sc;
    std::fill (acc.begin(), acc.end(), 0.0f);
    const float A[3] = { 255, 111, 181 }, B[3] = { 79, 227, 214 };
    auto mix = [&] (float m, float* out) { m = juce::jlimit (0.0f, 1.0f, m); for (int i = 0; i < 3; ++i) out[i] = (A[i] + (B[i] - A[i]) * m) / 255.0f; };
    auto add = [&] (float x, float y, float sz, float al, const float* col) {
        // x, y, sz en unidades de 470
        const float px = x * kS, py = y * kS, s = juce::jmax (1.0f, sz * kS);
        const int x0 = (int) (px - s * 0.5f), y0 = (int) (py - s * 0.5f), n = juce::jmax (1, (int) std::round (s));
        al = juce::jmin (1.0f, al);
        for (int yy = y0; yy < y0 + n; ++yy) {
            if (yy < 0 || yy >= kImg) continue;
            for (int xx = x0; xx < x0 + n; ++xx) {
                if (xx < 0 || xx >= kImg) continue;
                float* p = &acc[((size_t) yy * kImg + (size_t) xx) * 4];
                p[0] += col[0] * al; p[1] += col[1] * al; p[2] += col[2] * al; p[3] += al;
            }
        }
    };
    const float cx = 235, cy = 235, F = 1400, R = 90 + 14 * sl;
    const float cX = std::cos (0.30f), sX = std::sin (0.30f), cZ = std::cos (-0.36f), sZ = std::sin (-0.36f);
    struct P4 { float x, y, z, f; };
    auto cam = [&] (float x, float y, float z) {
        const float y1 = y * cX - z * sX, z1 = y * sX + z * cX;
        const float x2 = x * cZ - y1 * sZ, y2 = x * sZ + y1 * cZ, f = F / (F - z1);
        return P4 { cx + x2 * f, cy + y2 * f, z1, f };
    };

    // atmosfera (aditiva)
    {
        const float rOut = R * (1.32f + 0.5f * sb), rIn = R * 0.85f, peak = 0.16f + 0.18f * sl;
        const int lo = (int) ((cx - R * 1.9f) * kS), hi = (int) ((cx + R * 1.9f) * kS);
        for (int yy = juce::jmax (0, lo); yy < juce::jmin (kImg, hi); ++yy)
            for (int xx = juce::jmax (0, lo); xx < juce::jmin (kImg, hi); ++xx) {
                const float ux = (float) xx / kS, uy = (float) yy / kS;
                float* p = &acc[((size_t) yy * kImg + (size_t) xx) * 4];
                for (int side = 0; side < 2; ++side) {
                    const float ox = side == 0 ? -0.08f : 0.08f;
                    const float d = std::hypot (ux - (cx + ox * R), uy - cy), t = (d - rIn) / (rOut - rIn);
                    if (t <= 0 || t >= 1) continue;
                    const float a = t < 0.18f ? peak * t / 0.18f : peak * (1 - (t - 0.18f) / 0.82f);
                    const float* col = side == 0 ? A : B;
                    p[0] += col[0] / 255.0f * a; p[1] += col[1] / 255.0f * a; p[2] += col[2] / 255.0f * a; p[3] += a;
                }
            }
    }

    // anillos (detras) y polvo
    struct Splat { float x, y, s, a; float c[3]; };
    std::vector<Splat> front; front.reserve (ring.size());
    const float Rs = 90 * (1 + 0.1f * sb);
    for (auto& p : ring) {
        const float th = p.th + ringA / std::sqrt (p.r), rad = Rs * p.r * (1 + sb * 0.25f * p.k);
        const auto q = cam (std::cos (th) * rad, p.j * (2 + 14 * sb), std::sin (th) * rad);
        if (q.z < 0 && std::hypot (q.x - cx, q.y - cy) < R * q.f * 0.98f) continue;
        Splat s { q.x, q.y, (1.0f + 1.2f * p.k) * q.f, (0.45f + 0.5f * p.k) * (q.z < 0 ? 0.7f : 1.0f), {} };
        mix (0.5f + (q.x - cx) / (Rs * 2.1f) * 0.75f + (sb - 0.3f) * 0.35f, s.c);
        if (q.z < 0) add (s.x, s.y, s.s, s.a, s.c); else front.push_back (s);
    }
    for (auto& p : dust) {
        const float a = p.a + ringA * 0.15f, rad = R * (p.r + sb * (0.6f + 1.2f * p.k));
        const auto q = cam (std::cos (a) * rad, p.y * rad * 0.9f, std::sin (a) * rad);
        float c[3]; mix (0.5f + (q.x - cx) / (R * 4) + sb * 0.3f, c);
        add (q.x, q.y, (0.5f + 0.9f * p.k) * q.f, (0.12f + 0.45f * sb) * (0.4f + 0.6f * p.k), c);
    }

    // cuerpo del planeta (encima) + tinte rosa->turquesa + brillo
    {
        float cl[3], cr[3]; mix (sb * 0.4f, cl); mix (1.0f, cr);
        const int lo = (int) ((cx - R) * kS) - 1, hi = (int) ((cx + R) * kS) + 2;
        for (int yy = juce::jmax (0, lo); yy < juce::jmin (kImg, hi); ++yy)
            for (int xx = juce::jmax (0, lo); xx < juce::jmin (kImg, hi); ++xx) {
                const float ux = (float) xx / kS, uy = (float) yy / kS, d = std::hypot (ux - cx, uy - cy);
                if (d > R) continue;
                const float edge = juce::jlimit (0.0f, 1.0f, (R - d) * kS); // borde suave de 1 px
                float* p = &acc[((size_t) yy * kImg + (size_t) xx) * 4];
                const float t = juce::jlimit (0.0f, 1.0f, std::hypot (ux - (cx - 0.3f * R), uy - (cy - 0.35f * R)) / (R * 1.3f));
                const float bc[3] = { (40 - 32 * t) / 255.0f, (30 - 22 * t) / 255.0f, (90 - 60 * t) / 255.0f };
                const float ba = (0.95f + 0.03f * t) * edge;
                for (int i = 0; i < 3; ++i) p[i] = p[i] * (1 - ba) + bc[i] * ba;
                p[3] = p[3] * (1 - ba) + ba;
                const float u = (ux - (cx - R)) / (2 * R);
                float tc[3], ta;
                if (u < 0.5f) { const float w = u / 0.5f; for (int i = 0; i < 3; ++i) tc[i] = cl[i] * (1 - w) + (i == 0 ? 120 : i == 1 ? 70 : 200) / 255.0f * w; ta = 0.62f * (1 - w) + 0.22f * w; }
                else { const float w = (u - 0.5f) / 0.5f; for (int i = 0; i < 3; ++i) tc[i] = (i == 0 ? 120 : i == 1 ? 70 : 200) / 255.0f * (1 - w) + cr[i] * w; ta = 0.22f * (1 - w) + 0.62f * w; }
                const float hl = 0.10f * juce::jmax (0.0f, 1.0f - std::hypot (ux - (cx - 0.35f * R), uy - (cy - 0.4f * R)) / R);
                for (int i = 0; i < 3; ++i) p[i] += (tc[i] * ta + hl) * edge;
            }
    }

    // superficie de particulas
    const float cY = std::cos (rotY), sY = std::sin (rotY);
    for (auto& p : pts) {
        const float rad = R + sb * (10 + 60 * p.k) * (p.k > 0.55f ? 1.0f : 0.25f) + std::sin (clock * 1.4f + p.ph) * (0.8f + 3 * sb);
        const float x0 = p.x * cY + p.z * sY, z0 = -p.x * sY + p.z * cY;
        const auto q = cam (x0 * rad, p.y * rad, z0 * rad);
        if (q.z < -rad * 0.15f && std::hypot (q.x - cx, q.y - cy) < R * 0.97f) continue;
        const float nx = (q.x - cx) / rad, ny = (q.y - cy) / rad, nz = q.z / rad;
        const float lit = juce::jlimit (0.12f, 1.0f, 0.35f + 0.75f * (-0.5f * nx - 0.45f * ny + 0.74f * nz));
        const float band = 0.62f + 0.38f * std::sin (p.y * 13 + std::sin (p.x * 3 + p.z * 2) * 1.5f);
        float c[3]; mix (0.5f + nx * 0.85f + (sb - 0.3f) * 0.4f, c);
        add (q.x, q.y, (1.0f + 1.3f * p.k) * q.f, (0.22f + 0.7f * lit) * band, c);
    }
    for (auto& s : front) add (s.x, s.y, s.s, s.a, s.c);

    // volcar a la imagen (premultiplicada)
    juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
    for (int yy = 0; yy < kImg; ++yy)
        for (int xx = 0; xx < kImg; ++xx) {
            const float* p = &acc[((size_t) yy * kImg + (size_t) xx) * 4];
            const float r = juce::jmin (1.0f, p[0]), g = juce::jmin (1.0f, p[1]), b = juce::jmin (1.0f, p[2]);
            const float a = juce::jmin (1.0f, juce::jmax (juce::jmax (p[3], r), juce::jmax (g, b)));
            auto* px = (juce::PixelARGB*) bd.getPixelPointer (xx, yy);
            px->setARGB ((juce::uint8) (a * 255), (juce::uint8) (r * 255), (juce::uint8) (g * 255), (juce::uint8) (b * 255));
        }
}

void Orbit::paint (juce::Graphics& g)
{
    const float k = (float) getWidth() / 470.0f;
    g.drawImage (img, getLocalBounds().toFloat());
    const juce::Point<float> c (235 * k, 235 * k);
    const float rad = 214 * k;
    g.setColour (juce::Colour (0xff1a1f4a));
    g.drawEllipse (c.x - rad, c.y - rad, 2 * rad, 2 * rad, 9 * k);
    g.setColour (juce::Colour (0xff3a4180));
    for (int i = 0; i < 4; ++i) {
        const float a = (float) i * juce::MathConstants<float>::halfPi;
        g.drawLine (juce::Line<float> (c.getPointOnCircumference (220 * k, a), c.getPointOnCircumference (232 * k, a)), 1.5f);
    }
    const float a0 = juce::degreesToRadians (-140.0f), a1 = a0 + juce::degreesToRadians (280.0f) * value01;
    juce::ColourGradient grad (cPink, 30 * k, 300 * k, cTurq, 440 * k, 170 * k, false);
    grad.addColour (0.5, juce::Colour (0xffa77bff));
    juce::Path arc; arc.addCentredArc (c.x, c.y, rad, rad, 0, a0, juce::jmax (a0 + 0.01f, a1), true);
    for (auto [wd, al] : { std::pair { 24.0f, 0.10f }, std::pair { 15.0f, 0.22f }, std::pair { 9.0f, 1.0f } }) {
        g.setGradientFill (grad); g.setOpacity (al);
        g.strokePath (arc, juce::PathStrokeType (wd * k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setOpacity (1.0f);
    const auto h = c.getPointOnCircumference (rad, a1);
    for (auto [r, al] : { std::pair { 20.0f, 0.18f }, std::pair { 15.0f, 0.35f } }) {
        g.setColour (cTurq.withAlpha (al)); g.fillEllipse (h.x - r * k, h.y - r * k, 2 * r * k, 2 * r * k);
    }
    g.setColour (cTurq); g.fillEllipse (h.x - 11 * k, h.y - 11 * k, 22 * k, 22 * k);
    g.setColour (juce::Colour (0xffe9fffd)); g.fillEllipse (h.x - 5 * k, h.y - 5 * k, 10 * k, 10 * k);
}

} // namespace vui

// ---------------------------------------------------------------- editor
VelvetEditor::VelvetEditor (VelvetProcessor& p) : AudioProcessorEditor (p), proc (p), orbit (p)
{
    setLookAndFeel (&lnf);
    setOpaque (true);
    buildSky();
    addAndMakeVisible (orbit);
    orbit.addMouseListener (this, false);
    auto mk = [this] (const char* id, bool pink) {
        knobs.push_back (std::make_unique<vui::Knob> (proc, id, u8 (findDef (id)->title), pink, fonts, [this] (const juce::String& h) { setHint (h); }));
        addAndMakeVisible (*knobs.back());
    };
    mk ("hold", true); mk ("bloom", false);
    mk ("decay", true); mk ("predelay", false); mk ("bright", true);
    mk ("mix", false); mk ("width", true); mk ("warmth", false); mk ("body", true);
    mk ("out", false);
    setSize (W, H);
    setHint ("breathe");
    lastTick = juce::Time::getHighResolutionTicks();
    startTimerHz (25);
}

VelvetEditor::~VelvetEditor() { stopTimer(); setLookAndFeel (nullptr); }

void VelvetEditor::buildSky()
{
    sky = juce::Image (juce::Image::RGB, juce::roundToInt (W * skyScale), juce::roundToInt (H * skyScale), true);
    juce::Graphics g (sky);
    g.addTransform (juce::AffineTransform::scale (skyScale));
    g.fillAll (cWin);
    juce::Random rnd (11);
    auto blob = [&] (float x, float y, float r, juce::Colour col, float a) {
        juce::ColourGradient gr (col.withAlpha (a), x, y, col.withAlpha (0.0f), x + r, y, true);
        g.setGradientFill (gr); g.fillEllipse (x - r, y - r, 2 * r, 2 * r);
    };
    blob (600, 250, 360, juce::Colour (60, 40, 140), 0.30f);
    for (int k = 0; k < 140; ++k) { const float u = rnd.nextFloat();
        blob (380 + u * 170 + (rnd.nextFloat() - 0.5f) * 140, 500 - u * 420 + (rnd.nextFloat() - 0.5f) * 80, 10 + rnd.nextFloat() * 45, juce::Colour (255, 90, 170), 0.02f + rnd.nextFloat() * 0.04f); }
    for (int k = 0; k < 140; ++k) { const float u = rnd.nextFloat();
        blob (700 + u * 200 + (rnd.nextFloat() - 0.5f) * 140, 20 + u * 460 + (rnd.nextFloat() - 0.5f) * 80, 10 + rnd.nextFloat() * 45, juce::Colour (60, 220, 215), 0.015f + rnd.nextFloat() * 0.035f); }
    for (int k = 0; k < 40; ++k)
        blob (rnd.nextFloat() * W, rnd.nextFloat() * H, 30 + rnd.nextFloat() * 90, rnd.nextBool() ? juce::Colour (160, 90, 255) : juce::Colour (70, 80, 200), 0.03f + rnd.nextFloat() * 0.04f);
    for (int k = 0; k < 320; ++k) {
        const float s = 0.3f + rnd.nextFloat() * rnd.nextFloat() * 1.4f;
        g.setColour (juce::Colour (220, 225, 255).withAlpha (0.25f + 0.55f * rnd.nextFloat() * (0.4f + s * 0.4f)));
        g.fillRect (rnd.nextFloat() * W, rnd.nextFloat() * H, s, s);
    }
}

void VelvetEditor::setHint (const juce::String& id)
{
    const auto* d = findDef (id);
    hintTitle = u8 (d->hintTitle); hintText = u8 (d->hint);
    repaint (0, H - 30, W, 30);
}

void VelvetEditor::resized()
{
    const int top = 66, bodyH = H - 30 - top - 10;
    rDet = { 16, top, 262, bodyH };
    rCenter = { rDet.getRight() + 14, top, 436, bodyH };
    rEsp = { rCenter.getRight() + 14, top, 316, bodyH };
    rOut = { rEsp.getRight() + 14, top, 112, bodyH };
    orbit.setBounds (rCenter.getCentreX() - 170, top + 32, 340, 340);

    // deteccion: 2 mandos
    const int dk = 120;
    knobs[0]->setBounds (rDet.getX() + 10, rDet.getY() + 140, dk, 78 + 40);
    knobs[1]->setBounds (rDet.getRight() - 10 - dk, rDet.getY() + 140, dk, 78 + 40);
    // espacio: 3 columnas
    const int cw = (rEsp.getWidth() - 20) / 3, ch = (rEsp.getHeight() - 56) / 3;
    for (int i = 0; i < 7; ++i) {
        const int col = i == 6 ? 1 : i % 3, row = i / 3;
        knobs[(size_t) (2 + i)]->setBounds (rEsp.getX() + 10 + col * cw, rEsp.getY() + 52 + row * ch + (ch - 104) / 2, cw, 104);
    }
    knobs[9]->setBounds (rOut.getX() + 4, rOut.getBottom() - 112, rOut.getWidth() - 8, 58 + 40);

    rPresetName = { 600 - 125, 14, 250, 34 };
    rPresetPrev = { rPresetName.getX() - 30, 14, 30, 34 };
    rPresetNext = { rPresetName.getRight(), 14, 30, 34 };
    rA = { rPresetNext.getRight() + 18, 17, 36, 28 };
    rB = { rA.getRight(), 17, 36, 28 };
    rPower = { W - 22 - 40, 11, 40, 40 };
}

static void panel (juce::Graphics& g, juce::Rectangle<int> r)
{
    auto f = r.toFloat();
    g.setColour (juce::Colour (8, 10, 30).withAlpha (0.62f)); g.fillRoundedRectangle (f, 12);
    g.setColour (juce::Colour (120, 130, 230).withAlpha (0.30f)); g.drawRoundedRectangle (f.reduced (0.5f), 12, 1);
}

void VelvetEditor::paint (juce::Graphics& g)
{
    const float s = juce::jlimit (1.0f, 3.0f, juce::Component::getApproximateScaleFactorForComponent (this));
    if (std::abs (s - skyScale) > 0.01f) { skyScale = s; buildSky(); }
    g.drawImage (sky, getLocalBounds().toFloat()); // misma escala que la pantalla: copia directa, sin remuestrear

    // ---- cabecera
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (fonts.get (fonts.light, 40.0f).withExtraKerningFactor (0.26f), "VELVET", 22, 45);
        juce::Path p; ga.createPath (p);
        juce::ColourGradient vg (cPink, 22, 0, cTurq, 212, 0, false); vg.addColour (0.55, juce::Colour (0xffb9a7ff));
        g.setGradientFill (vg); g.fillPath (p);
    }
    auto pill = juce::Rectangle<int> (rPresetPrev.getX() - 8, 10, rB.getRight() + 8 - (rPresetPrev.getX() - 8), 42).toFloat();
    g.setColour (juce::Colour (8, 10, 30).withAlpha (0.7f)); g.fillRoundedRectangle (pill, 21);
    g.setColour (juce::Colour (120, 130, 230).withAlpha (0.35f)); g.drawRoundedRectangle (pill.reduced (0.5f), 21, 1);
    g.setFont (fonts.get (fonts.regular, 30.0f));
    g.setColour (hover == 1 ? cText : cText2); g.drawText (juce::String::fromUTF8 ("‹"), rPresetPrev, juce::Justification::centred);
    g.setColour (hover == 2 ? cText : cText2); g.drawText (juce::String::fromUTF8 ("›"), rPresetNext, juce::Justification::centred);
    g.setFont (fonts.get (fonts.regular, 18.0f)); g.setColour (hover == 3 ? juce::Colours::white : cText);
    g.drawText (proc.getProgramName (proc.currentPreset()), rPresetName, juce::Justification::centred);
    g.setColour (juce::Colour (120, 130, 230).withAlpha (0.35f)); g.fillRect (rA.getX() - 10, 18, 1, 26);
    {
        auto ab = rA.getUnion (rB).toFloat();
        g.drawRoundedRectangle (ab.reduced (0.5f), 14, 1);
        const auto sel = (proc.currentSlot() == 0 ? rA : rB).toFloat().reduced (1);
        g.setColour (cTurq.withAlpha (0.18f)); g.fillRoundedRectangle (sel, 13);
        g.setColour (cTurq); g.drawRoundedRectangle (sel, 13, 1.2f);
        g.setFont (fonts.get (fonts.semibold, 15.0f));
        g.setColour (proc.currentSlot() == 0 ? cTurq : cText2); g.drawText ("A", rA, juce::Justification::centred);
        g.setColour (proc.currentSlot() == 1 ? cTurq : cText2); g.drawText ("B", rB, juce::Justification::centred);
    }
    {
        const bool on = proc.state.getRawParameterValue ("power")->load() > 0.5f;
        const auto pc = on ? cTurq : juce::Colour (0xff5a608f);
        auto r = rPower.toFloat();
        if (on) { g.setColour (cTurq.withAlpha (0.15f)); g.fillEllipse (r.expanded (4)); }
        g.setColour (pc); g.drawEllipse (r.reduced (0.75f), 1.5f);
        juce::Path pw; const auto c = r.getCentre();
        pw.addCentredArc (c.x, c.y, 8, 8, 0, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        pw.startNewSubPath (c.x, c.y - 11); pw.lineTo (c.x, c.y - 2);
        g.strokePath (pw, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // ---- paneles
    panel (g, rDet); panel (g, rEsp); panel (g, rOut);
    auto title = [&] (juce::Rectangle<int> r, const juce::String& t, juce::Justification j) {
        g.setFont (fonts.get (fonts.medium, 22.0f).withExtraKerningFactor (0.07f)); g.setColour (cTitle);
        g.drawText (t, r.getX() + 16, r.getY() + 10, r.getWidth() - 32, 30, j);
        g.setColour (juce::Colour (120, 130, 230).withAlpha (0.20f)); g.fillRect (r.getX() + 16, r.getY() + 44, r.getWidth() - 32, 1);
    };
    title (rDet, u8 ("DETECCIÓN"), juce::Justification::centredLeft);
    title (rEsp, "ESPACIO", juce::Justification::centredLeft);
    title (rOut, "SALIDA", juce::Justification::centred);
}

void VelvetEditor::paintOverChildren (juce::Graphics& g)
{
    const float breathe = proc.state.getRawParameterValue ("breathe")->load();
    const bool sing = phrase > 0.5f, outAudible = sincePhrase < proc.state.getRawParameterValue ("decay")->load() + 1.0f; // la cola aun suena
    const float bloomVis = outAudible ? bloom : 0.0f;
    const bool bl = bloomVis > 0.3f;

    // ---- pildoras CANTA / FLORECE
    auto pillBox = [&] (juce::Rectangle<float> r, bool lit, juce::Colour c, const juce::String& txt, bool mic) {
        if (lit) { g.setColour (c.withAlpha (0.10f)); g.fillRoundedRectangle (r.expanded (5), 30); g.setColour (c.withAlpha (0.14f)); g.fillRoundedRectangle (r, 26); }
        g.setColour (lit ? c : c.withAlpha (0.32f)); g.drawRoundedRectangle (r.reduced (0.75f), 26, 1.5f);
        const auto tc = lit ? c.brighter (0.5f) : c.withMultipliedSaturation (0.4f).withAlpha (0.6f);
        g.setColour (tc);
        juce::Path icon = juce::Drawable::parseSVGPath (mic ? "M9 3h6v8a3 3 0 0 1-6 0zM5.5 11a6.5 6.5 0 0 0 13 0M12 17.5V21M8.5 21h7"
                                                            : "M13 3c2.6 2.4 3.6 5.4 3.6 8.4S15 17.6 13 19c-2-1.4-3.6-4.6-3.6-7.6S10.4 5.4 13 3ZM9.6 9.6C7 8.6 4.6 8.8 3 9.6c.4 4.4 3.8 8.6 10 9.4M16.4 9.6c2.6-1 5-.8 6.6 0-.4 4.4-3.8 8.6-10 9.4");
        icon.applyTransform (icon.getTransformToScaleToFit (r.getCentreX() - 9, r.getY() + 6, 18, 18, true));
        g.strokePath (icon, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setFont (fonts.get (fonts.medium, 14.0f).withExtraKerningFactor (0.07f));
        g.drawText (txt, r.withTrimmedTop (26), juce::Justification::centred);
    };
    const float pw = (float) (rDet.getWidth() - 32 - 12) / 2.0f;
    pillBox ({ (float) rDet.getX() + 16, (float) rDet.getY() + 62, pw, 54 }, sing, cPink, "CANTA", true);
    pillBox ({ (float) rDet.getX() + 28 + pw, (float) rDet.getY() + 62, pw, 54 }, bl, cTurq, "FLORECE", false);

    // ---- barra IN
    {
        const float y = (float) rDet.getBottom() - 22, x = (float) rDet.getX() + 40, w = (float) rDet.getWidth() - 58;
        g.setFont (fonts.get (fonts.medium, 12.0f)); g.setColour (cText3);
        g.drawText ("IN", rDet.getX() + 16, (int) y - 7, 24, 14, juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xff10132e)); g.fillRoundedRectangle (x, y - 2, w, 4, 2);
        juce::ColourGradient ig (cTurq, x, 0, cPink, x + w, 0, false); ig.addColour (0.7, cViolet);
        g.setGradientFill (ig); g.fillRoundedRectangle (x, y - 2, w * toDisplay (inLvl), 4, 2);
    }

    // ---- titulo central y estado
    g.setFont (fonts.get (fonts.medium, 22.0f).withExtraKerningFactor (0.07f));
    {
        const auto t1 = u8 ("RESPIRACIÓN "), t2 = juce::String (juce::roundToInt (breathe)) + "%";
        juce::GlyphArrangement a; a.addLineOfText (g.getCurrentFont(), t1 + t2, 0, 0);
        const float tw = a.getBoundingBox (0, -1, true).getWidth();
        juce::GlyphArrangement a1; a1.addLineOfText (g.getCurrentFont(), t1, 0, 0);
        const float w1 = a1.getBoundingBox (0, -1, true).getWidth(), x0 = (float) rCenter.getCentreX() - tw / 2;
        g.setColour (cTitle); g.drawText (t1, (int) x0, rCenter.getY(), (int) w1 + 4, 30, juce::Justification::centredLeft);
        g.setColour (cTurq); g.drawText (t2, (int) (x0 + w1), rCenter.getY(), 80, 30, juce::Justification::centredLeft);
    }
    {
        const auto st = breathe < 4 ? juce::String ("reverb normal") : sing ? u8 ("cantando · placa") : bloomVis > 0.2f ? juce::String ("florece el hall") : juce::String ("silencio");
        const float y = (float) orbit.getBottom() + 14, cx = (float) rCenter.getCentreX();
        juce::ColourGradient l1 (juce::Colour (0x003a4180), cx - 160, y, juce::Colour (0xff3a4180), cx - 70, y, false);
        g.setGradientFill (l1); g.fillRect (cx - 160, y, 90.0f, 1.0f);
        juce::ColourGradient l2 (juce::Colour (0xff3a4180), cx + 70, y, juce::Colour (0x003a4180), cx + 160, y, false);
        g.setGradientFill (l2); g.fillRect (cx + 70, y, 90.0f, 1.0f);
        juce::Path star; star.addStar ({ cx - 56, y }, 4, 2.0f, 8.0f);
        g.setColour (cTurq); g.fillPath (star);
        g.setFont (fonts.get (fonts.regular, 15.0f)); g.setColour (sing ? juce::Colour (0xffffb3d8) : juce::Colour (0xff9cf1e9));
        g.drawText (st, (int) cx - 44, (int) y - 10, 120, 20, juce::Justification::centredLeft);
    }

    // ---- medidores de salida
    {
        const int top = rOut.getY() + 60, bottom = knobs[9]->getY() - 30, bw = 13;
        const int x0 = rOut.getCentreX() - bw - 5;
        for (int c = 0; c < 2; ++c) {
            auto r = juce::Rectangle<float> ((float) (x0 + c * (bw + 10)), (float) top, (float) bw, (float) (bottom - top));
            g.setColour (juce::Colour (0xff0c0f2a)); g.fillRoundedRectangle (r, 6.5f);
            const float hgt = r.getHeight() * toDisplay (outRms[c]);
            auto fill = r.withTop (r.getBottom() - hgt);
            const auto col = c == 0 ? cPink : cTurq;
            juce::ColourGradient mg (col.brighter (0.6f), 0, r.getY(), col.darker (0.5f), 0, r.getBottom(), false);
            mg.addColour (0.4, col);
            if (hgt > 1) {
                g.setColour (col.withAlpha (0.25f)); g.fillRoundedRectangle (fill.expanded (3, 0), 6.5f);
                g.setGradientFill (mg); g.fillRoundedRectangle (fill, 6.5f);
            }
            const float hy = r.getBottom() - r.getHeight() * toDisplay (outHold[c]);
            if (outHold[c] > 1.0e-5f) { g.setColour (cText); g.fillRect (r.getX(), hy - 1, r.getWidth(), 2.0f); }
        }
        const float pk = juce::jmax (outHold[0], outHold[1]);
        const auto txt = pk <= 1.0e-5f ? juce::String::fromUTF8 ("−∞") : juce::String (juce::Decibels::gainToDecibels (pk), 1).replaceCharacter ('.', ',').replace ("-", juce::String::fromUTF8 ("−")) + " dB";
        g.setFont (fonts.get (fonts.regular, 14.0f)); g.setColour (pk > 1.0f ? juce::Colour (0xffff7a6b) : juce::Colour (0xffb9bee8));
        g.drawText (txt, rOut.getX(), bottom + 4, rOut.getWidth(), 20, juce::Justification::centred);
    }

    // ---- pie
    g.setColour (juce::Colour (120, 130, 230).withAlpha (0.16f)); g.fillRect (0, H - 30, W, 1);
    g.setFont (fonts.get (fonts.semibold, 14.0f)); g.setColour (cText);
    const int tw = (int) juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), hintTitle) + 6;
    g.drawText (hintTitle, 22, H - 30, tw, 30, juce::Justification::centredLeft);
    g.setFont (fonts.get (fonts.regular, 14.0f)); g.setColour (cText2);
    g.drawText (hintText, 22 + tw, H - 30, 760 - tw, 30, juce::Justification::centredLeft, true);
    g.setColour (cText3);
    g.drawText (u8 ("Arrastra arriba o abajo · doble clic restablece · 1.0"), W - 22 - 380, H - 30, 380, 30, juce::Justification::centredRight);
}

void VelvetEditor::timerCallback()
{
    const auto now = juce::Time::getHighResolutionTicks();
    const float dt = juce::jlimit (0.0f, 0.1f, (float) juce::Time::highResolutionTicksToSeconds (now - lastTick)); lastTick = now;
    auto& m = proc.meters;
    const float fall = std::pow (10.0f, -24.0f * dt / 20.0f); // los medidores caen 24 dB/s
    inLvl = juce::jmax (juce::jmax (m.inRms[0].load(), m.inRms[1].load()), inLvl * fall);
    for (int c = 0; c < 2; ++c) {
        outRms[c] = juce::jmax (m.outRms[c].load(), outRms[c] * fall);
        const float pk = m.outPeak[c].load();
        holdAge[c] += dt;
        if (pk >= outHold[c] || holdAge[c] > 1.5f) { outHold[c] = pk; holdAge[c] = 0; }
    }
    phrase = m.phrase.load(); bloom = m.bloom.load();
    sincePhrase = phrase > 0.5f ? 0.0f : sincePhrase + dt;
    const float level = juce::jlimit (0.0f, 1.0f, (toDisplay (juce::jmax (m.inRms[0].load(), m.inRms[1].load())) - 0.4f) / 0.6f);
    orbit.tick (dt, phrase, bloom, level);
    repaint (rDet.withTrimmedTop (50).withHeight (80)); // pildoras
    repaint (rDet.withTop (rDet.getBottom() - 34));      // IN
    repaint (rCenter.withHeight (32));                   // titulo
    repaint (rCenter.withTop (orbit.getBottom()).withHeight (30));
    repaint (rOut.withTrimmedTop (50).withBottom (knobs[9]->getY()));
    if ((proc.state.getRawParameterValue ("power")->load() > 0.5f) != (lastPower > 0.5f)) { lastPower = proc.state.getRawParameterValue ("power")->load(); repaint (rPower.expanded (6)); }
    if (proc.currentPreset() != lastPreset || proc.currentSlot() != lastSlot) { lastPreset = proc.currentPreset(); lastSlot = proc.currentSlot(); repaint (0, 0, W, 62); }
}

void VelvetEditor::stepPreset (int d)
{
    const int n = (int) VelvetProcessor::presets().size();
    proc.applyPreset ((proc.currentPreset() + d + n) % n);
    const auto& p = VelvetProcessor::presets()[(size_t) proc.currentPreset()];
    hintTitle = u8 (p.name) + ":"; hintText = u8 (p.info);
    repaint();
}

void VelvetEditor::showPresetMenu()
{
    juce::PopupMenu menu; std::map<juce::String, juce::PopupMenu> cats; juce::StringArray order;
    const auto& list = VelvetProcessor::presets();
    for (int i = 0; i < (int) list.size(); ++i) {
        const auto c = u8 (list[(size_t) i].category);
        if (! order.contains (c)) order.add (c);
        cats[c].addItem (i + 1, u8 (list[(size_t) i].name), true, i == proc.currentPreset());
    }
    for (auto& c : order) menu.addSubMenu (c, cats[c]);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (rPresetName)),
        [safe = juce::Component::SafePointer<VelvetEditor> (this)] (int r) { if (safe != nullptr && r > 0) safe->stepPreset (r - 1 - safe->proc.currentPreset()); });
}

void VelvetEditor::mouseUp (const juce::MouseEvent& e)
{
    if (e.eventComponent != this) return;
    const auto p = e.getPosition();
    if (rPresetPrev.contains (p)) stepPreset (-1);
    else if (rPresetNext.contains (p)) stepPreset (1);
    else if (rPresetName.contains (p)) showPresetMenu();
    else if (rA.contains (p)) { proc.selectSlot (0); repaint(); }
    else if (rB.contains (p)) { proc.selectSlot (1); repaint(); }
    else if (rPower.contains (p)) {
        if (auto* prm = proc.state.getParameter ("power")) {
            prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->getValue() > 0.5f ? 0.0f : 1.0f); prm->endChangeGesture();
        }
        repaint (rPower.expanded (6));
    }
}

void VelvetEditor::mouseMove (const juce::MouseEvent& e)
{
    if (e.eventComponent == &orbit) { setHint ("breathe"); return; }
    if (e.eventComponent != this) return;
    const auto p = e.getPosition();
    const int h = rPresetPrev.contains (p) ? 1 : rPresetNext.contains (p) ? 2 : rPresetName.contains (p) ? 3 : 0;
    const bool clickable = h != 0 || rA.contains (p) || rB.contains (p) || rPower.contains (p);
    setMouseCursor (clickable ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (h != hover) { hover = h; repaint (0, 0, W, 62); }
}
