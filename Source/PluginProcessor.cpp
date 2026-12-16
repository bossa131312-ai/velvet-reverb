// VELVET 1.0 — procesador
#include "PluginProcessor.h"
#include "PluginEditor.h"

VelvetProcessor::VelvetProcessor()
    : AudioProcessor (BusesProperties()
          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "VELVET", layout())
{
    state.state.setProperty ("preset", 0, nullptr);
    slots[0] = state.copyState(); slots[1] = state.copyState();
}

juce::AudioProcessorValueTreeState::ParameterLayout VelvetProcessor::layout()
{
    using P = juce::AudioParameterFloat; using R = juce::NormalisableRange<float>;
    using A = juce::AudioParameterFloatAttributes;
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<P> (juce::ParameterID { "breathe", 1 }, "Respiracion", R (0, 100, 1), 50.0f, A().withLabel ("%")));
    l.add (std::make_unique<P> (juce::ParameterID { "mix", 1 }, "Mezcla", R (0, 100, 1), 30.0f, A().withLabel ("%")));
    l.add (std::make_unique<P> (juce::ParameterID { "decay", 1 }, "Cola", R (0.8f, 8.0f, 0.01f, 0.5f), 3.5f, A().withLabel ("s")));
    l.add (std::make_unique<P> (juce::ParameterID { "predelay", 1 }, "Pre-delay", R (0, 150, 1), 20.0f, A().withLabel ("ms")));
    l.add (std::make_unique<P> (juce::ParameterID { "bright", 1 }, "Brillo", R (0, 100, 1), 55.0f, A().withLabel ("%")));
    l.add (std::make_unique<P> (juce::ParameterID { "hold", 1 }, "Retencion", R (40, 400, 1), 100.0f, A().withLabel ("ms")));
    l.add (std::make_unique<P> (juce::ParameterID { "bloom", 1 }, "Floracion", R (100, 1000, 1), 300.0f, A().withLabel ("ms")));
    l.add (std::make_unique<P> (juce::ParameterID { "width", 1 }, "Anchura", R (0, 120, 1), 100.0f, A().withLabel ("%")));
    l.add (std::make_unique<P> (juce::ParameterID { "warmth", 1 }, "Calor", R (0, 30, 1), 10.0f, A().withLabel ("%")));
    l.add (std::make_unique<P> (juce::ParameterID { "body", 1 }, "Cuerpo", R (0, 30, 1), 12.0f, A().withLabel ("%")));
    l.add (std::make_unique<P> (juce::ParameterID { "out", 1 }, "Salida", R (-12, 12, 0.5f), 0.0f, A().withLabel ("dB")));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "power", 1 }, "Encendido", true));
    return l;
}

const std::vector<VelvetPreset>& VelvetProcessor::presets()
{
    static const std::vector<VelvetPreset> list {
        { "Balada", "Balada Velvet", 50, 3.5f, 30, "El de serie: placa y algo de hall mientras cantas, el hall florece en las pausas." },
        { "Balada", "Piano y voz", 45, 4.2f, 30, "Hall más largo para huecos entre frases lentas." },
        { "Íntimo", "Susurro cercano", 30, 1.6f, 20, "Placa corta y poco hall: la voz pegada al oído." },
        { "Íntimo", "Habitación de noche", 40, 2.2f, 24, "Un cuarto que se abre al acabar la frase." },
        { "Pop", "Pop lead", 45, 2.4f, 25, "Voz delante; el hall asoma sobre todo al final." },
        { "Pop", "Estribillo grande", 55, 3.2f, 32, "Más espacio para dobles y coros." },
        { "Worship", "Catedral que respira", 70, 5.5f, 38, "Hall enorme que florece en cada respiro." },
        { "Worship", "Sala de góspel", 60, 4.0f, 34, "Sala amplia y brillante." },
        { "Hablado", "Podcast cálido", 20, 1.2f, 14, "Casi nada: da cuerpo sin que se note el reverb." },
        { "Hablado", "Narrador", 35, 1.8f, 20, "Un poco de aire tras cada frase dicha." },
        { "Efecto", "Respiración extrema", 100, 5.0f, 40, "El efecto a tope: casi solo placa al cantar y gran floración." },
        { "Efecto", "Sueño", 90, 7.0f, 45, "Colas largas que se encienden en los silencios." },
    };
    return list;
}

const juce::String VelvetProcessor::getProgramName (int i)
{
    const auto& p = presets();
    return juce::isPositiveAndBelow (i, (int) p.size()) ? juce::String::fromUTF8 (p[(size_t) i].name) : juce::String();
}

void VelvetProcessor::applyPreset (int index)
{
    const auto& list = presets();
    if (! juce::isPositiveAndBelow (index, (int) list.size())) return;
    const auto& p = list[(size_t) index];
    auto set = [this] (const char* id, float v) {
        if (auto* prm = state.getParameter (id)) {
            prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); prm->endChangeGesture();
        }
    };
    // los presets fijan lo que define su caracter; el resto vuelve a su valor de serie
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (r->getParameterID() != "power" && r->getParameterID() != "out") {
                r->beginChangeGesture(); r->setValueNotifyingHost (r->getDefaultValue()); r->endChangeGesture();
            }
    set ("breathe", p.breathe); set ("decay", p.decay); set ("mix", p.mix);
    state.state.setProperty ("preset", index, nullptr);
}

void VelvetProcessor::selectSlot (int newSlot)
{
    if (newSlot == slot || ! juce::isPositiveAndBelow (newSlot, 2)) return;
    slots[slot] = state.copyState();
    slot = newSlot;
    state.replaceState (slots[slot].createCopy());
}

bool VelvetProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void VelvetProcessor::prepareToPlay (double sr, int block)
{
    engine.prepare (sr, block);
    engine.setParams (read(), true);
}

static void measure (const juce::AudioBuffer<float>& b, int chans, std::atomic<float>* pk, std::atomic<float>* rms)
{
    const int n = b.getNumSamples();
    for (int c = 0; c < 2; ++c) {
        const int src = juce::jmin (c, chans - 1);
        if (src < 0 || n == 0) { pk[c] = 0; rms[c] = 0; continue; }
        pk[c] = b.getMagnitude (src, 0, n);
        rms[c] = b.getRMSLevel (src, 0, n);
    }
}

void VelvetProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int ins = getTotalNumInputChannels(), outs = getTotalNumOutputChannels(), n = buf.getNumSamples();
    if (ins == 1 && outs == 2) buf.copyFrom (1, 0, buf, 0, 0, n);
    measure (buf, outs, meters.inPeak, meters.inRms);
    engine.setParams (read());
    engine.process (buf.getWritePointer (0), outs > 1 ? buf.getWritePointer (1) : nullptr, n);
    measure (buf, outs, meters.outPeak, meters.outRms);
    meters.phrase = engine.phraseLevel();
    meters.bloom = engine.bloomLevel();
}

velvet::Params VelvetProcessor::read() const
{
    auto v = [this] (const char* id) { return state.getRawParameterValue (id)->load(); };
    velvet::Params p;
    p.breathe = v ("breathe") * 0.01f;
    p.mix = v ("mix") * 0.01f;
    p.decay = v ("decay");
    p.predelayMs = v ("predelay");
    p.toneHz = 2000.0f * std::pow (8.0f, v ("bright") * 0.01f);
    p.shape.holdMs = v ("hold");
    p.shape.bloomMs = v ("bloom");
    p.width = v ("width") * 0.01f;
    p.warmth = v ("warmth") * 0.01f;
    p.bodyDb = (v ("body") - 12.0f) / 30.0f * 9.0f;
    p.outDb = v ("out");
    p.on = v ("power") > 0.5f;
    return p;
}

juce::AudioProcessorEditor* VelvetProcessor::createEditor() { return new VelvetEditor (*this); }

void VelvetProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = state.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void VelvetProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType())) {
            state.replaceState (juce::ValueTree::fromXml (*xml));
            slots[0] = state.copyState(); slots[1] = state.copyState(); slot = 0;
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VelvetProcessor(); }
