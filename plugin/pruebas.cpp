// Pruebas del plugin. Con --ver abre la pantalla con una voz sintética sonando, para sacar capturas.
#include "Editor.h"
using namespace juce;
struct Voice { double sr = 48000, ph = 0; juce::int64 n = 0; Random r { 7 }; float hp = 0;
    float next(bool bass) { const double t = std::fmod((double) n++ / sr, 9.6); static const double s[] = { .1, 1.15, 1.9, 3.2, 3.85, 5.3, 5.95, 6.7, 7.35, 9.6 }; static const int m[] = { 57, 60, 64, 62, 60, 55, 57, 64, 62 }; int i = 0; while (i < 8 && t >= s[i + 1]) ++i; if (t < s[0]) return 0; const double u = t - s[i], len = s[i + 1] - s[i] - .06; if (u > len) return 0;
        const double f = 440 * std::exp2((m[i] - 69 - (bass ? 24 : 0)) / 12.) * (1 + .012 * jmin(1., u * 1.6) * std::sin(34 * u)); ph += 6.2831853 * f / sr; double x = 0; for (int h = 1; h < 26 && h * f < 9000; ++h) { const double q = h * f; x += (.05 + std::exp(-std::pow((q - 700) / 260, 2)) + .5 * std::exp(-std::pow((q - 1300) / 300, 2)) + .3 * std::exp(-std::pow((q - 2900) / 400, 2))) / std::pow(h, .4) * std::sin(h * ph); }
        const float w = r.nextFloat() * 2 - 1, nz = w - hp; hp = w; return (float) (x * .22 * jmin(1., u / .04) * jmin(1., (len - u) / .08)) + (u < .1 && i % 2 == 0 ? nz * .10f : 0.f); } };
struct Win : DocumentWindow { Win(Component* c) : DocumentWindow("Iman", Colours::black, 0) { setUsingNativeTitleBar(false); setTitleBarHeight(0); setContentOwned(c, true); setTopLeftPosition(0, 0); setVisible(true); } };
struct App : JUCEApplication, private Timer, private Thread {
    App() : Thread("audio") {}
    const String getApplicationName() override { return "ImanPruebas"; } const String getApplicationVersion() override { return "1"; }
    std::unique_ptr<ImanProcessor> p; std::unique_ptr<Win> w; int step = 0; bool bass = false, giro = false; int bad = 0;
    void ok(bool c, const char* s) { std::cout << (c ? "OK    " : "MAL   ") << s << std::endl; bad += !c; }
    static AudioBuffer<float> run(ImanProcessor& q, double secs, int blk, bool bass = false) { Voice v; const int n = (int) (secs * 48000); AudioBuffer<float> o(2, n); for (int i = 0; i < n; ++i) { const float x = v.next(bass); o.setSample(0, i, x); o.setSample(1, i, x * .8f); } MidiBuffer m; for (int i = 0; i < n; i += blk) { float* c[] = { o.getWritePointer(0, i), o.getWritePointer(1, i) }; AudioBuffer<float> b(c, 2, jmin(blk, n - i)); q.processBlock(b, m); } return o; }
    static float diff(const AudioBuffer<float>& a, const AudioBuffer<float>& b, int from = 0) { float d = 0; for (int c = 0; c < 2; ++c) for (int i = from; i < a.getNumSamples(); ++i) d = jmax(d, std::abs(a.getSample(c, i) - b.getSample(c, i))); return d; }
    static License::Reply good(int uses, const char* extra = "") { return { 200, "{\"success\":true,\"uses\":" + String(uses) + ",\"purchase\":{\"quantity\":1,\"refunded\":false,\"disputed\":false" + extra + "}}" }; }
    void licenseTests() {
        const TemporaryFile dir; const auto f = dir.getFile().getChildFile("licencia.txt"); using L = License; int calls = 0, counted = 0;
        auto attempt = [&](L& l, const String& key, std::function<L::Reply(bool)> r) { calls = counted = 0; l.ask = [&, r](const String&, bool c) { ++calls; counted += c; return r(c); }; l.activate(key); for (int i = 0; i < 500 && l.status == L::working; ++i) Thread::sleep(5); return l.status.load(); };
        { L l(f); ok(!l.active, "sin clave arranca sin activar");
          ok(attempt(l, "  ", [](bool) { return good(0); }) == L::empty && calls == 0, "clave vacía: no se conecta");
          ok(attempt(l, "A-B", [](bool) { return L::Reply {}; }) == L::offline, "sin internet: avisa");
          ok(attempt(l, "A-B", [](bool) { return L::Reply { 200, "<html>portal del wifi</html>" }; }) == L::offline, "respuesta que no es de Gumroad: avisa");
          ok(attempt(l, "A-B", [](bool) { return L::Reply { 404, "{\"success\":false,\"message\":\"That license does not exist for the provided product.\"}" }; }) == L::unknownKey, "clave inexistente");
          ok(attempt(l, "A-B", [](bool) { return L::Reply { 404, "{\"success\":false,\"message\":\"This license key has been disabled.\"}" }; }) == L::revoked, "clave desactivada");
          ok(attempt(l, "A-B", [](bool) { return good(0, ",\"refunded\":true"); }) == L::revoked && counted == 0, "compra devuelta: no activa ni gasta un equipo");
          ok(attempt(l, "A-B", [](bool) { return good(0, ",\"chargebacked\":true"); }) == L::revoked, "contracargo: no activa");
          ok(attempt(l, "A-B", [](bool) { return good(3); }) == L::noSeats && counted == 0, "cuarto equipo: no activa ni gasta");
          ok(!l.active && !f.existsAsFile(), "ningún error activa");
          ok(attempt(l, " a-b\n", [](bool c) { return good(c ? 3 : 2); }) == L::done && l.active && counted == 1, "tercer equipo: activa y cuenta uno"); }
        { L l(f); ok(l.active, "al volver a abrir sigue activado, sin conectarse"); }
        const auto t = f.loadFileAsString(); f.replaceWithText(t.replace("A-B", "A-C")); { L l(f); ok(!l.active, "un archivo cambiado o de otro equipo no activa"); }
        f.getParentDirectory().deleteRecursively();
        { L l(f); l.activate("00000000-00000000-00000000-00000000"); for (int i = 0; i < 3000 && l.status == L::working; ++i) Thread::sleep(10); ok(l.status == L::unknownKey, "Gumroad de verdad rechaza una clave inventada"); }
        f.getParentDirectory().deleteRecursively();
    }
    void tests() {
        licenseTests(); SharedResourcePointer<License> license; const bool was = license->active;
        auto mk = [] { auto q = std::make_unique<ImanProcessor>(); q->setPlayConfigDetails(2, 2, 48000, 512); q->prepareToPlay(48000, 512); return q; };
        AudioBuffer<float> dry(2, 96000); { Voice v; for (int i = 0; i < 96000; ++i) { const float x = v.next(false); dry.setSample(0, i, x); dry.setSample(1, i, x * .8f); } }
        license->active = false; { auto q = mk(); q->loadPreset(1); ok(diff(run(*q, 2, 512), dry) == 0, "sin activar, el audio pasa intacto"); license->active = true; ok(diff(run(*q, 2, 512), dry) > .02f, "al activar empieza a sonar sin reabrir"); }
        { auto q = mk(); ok(diff(run(*q, 2, 512), dry) < 1e-5f, "recién abierto no cambia el sonido"); ok(q->getLatencySamples() == 0, "sin latencia"); }
        { auto q = mk(); q->loadPreset(1); const auto a = run(*q, 2, 512); ok(diff(a, dry) > .02f, "el preset cambia el sonido"); auto z = mk(); z->loadPreset(1); ok(diff(a, run(*z, 2, 2000)) < 1e-6f, "acepta bloques más grandes que los avisados");
          MemoryBlock m; q->getStateInformation(m); auto r = mk(); r->setStateInformation(m.getData(), (int) m.getSize()); ok(diff(a, run(*r, 2, 512)) < 1e-6f, "guardar y abrir el proyecto suena igual"); r->setStateInformation("basura", 6); ok(r->get(1, pGain) == 5.f, "ignora un estado roto"); }
        { auto q = mk(); q->loadPreset(1); q->set("bypass", 1); q->prepareToPlay(48000, 512); ok(diff(run(*q, 2, 512), dry) == 0, "Original es el audio intacto"); }
        { auto q = mk(); q->loadPreset(1); q->swapAB(); ok(q->get(0, pOn) < .5f, "B arranca vacío"); q->swapAB(); ok(q->get(1, pGain) == 5.f, "A vuelve como estaba"); }
        { auto q = mk(); q->addBand(1, iman::Type::Bell, 1000, 4, 4); q->undo.beginNewTransaction(); const auto x = q->state.copyState(); q->undo.beginNewTransaction(); q->set(ImanProcessor::id(0, pGain), 9); const auto y = q->state.copyState(); q->undo.undo(); ok(std::abs(q->get(0, pGain) - 4) < .01f, "deshacer"); q->undo.redo(); ok(std::abs(q->get(0, pGain) - 9) < .01f, "rehacer"); }
        { auto q = mk(); int n = 0; while (q->addBand(1, iman::Type::Bell, 100, 1, 1) >= 0) ++n; ok(n == 16, "hasta 16 bandas"); }
        { auto t = std::make_unique<ImanProcessor>(); auto l = t->getBusesLayout(); l.inputBuses.getReference(0) = l.outputBuses.getReference(0) = AudioChannelSet::mono(); ok(t->setBusesLayout(l), "acepta mono"); t->prepareToPlay(44100, 64); t->loadPreset(1); AudioBuffer<float> b(t->getTotalNumInputChannels(), 64); b.clear(); MidiBuffer m; t->processBlock(b, m); ok(std::isfinite(b.getSample(0, 63)), "procesa mono"); }
        license->active = was;
    }
    void initialise(const String& a) override {
        if (!a.contains("--ver")) { tests(); std::cout << (bad ? "HAY FALLAS" : "TODO OK") << std::endl; setApplicationReturnValue(bad); quit(); return; }
        p = std::make_unique<ImanProcessor>(); p->license->active = !a.contains("clave"); if (a.contains("clave-bien")) p->license->ask = [](const String&, bool c) { Thread::sleep(700); return good(c); }; p->setPlayConfigDetails(2, 2, 48000, 512); p->prepareToPlay(48000, 512); const int k = a.fromFirstOccurrenceOf("preset=", false, false).getIntValue(); bass = k == 4; p->loadPreset(k);
        if (a.contains("chica")) { p->uiW = 980; p->uiH = 600; } auto* e = static_cast<ImanEditor*>(p->createEditor()); w = std::make_unique<Win>(e); if (k > 0) e->select(jmin(1, (int) presets()[(size_t) k].bands.size() - 1)); if (a.contains("gira")) { giro = true; }  if (a.contains("melodia")) e->showMelody(true); startThread(); startTimer(a.contains("largo") ? 12000 : a.contains("clave") ? 60000 : 6500);
    }
    void run() override { Voice v; AudioBuffer<float> b(2, 512); MidiBuffer m; double t = Time::getMillisecondCounterHiRes(); while (!threadShouldExit()) { for (int i = 0; i < 512; ++i) { const float x = v.next(bass); b.setSample(0, i, x); b.setSample(1, i, x); } p->processBlock(b, m); t += 512 / 48.; const double d = t - Time::getMillisecondCounterHiRes(); if (d > 0) wait((int) d); } }
    void timerCallback() override { stopTimer(); if (giro) { giro = false; p->set("fuerza", 1.7f); p->set("firmeza", .1f); p->set(ImanProcessor::id(1, pGain), 14); startTimer(130); return; } std::cout << "gl " << static_cast<ImanEditor*>(w->getContentComponent())->metal.ready.load() << std::endl; ChildProcess c; const auto f = JUCEApplication::getCommandLineParameters().fromFirstOccurrenceOf("salida=", false, false).upToFirstOccurrenceOf(" ", false, false); c.start("import -window root " + f); c.waitForProcessToFinish(8000); quit(); }
    void shutdown() override { stopThread(2000); w.reset(); p.reset(); }
};
START_JUCE_APPLICATION(App)
