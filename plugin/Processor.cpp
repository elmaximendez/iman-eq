#include "Processor.h"
#include "Editor.h"
using namespace juce;

const StringArray& anchorNames() {
    static const StringArray a = [] { StringArray s { "Frecuencia fija", "La nota" }; for (int i = 2; i <= 12; ++i) s.add(tx("Armónico ") + String(i)); s.addArray({ tx("Armónicos pares"), tx("Armónicos impares"), "Del 5 para arriba", "Las eses" }); return s; }();
    return a;
}
const StringArray& typeNames() { static const StringArray a { "Campana", "Shelf grave", "Shelf agudo", "Corte grave", "Corte agudo", "Notch", tx("Inclinación") }; return a; }
const StringArray& channelNames() { static const StringArray a { tx("Estéreo"), "Centro", "Costados" }; return a; }
String fmtHz(double f) { return f < 1000 ? String(roundToInt(f)) + " Hz" : String(f / 1000, f < 10000 ? 2 : 1).replaceCharacter('.', ',') + " kHz"; }
String fmtDb(double v) { if (std::abs(v) < .05) return "0 dB"; return (v > 0 ? "+" : tx("−")) + String(std::abs(v), 1).replaceCharacter('.', ',') + " dB"; }

const std::vector<Preset>& presets() {
    using T = iman::Type; constexpr int eses = 16, pares = 13;
    static const std::vector<Preset> p {
        { "Vacío", 0, .5f, {} },
        { "Voz pareja", 0, .5f, { { T::LowCut, 0, 80, 0, .71f }, { T::Bell, 1, 0, 5, 4 }, { T::Bell, 3, 0, -6, 5 }, { T::Bell, eses, 0, -7, 1.6f }, { T::HighShelf, 0, 9000, 3, .71f } } },
        { "Voz con cuerpo", 0, .7f, { { T::LowCut, 0, 70, 0, .71f }, { T::Bell, 1, 0, 7, 3 }, { T::Bell, 2, 0, 4, 4 }, { T::Bell, 0, 400, -3, 1 } } },
        { "Voz hueca", 0, .2f, { { T::Bell, pares, 0, -16, 9 } } },
        { "808 parejo", 1, .8f, { { T::Bell, 1, 0, 4, 3, -6, -25 }, { T::Bell, 2, 0, 5, 4 }, { T::Bell, 0, 300, -3, 1 } } },
    };
    return p;
}

String ImanProcessor::id(int b, BandParam p) {
    static const char* n[] = { "on", "tipo", "ancla", "canal", "frec", "gan", "q", "din", "umbral", "ataque", "release", "apagada" };
    return "b" + String(b + 1) + "_" + n[p];
}

static AudioProcessorValueTreeState::ParameterLayout layout() {
    AudioProcessorValueTreeState::ParameterLayout l;
    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return String(roundToInt(v * 100)) + " %"; });
    auto db = AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return fmtDb(v); });
    auto log = [](float a, float b) { return NormalisableRange<float>(a, b, [](float lo, float hi, float x) { return lo * std::pow(hi / lo, x); }, [](float lo, float hi, float v) { return std::log(v / lo) / std::log(hi / lo); }); };
    auto ms = AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return String(v, v < 10 ? 1 : 0).replaceCharacter('.', ',') + " ms"; });
    auto f = [&](const String& id, const String& n, NormalisableRange<float> r, float d, const AudioParameterFloatAttributes& a) { l.add(std::make_unique<AudioParameterFloat>(ParameterID { id, 1 }, n, r, d, a)); };
    auto c = [&](const String& id, const String& n, const StringArray& s, int d) { l.add(std::make_unique<AudioParameterChoice>(ParameterID { id, 1 }, n, s, d)); };
    auto b = [&](const String& id, const String& n) { l.add(std::make_unique<AudioParameterBool>(ParameterID { id, 1 }, n, false)); };
    f("firmeza", "Firmeza", { 0, 1 }, .5f, pct); f("fuerza", "Fuerza", { 0, 2 }, 1, pct); f("salida", "Salida", { -24, 24 }, 0, db);
    c("modo", tx("Qué sigue"), { "Voz", "Bajo y 808", "Instrumento" }, 0); b("igualar", "Igualar volumen"); b("sidechain", "Seguir el sidechain"); b("bypass", "Bypass");
    for (int i = 0; i < kBands; ++i) {
        const String n = "Banda " + String(i + 1) + " "; auto I = [i](BandParam p) { return ImanProcessor::id(i, p); };
        b(I(pOn), n + "en uso"); c(I(pType), n + "tipo", typeNames(), 0); c(I(pAnchor), n + "se imanta a", anchorNames(), 0); c(I(pChannel), n + "canal", channelNames(), 0);
        f(I(pFreq), n + "frecuencia", log(20, 20000), 1000, AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return fmtHz(v); }).withValueFromStringFunction([](const String& s) { const float v = s.replaceCharacter(',', '.').getFloatValue(); return s.containsIgnoreCase("k") ? v * 1000 : v; }));
        f(I(pGain), n + "ganancia", { -24, 24 }, 0, db);
        f(I(pQ), n + "ancho", log(.3f, 20), 1, AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return "Q " + String(v, v < 10 ? 2 : 1).replaceCharacter('.', ','); }).withValueFromStringFunction([](const String& s) { return s.retainCharacters("0123456789.,").replaceCharacter(',', '.').getFloatValue(); }));
        f(I(pDyn), n + tx("dinámica"), { -18, 18 }, 0, db); f(I(pThr), n + "umbral", { -80, 0 }, -30, db);
        f(I(pAtt), n + "ataque", log(.5f, 200), 5, ms); f(I(pRel), n + "release", log(5, 2000), 120, ms); b(I(pMute), n + "apagada");
    }
    return l;
}

ImanProcessor::ImanProcessor()
    : AudioProcessor(BusesProperties().withInput("Entrada", AudioChannelSet::stereo()).withOutput("Salida", AudioChannelSet::stereo()).withInput("Sidechain", AudioChannelSet::stereo(), false)),
      state(*this, &undo, "Iman", layout()) {
    for (int b = 0; b < kBands; ++b) for (int p = 0; p < numBandParams; ++p) bandValues[(size_t) b][(size_t) p] = state.getRawParameterValue(id(b, (BandParam) p));
    firm = state.getRawParameterValue("firmeza"); force = state.getRawParameterValue("fuerza"); outDb = state.getRawParameterValue("salida"); mode = state.getRawParameterValue("modo");
    match = state.getRawParameterValue("igualar"); side = state.getRawParameterValue("sidechain"); bypass = state.getRawParameterValue("bypass");
    other = state.copyState();
}

bool ImanProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    const auto m = l.getMainOutputChannelSet(), s = l.getChannelSet(true, 1);
    return (m == AudioChannelSet::mono() || m == AudioChannelSet::stereo()) && l.getMainInputChannelSet() == m && (s.isDisabled() || s == AudioChannelSet::mono() || s == AudioChannelSet::stereo());
}

void ImanProcessor::prepareToPlay(double sr, int n) {
    engine.setParams(readParams()); engine.prepare(sr); dry.setSize(2, n); key.assign((size_t) n, 0);
    wet.reset(sr, .015); wet.setCurrentAndTargetValue(bypass->load() > .5f ? 0.f : 1.f);
}

iman::Params ImanProcessor::readParams() const {
    iman::Params p; p.firmness = firm->load(); p.force = force->load(); p.outputDb = outDb->load(); p.mode = (iman::Mode) (int) mode->load(); p.matchLoudness = match->load() > .5f;
    for (int i = 0; i < kBands; ++i) {
        auto& b = p.bands[(size_t) i]; b.on = get(i, pOn) > .5f && get(i, pMute) < .5f; b.type = (iman::Type) (int) get(i, pType); b.channel = (iman::Channel) (int) get(i, pChannel);
        const int a = (int) get(i, pAnchor); using A = iman::Anchor; b.anchor = a == 0 ? A::Fixed : a <= 12 ? A::Harmonic : a == 13 ? A::Even : a == 14 ? A::Odd : a == 15 ? A::Upper : A::Sibilance; b.harmonic = jlimit(1, 12, a);
        b.freq = get(i, pFreq); b.gain = get(i, pGain); b.q = get(i, pQ); b.dynRange = get(i, pDyn); if (std::abs(b.dynRange) < .05f) b.dynRange = 0; b.threshold = get(i, pThr); b.attackMs = get(i, pAtt); b.releaseMs = get(i, pRel);
    }
    const int s = solo.load(); if (s >= 0 && p.bands[(size_t) s].on) p.solo = s;
    return p;
}

void ImanProcessor::processBlock(AudioBuffer<float>& buf, MidiBuffer&) {
    ScopedNoDenormals nd;
    const int ch = jmin(2, getMainBusNumOutputChannels()), total = buf.getNumSamples(), cap = dry.getNumSamples();
    if (ch == 0 || cap == 0) return;
    engine.setParams(readParams()); wet.setTargetValue(bypass->load() > .5f ? 0.f : 1.f);
    const auto* sc = getBus(true, 1); const int scCh = sc != nullptr && sc->isEnabled() && side->load() > .5f ? sc->getNumberOfChannels() : 0;
    for (int at = 0; at < total; at += cap) { // por si el host manda más de lo que avisó
        const int n = jmin(cap, total - at); float* L = buf.getWritePointer(0, at); float* R = ch > 1 ? buf.getWritePointer(1, at) : nullptr;
        for (int c = 0; c < ch; ++c) dry.copyFrom(c, 0, buf, c, at, n);
        if (scCh > 0) { const int o = getChannelIndexInProcessBlockBuffer(true, 1, 0); for (int i = 0; i < n; ++i) { float v = 0; for (int c = 0; c < scCh; ++c) v += buf.getSample(o + c, at + i); key[(size_t) i] = v / (float) scCh; } }
        int a, na, b, nb; fifo.prepareToWrite(n, a, na, b, nb); // si nadie lee, se descarta
        for (int i = 0; i < na + nb; ++i) scope[(size_t) (i < na ? a + i : b + i - na)] = R ? .5f * (L[i] + R[i]) : L[i];
        fifo.finishedWrite(na + nb);
        engine.process(L, R, n, scCh > 0 ? key.data() : nullptr);
        if (wet.isSmoothing() || wet.getTargetValue() < .5f) for (int i = 0; i < n; ++i) { const float w = wet.getNextValue(); for (int c = 0; c < ch; ++c) { auto* d = buf.getWritePointer(c, at); d[i] = dry.getSample(c, i) + (d[i] - dry.getSample(c, i)) * w; } }
    }
    live.f0 = engine.pitch().hz(firm->load()); live.voiced = engine.pitch().voiced(); live.sibHz = (float) engine.sibilance().hz(); live.sibAmount = (float) engine.sibilance().amount();
    for (int i = 0; i < kBands; ++i) live.dyn[(size_t) i] = engine.bandDyn(i);
    ++live.blocks;
}

void ImanProcessor::set(const String& pid, float v) { if (auto* p = state.getParameter(pid)) { p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(v)); p->endChangeGesture(); } }

int ImanProcessor::addBand(int anchor, iman::Type t, float f, float g, float q) {
    for (int b = 0; b < kBands; ++b) if (get(b, pOn) < .5f) {
        const float v[] = { 1, (float) t, (float) anchor, 0, f, g, q, 0, -30, 5, 120, 0 };
        for (int p = numBandParams; --p >= 0;) set(id(b, (BandParam) p), v[p]);
        return b;
    }
    return -1;
}
void ImanProcessor::loadPreset(int i) {
    undo.beginNewTransaction(); solo = -1; const auto& p = presets()[(size_t) i];
    for (int b = 0; b < kBands; ++b) set(id(b, pOn), 0);
    set("modo", (float) p.mode); set("firmeza", p.firm); set("fuerza", 1);
    for (auto& b : p.bands) { const int n = addBand(b.anchor, b.type, b.freq > 0 ? b.freq : 1000, b.gain, b.q); set(id(n, pDyn), b.dyn); set(id(n, pThr), b.thr); }
}
void ImanProcessor::swapAB() { auto now = state.copyState(); state.replaceState(other.createCopy()); other = now; slotB = !slotB; undo.clearUndoHistory(); }

void ImanProcessor::getStateInformation(MemoryBlock& m) {
    ValueTree t("ImanEstado"); t.setProperty("b", slotB, nullptr); t.setProperty("w", uiW, nullptr); t.setProperty("h", uiH, nullptr); t.appendChild(state.copyState(), nullptr); t.appendChild(other.createCopy(), nullptr);
    MemoryOutputStream o(m, false); t.writeToStream(o);
}
void ImanProcessor::setStateInformation(const void* d, int n) {
    const auto t = ValueTree::readFromData(d, (size_t) n); if (!t.hasType("ImanEstado") || t.getNumChildren() < 2) return;
    slotB = t["b"]; uiW = t.getProperty("w", 1120); uiH = t.getProperty("h", 720); other = t.getChild(1).createCopy(); state.replaceState(t.getChild(0).createCopy()); undo.clearUndoHistory();
}
AudioProcessorEditor* ImanProcessor::createEditor() { return new ImanEditor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ImanProcessor(); }
