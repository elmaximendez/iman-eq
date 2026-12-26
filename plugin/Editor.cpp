#include "Editor.h"
#include "BinaryData.h"
using namespace juce;

static const Colour ink(0xff17100f), cream(0xfff6e9e2), red(0xffe5402a), dim(0xffb9a39b), line(0xff5b4640);

//==============================================================================
Look::Look() {
    title = Typeface::createSystemTypefaceFor(datos::ArchivoTitulo_ttf, datos::ArchivoTitulo_ttfSize);
    text = Typeface::createSystemTypefaceFor(datos::ArchivoTexto_ttf, datos::ArchivoTexto_ttfSize);
    setColour(ComboBox::textColourId, cream); setColour(TextEditor::backgroundColourId, cream); setColour(TextEditor::textColourId, ink);
    setColour(TextEditor::highlightColourId, red.withAlpha(.4f)); setColour(TextEditor::highlightedTextColourId, ink); setColour(TextEditor::outlineColourId, Colours::transparentBlack); setColour(TextEditor::focusedOutlineColourId, Colours::transparentBlack);
    setColour(CaretComponent::caretColourId, ink); setColour(PopupMenu::textColourId, cream);
}
static bool onRed(const Component& c) { return c.getProperties()["rojo"]; }
void Look::drawComboBox(Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& c) {
    const auto over = c.isMouseOver(true) ? .1f : 0.f; const auto t = onRed(c) ? ink : cream;
    g.setColour(onRed(c) ? ink.withAlpha(.12f + over) : cream.withAlpha(.09f + over * .6f)); g.fillRoundedRectangle(0, 0, (float) w, (float) h, 7);
    Path p; const float x = (float) w - 16, y = (float) h * .5f; p.startNewSubPath(x - 4, y - 2); p.lineTo(x, y + 2.5f); p.lineTo(x + 4, y - 2);
    g.setColour(t.withAlpha(c.isEnabled() ? 1.f : .35f)); g.strokePath(p, PathStrokeType(1.8f));
    if (c.hasKeyboardFocus(true)) { g.setColour(t); g.drawRoundedRectangle(1, 1, (float) w - 2, (float) h - 2, 6, 1.5f); }
}
void Look::drawComboBoxTextWhenNothingSelected(Graphics& g, ComboBox& c, Label& l) { g.setColour(onRed(c) ? ink : cream); g.setFont(body(15)); g.drawText(c.getTextWhenNothingSelected(), l.getBounds().reduced(5, 0), Justification::centredLeft); }
void Look::positionComboBoxText(ComboBox& c, Label& l) { l.setBounds(6, 0, c.getWidth() - 28, c.getHeight()); l.setFont(getComboBoxFont(c)); l.setColour(Label::textColourId, onRed(c) ? ink : cream); }
void Look::drawPopupMenuBackground(Graphics& g, int w, int h) { g.fillAll(Colour(0xff241a18)); g.setColour(line); g.drawRect(0, 0, w, h); }
void Look::drawPopupMenuItem(Graphics& g, const Rectangle<int>& r, bool sep, bool active, bool hi, bool ticked, bool, const String& t, const String&, const Drawable*, const Colour*) {
    if (sep) { g.setColour(line); g.fillRect(r.withSizeKeepingCentre(r.getWidth() - 16, 1)); return; }
    if (hi && active) { g.setColour(red); g.fillRect(r); }
    if (ticked) { g.setColour(hi ? ink : red); g.fillEllipse((float) r.getX() + 9, (float) r.getCentreY() - 3, 6, 6); }
    g.setColour(hi ? ink : cream); g.setFont(body(16)); g.drawFittedText(t, r.withTrimmedLeft(24).withTrimmedRight(8), Justification::centredLeft, 1);
}
void Look::drawButtonBackground(Graphics& g, Button& b, const Colour&, bool over, bool down) {
    const auto r = b.getLocalBounds().toFloat(); const float a = (over ? .1f : 0.f) + (down ? .08f : 0.f);
    if (b.getToggleState()) g.setColour(onRed(b) ? ink : cream); else g.setColour(onRed(b) ? ink.withAlpha(.12f + a) : cream.withAlpha(.09f + a * .6f));
    g.fillRoundedRectangle(r, 7);
    if (b.hasKeyboardFocus(false)) { g.setColour(onRed(b) ? ink : cream); g.drawRoundedRectangle(r.reduced(1), 6, 1.5f); }
}
void Look::drawButtonText(Graphics& g, TextButton& b, bool, bool) {
    const auto on = b.getToggleState(); g.setColour((onRed(b) == on ? cream : ink).withAlpha(b.isEnabled() ? 1.f : .35f));
    if (!onRed(b)) g.setColour((on ? ink : cream).withAlpha(b.isEnabled() ? 1.f : .35f));
    g.setFont(body(15)); g.drawFittedText(b.getButtonText(), b.getLocalBounds().reduced(4, 0), Justification::centred, 1);
}
void Look::drawTooltip(Graphics& g, const String& t, int w, int h) { g.fillAll(cream); g.setColour(ink); g.setFont(body(14)); g.drawFittedText(t, 6, 0, w - 12, h, Justification::centred, 4, 1.f); }

//==============================================================================
// Esfera de vidrio con metal líquido: el nivel es el valor. Refleja las mismas luces que el metal grande.
static float ss(float a, float b, float x) { const float t = jlimit(0.f, 1.f, (x - a) / (b - a)); return t * t * (3 - 2 * t); }
struct Rgb { float r, g, b; void add(float R, float G, float B, float k) { r += R * k; g += G * k; b += B * k; } void mix(const Rgb& o, float a) { r += (o.r - r) * a; g += (o.g - g) * a; b += (o.b - b) * a; } };
static void renderOrb(Image& im, int n, float v, float tilt, float swirl) {
    if (im.getWidth() != n) im = Image(Image::ARGB, n, n, true);
    Image::BitmapData d(im, Image::BitmapData::writeOnly); const float c = (float) n * .5f;
    const bool any = v > .001f; const float lv = .82f - 1.64f * v, hw = std::sqrt(jmax(.0004f, 1 - lv * lv)), sq = .20f * hw, open = 1 - ss(.94f, 1.f, v); // la superficie se ve apenas desde arriba
    for (int py = 0; py < n; ++py) for (int px = 0; px < n; ++px) {
        const float x = ((float) px + .5f - c) / c, y = ((float) py + .5f - c) / c, r2 = x * x + y * y; if (r2 >= 1) { d.setPixelColour(px, py, Colours::transparentBlack); continue; }
        const float r = std::sqrt(r2), z = std::sqrt(1 - r2), up = jmax(0.f, -y), dn = jmax(0.f, y), rim = std::pow(1 - z, 2.6f);
        Rgb k { .05f, .036f, .036f }; k.add(.75f, .62f, .58f, rim * (.3f + .7f * up)); k.add(.9f, .22f, .12f, rim * dn * .6f); // vidrio
        if (any) {
            const float yy = y - lv - tilt * x, e = (x / hw) * (x / hw), arc = std::sqrt(jmax(0.f, 1 - e)), disc = arc * sq, front = yy - disc, a = jlimit(0.f, 1.f, front * c + .5f), top = jlimit(0.f, 1.f, (disc - std::abs(yy)) * c + .5f) * (e < 1 ? 1.f : 0.f);
            const float u = x * .878f + y * .479f, w = -x * .479f + y * .878f, s = std::sin(2.1f * w + 1.15f * std::sin(1.9f * u + swirl + v * 5) + .9f * z + swirl * .7f + v * 3);
            const float lum = .10f + .86f * ss(.05f, .75f, s) + .28f * ss(.45f, .95f, -s), vein = .85f * (1 - ss(-.12f, .12f, std::abs(s + .18f) - .10f)); // cromo y veta roja
            Rgb m { lum, lum * .94f, lum * .91f }; m.mix({ .86f, .20f, .11f }, vein); const float f = 1 - .62f * std::pow(r, 5.f); m.r *= f; m.g *= f; m.b *= f; m.add(1, .9f, .86f, ss(.88f, .97f, r) * dn * .5f); k.mix(m, a);
            const float t = jlimit(.12f, 1.f, .52f - .40f * x / hw + .25f * yy / sq); k.mix({ t, t * .95f, t * .93f }, top * open); k.add(1, .96f, .94f, std::exp(-front * front * 256) * .55f * jmin(1.f, arc * 2.5f) * open);
        }
        k.add(1, 1, 1, ss(.78f, .85f, r) * (1 - ss(.90f, .95f, r)) * ss(.45f, .95f, -y * .85f - x * .5f) * .8f);
        d.setPixelColour(px, py, Colour::fromFloatRGBA(jmin(1.f, k.r), jmin(1.f, k.g), jmin(1.f, k.b), jlimit(0.f, 1.f, (1 - r) * c)));
    }
}
Knob::Knob(const String& name, const Look& l) : Slider(RotaryHorizontalVerticalDrag, NoTextBox), look(l) {
    setName(name); setTitle(name); setRotaryParameters(MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true); setMouseDragSensitivity(220); setWantsKeyboardFocus(true);
}
void Knob::paint(Graphics& g) {
    const float al = isEnabled() ? 1.f : .28f; auto r = getLocalBounds(); g.setFont(look.body(14)); g.setColour(dim.withMultipliedAlpha(al)); g.drawText(getName(), r.removeFromTop(18), Justification::centred);
    g.setColour(cream.withMultipliedAlpha(al)); if (box == nullptr) g.drawText(isEnabled() ? getTextFromValue(getValue()) : tx("–"), valueArea(), Justification::centred); r.removeFromBottom(18);
    const float s = (float) jmin(r.getWidth(), r.getHeight()) - 4; const auto k = r.toFloat().withSizeKeepingCentre(s, s); const auto c = k.getCentre();
    const float a0 = MathConstants<float>::pi * 1.25f, a1 = MathConstants<float>::pi * 2.75f, a = a0 + (float) valueToProportionOfLength(getValue()) * (a1 - a0), rad = s * .5f - 5;
    // el líquido se mueve con el giro y se calma solo
    const double t = Time::getMillisecondCounterHiRes(); const float dt = jlimit(.001f, .05f, (float) (t - last) * .001f), target = isEnabled() ? (float) valueToProportionOfLength(getValue()) : 0.f; last = t;
    if (shown < 0) shown = target; const float before = shown; shown += (target - shown) * (1 - std::exp(-dt * 16)); if (std::abs(target - shown) < .0005f) shown = target;
    speed += ((shown - before) * 26 - tilt * 190 * dt) - speed * 5.5f * dt; tilt = jlimit(-.45f, .45f, tilt + speed * dt * 6); if (std::abs(tilt) + std::abs(speed) < .002f) tilt = speed = 0;
    // órbita: fina, con el tramo recorrido encendido y una perla de metal en la posición
    const bool hot = isEnabled() && (isMouseOverOrDragging() || hasKeyboardFocus(true)); Path tr; tr.addCentredArc(c.x, c.y, rad, rad, 0, a0, a1, true); g.setColour(cream.withAlpha((hot ? .34f : .16f) * al)); g.strokePath(tr, PathStrokeType(1.2f));
    if (isEnabled()) { const float from = bipolar ? (a0 + a1) * .5f : a0; Path v; v.addCentredArc(c.x, c.y, rad, rad, 0, from, a, true); g.setColour(red.withAlpha(.22f)); g.strokePath(v, PathStrokeType(6, PathStrokeType::curved, PathStrokeType::rounded)); g.setColour(Colour(0xffff6a4d)); g.strokePath(v, PathStrokeType(1.8f, PathStrokeType::curved, PathStrokeType::rounded)); }
    const auto orb = k.reduced(s * .125f); const int px = jmax(8, roundToInt(orb.getWidth() * 2)); if (px != chrome.getWidth() || std::abs(drawn - shown) > .0008f || std::abs(drawnTilt - tilt) > .002f) { renderOrb(chrome, px, shown, tilt, tilt * 3); drawn = shown; drawnTilt = tilt; }
    g.setOpacity(al); g.setImageResamplingQuality(Graphics::highResamplingQuality); g.drawImage(chrome, orb);
    if (isEnabled()) { const auto b = c.getPointOnCircumference(rad, a); const float q = hot ? 5.2f : 4.4f; g.setColour(red.withAlpha(.35f)); g.fillEllipse(Rectangle<float>(q * 3.4f, q * 3.4f).withCentre(b)); g.setGradientFill(ColourGradient(Colours::white, b.x - q * .5f, b.y - q * .7f, Colour(0xff8d7a74), b.x + q * .6f, b.y + q, false)); g.fillEllipse(Rectangle<float>(q * 2, q * 2).withCentre(b)); }
}
void Knob::mouseDown(const MouseEvent& e) {
    if (!valueArea().contains(e.getPosition()) || !isEnabled()) { Slider::mouseDown(e); return; }
    box = std::make_unique<TextEditor>(); addAndMakeVisible(*box); box->setBounds(valueArea()); box->setJustification(Justification::centred); box->setFont(look.body(14)); box->setIndents(2, 0);
    box->setText(getTextFromValue(getValue()).retainCharacters("0123456789,.-" + tx("−") + "k"), false); box->selectAll(); box->grabKeyboardFocus(); repaint();
    auto close = [this](bool ok) { if (box == nullptr) return; auto b = std::move(box); if (ok) setValue(getValueFromText(b->getText().replace(tx("−"), "-").replaceCharacter(',', '.')), sendNotificationSync); repaint(); MessageManager::callAsync([k = std::shared_ptr<TextEditor>(std::move(b))] {}); };
    box->onReturnKey = [close] { close(true); }; box->onEscapeKey = [close] { close(false); }; box->onFocusLost = [close] { close(true); };
}

//==============================================================================
static String noteOf(double f) {
    static const char* n[] = { "DO", "DO#", "RE", "RE#", "MI", "FA", "FA#", "SOL", "SOL#", "LA", "LA#", "SI" };
    const int m = roundToInt(69 + 12 * std::log2(f / 440)); return String(n[((m % 12) + 12) % 12]) + " " + String((int) std::floor(m / 12.) - 1);
}
static bool flatType(iman::Type t) { return t == iman::Type::LowCut || t == iman::Type::HighCut || t == iman::Type::Notch; }

ImanEditor::ImanEditor(ImanProcessor& p) : AudioProcessorEditor(p), proc(p),
    freq("Frec.", look), gain("Ganancia", look), q("Ancho", look), dyn(tx("Dinámica"), look), thr("Umbral", look), att("Ataque", look), rel("Release", look), firm("Firmeza", look), force("Fuerza", look), out("Salida", look),
    vblank(this, [this] { tick(); }) {
    setLookAndFeel(&look); setOpaque(true); t0 = Time::getMillisecondCounterHiRes();
    addAndMakeVisible(stage);
    for (auto* k : { &gain, &dyn, &out }) k->bipolar = true;
    for (Component* c : std::initializer_list<Component*> { &preset, &ab, &undoB, &redoB, &viewC, &viewM, &original }) { c->getProperties().set("rojo", true); if (auto* x = dynamic_cast<ComboBox*>(c)) x->setColour(ComboBox::textColourId, ink); stage.addAndMakeVisible(c); }
    for (Component* c : std::initializer_list<Component*> { &anchor, &type, &channel, &soloB, &muteB, &del, &freq, &gain, &q, &dyn, &thr, &att, &rel, &mode, &side, &match, &firm, &force, &out }) stage.addAndMakeVisible(c);

    for (int i = 0; i < (int) presets().size(); ++i) preset.addItem(tx(presets()[(size_t) i].name), i + 1);
    preset.setTextWhenNothingSelected("Presets"); preset.onChange = [this] { const int i = preset.getSelectedId(); if (i > 0) { proc.loadPreset(i - 1); select(i == 1 ? -1 : jmin(1, (int) presets()[(size_t) i - 1].bands.size() - 1)); } };
    anchor.addItemList(anchorNames(), 1); type.addItemList(typeNames(), 1); channel.addItemList(channelNames(), 1); mode.addItemList({ "Voz", "Bajo y 808", "Instrumento" }, 1);
    anchor.setTooltip("A qué se imanta la banda"); anchor.setTooltip(tx("A qué se imanta la banda")); type.setTooltip("Tipo de filtro"); channel.setTooltip(tx("Estéreo, centro o costados")); mode.setTooltip(tx("Qué tipo de sonido tiene que seguir"));
    side.setTooltip(tx("Seguir la nota de la entrada sidechain")); match.setTooltip(tx("Igualar volumen: corrige despacio la salida para que suene tan fuerte como la entrada. Para comparar; apagalo antes de exportar.")); firm.setTooltip(tx("0 %: sigue hasta el vibrato. 100 %: se mueve solo cuando cambia la nota")); force.setTooltip("Multiplica la ganancia de todas las bandas"); original.setTooltip("Escuchar sin el ecualizador");
    ab.onClick = [this] { proc.swapAB(); select(-1); }; undoB.onClick = [this] { proc.undo.undo(); }; redoB.onClick = [this] { proc.undo.redo(); };
    viewC.onClick = [this] { showMelody(false); }; viewM.onClick = [this] { showMelody(true); }; viewC.setToggleState(true, dontSendNotification);
    soloB.onClick = [this] { proc.solo = proc.solo == selected ? -1 : selected; }; del.onClick = [this] { if (selected >= 0) { proc.undo.beginNewTransaction(); proc.set(ImanProcessor::id(selected, pOn), 0); select(-1); } };
    for (auto* b : { &muteB, &match, &side, &original }) b->setClickingTogglesState(true);
    auto& s = proc.state; mainS.push_back(std::make_unique<SA>(s, "firmeza", firm)); mainS.push_back(std::make_unique<SA>(s, "fuerza", force)); mainS.push_back(std::make_unique<SA>(s, "salida", out));
    mainC.push_back(std::make_unique<CA>(s, "modo", mode)); mainB.push_back(std::make_unique<BA>(s, "igualar", match)); mainB.push_back(std::make_unique<BA>(s, "sidechain", side)); mainB.push_back(std::make_unique<BA>(s, "bypass", original));

    ring.assign(kFft, 0); work.assign(kFft * 2, 0); window.resize(kFft); for (int i = 0; i < kFft; ++i) window[(size_t) i] = .5f - .5f * std::cos(MathConstants<float>::twoPi * (float) i / kFft); dbs.assign(kFft / 2, -100);
    history = Image(Image::ARGB, kCols, kRows, true); histF0.assign(kCols, 0); histSib.assign(kCols, 0);
    { int a, na, b, nb; proc.fifo.prepareToRead(proc.fifo.getNumReady(), a, na, b, nb); proc.fifo.finishedRead(na + nb); }
    int first = -1; for (int b = kBands; --b >= 0;) if (proc.get(b, pOn) > .5f) first = b; select(first);

    const int w0 = proc.uiW, h0 = proc.uiH;
    metal.context.setOpenGLVersionRequired(OpenGLContext::openGL3_2); metal.context.setRenderer(&metal); metal.context.setContinuousRepainting(false); metal.context.attachTo(stage);
    setResizable(true, true); setResizeLimits(980, 600, 2000, 1300); setSize(w0, h0);
}
ImanEditor::~ImanEditor() { proc.solo = -1; metal.context.detach(); bandS.clear(); bandC.clear(); bandB.clear(); mainS.clear(); mainC.clear(); mainB.clear(); setLookAndFeel(nullptr); }

void ImanEditor::showMelody(bool m) { melody = m; viewC.setToggleState(!m, dontSendNotification); viewM.setToggleState(m, dontSendNotification); }

void ImanEditor::select(int b) {
    bandS.clear(); bandC.clear(); bandB.clear(); if (proc.solo >= 0) proc.solo = b; selected = b; lastType = -1;
    if (b >= 0) {
        auto& s = proc.state; auto id = [b](BandParam p) { return ImanProcessor::id(b, p); };
        bandC.push_back(std::make_unique<CA>(s, id(pAnchor), anchor)); bandC.push_back(std::make_unique<CA>(s, id(pType), type)); bandC.push_back(std::make_unique<CA>(s, id(pChannel), channel)); bandB.push_back(std::make_unique<BA>(s, id(pMute), muteB));
        for (auto [k, p] : std::initializer_list<std::pair<Knob*, BandParam>> { { &freq, pFreq }, { &gain, pGain }, { &q, pQ }, { &dyn, pDyn }, { &thr, pThr }, { &att, pAtt }, { &rel, pRel } }) {
            bandS.push_back(std::make_unique<SA>(s, id(p), *k)); if (auto* a = s.getParameter(id(p))) k->setDoubleClickReturnValue(true, a->convertFrom0to1(a->getDefaultValue()));
        }
    }
    updateBandUI();
}
void ImanEditor::updateBandUI() {
    const bool has = selected >= 0; for (Component* c : std::initializer_list<Component*> { &anchor, &type, &channel, &soloB, &muteB, &del, &freq, &gain, &q, &dyn, &thr, &att, &rel }) c->setVisible(has);
    if (!has) return;
    const auto t = (iman::Type) lastType; const bool flat = flatType(t), d = lastDyn != 0 && !flat;
    freq.setEnabled(lastAnchor == 0); gain.setEnabled(!flat); dyn.setEnabled(!flat); q.setEnabled(t == iman::Type::Bell || flat); for (auto* k : { &thr, &att, &rel }) k->setEnabled(d);
    for (auto* k : { &freq, &gain, &q, &dyn, &thr, &att, &rel }) k->repaint();
}
void ImanEditor::resized() {
    stage.setBounds(getLocalBounds()); proc.uiW = getWidth(); proc.uiH = getHeight(); metal.width = getWidth(); metal.height = getHeight();
    auto h = Rectangle<int>(20, 13, getWidth() - 40, 32); h.removeFromLeft(122);
    auto put = [&](Component& c, int w) { c.setBounds(h.removeFromLeft(w)); h.removeFromLeft(6); }; put(preset, 158); put(ab, 36); put(undoB, 84); put(redoB, 84);
    auto putR = [&](Component& c, int w) { c.setBounds(h.removeFromRight(w)); h.removeFromRight(6); }; putR(original, 82); h.removeFromRight(10); putR(viewM, 84); putR(viewC, 72);
    auto p = Rectangle<int>(20, (int) panelTop() + 26, getWidth() - 40, 130); const float k = (float) p.getWidth() / 1080.f; auto w = [k](int v) { return roundToInt((float) v * k); };
    auto col = [](Rectangle<int> r, std::initializer_list<Component*> c) { const int hh = 34, gap = (r.getHeight() - 3 * hh) / 2; for (auto* x : c) { x->setBounds(r.removeFromTop(hh)); r.removeFromTop(gap); } };
    auto knob = [&](Knob& c) { c.setBounds(p.removeFromLeft(w(70)).withSizeKeepingCentre(w(70), 122)); };
    col(p.removeFromLeft(w(150)), { &anchor, &type, &channel }); p.removeFromLeft(w(8)); for (auto* c : { &freq, &gain, &q, &dyn, &thr, &att, &rel }) knob(*c); p.removeFromLeft(w(8)); col(p.removeFromLeft(w(74)), { &soloB, &muteB, &del });
    p.removeFromLeft(w(34)); for (auto* c : { &firm, &force, &out }) knob(*c); col(p.withTrimmedLeft(w(8)), { &mode, &side, &match }); drawNote();
}
void ImanEditor::drawNote() {
    Image im(Image::ARGB, 1024, 256, true); { Graphics g(im); g.setColour(Colours::white); g.setFont(look.big(250)); g.drawText(noteName, 0, 0, 1024, 256, Justification::centredLeft, false); }
    const ScopedLock l(metal.lock); metal.next.note = im; metal.next.noteChanged = true; const float nh = jlimit(110.f, 260.f, (panelTop() - 56) * .42f); metal.next.noteArea = { 16, 50, nh * 4, nh };
}
int ImanEditor::freqsFor(int b, double* fs) const { return iman::bandFreqs(params.bands[(size_t) b], f0 > 0 ? f0 : 220., proc.live.sibHz, fs); }

void ImanEditor::column() { // una columna de historia cada 1024 muestras
    for (int i = 0; i < kFft; ++i) work[(size_t) i] = ring[(size_t) ((ringPos + i) % kFft)] * window[(size_t) i];
    std::fill(work.begin() + kFft, work.end(), 0.f); fft.performFrequencyOnlyForwardTransform(work.data(), true); for (int i = 0; i < kFft / 2; ++i) dbs[(size_t) i] = Decibels::gainToDecibels(work[(size_t) i] / (kFft * .25f), -120.f);
    Image::BitmapData d(history, histPos, 0, 1, kRows, Image::BitmapData::writeOnly);
    for (int y = 0; y < kRows; ++y) { const double b = lo * std::pow(hi / lo, 1 - (y + .5) / kRows) * kFft / sr; const int i = (int) b; float v = 0; if (i > 0 && i < kFft / 2 - 1) v = jlimit(0.f, 1.f, (jmap((float) (b - i), dbs[(size_t) i], dbs[(size_t) i + 1]) + 84) / 58); d.setPixelColour(0, y, ink.withAlpha(std::pow(v, 1.35f))); }
    histF0[(size_t) histPos] = voiced ? f0 : 0; histSib[(size_t) histPos] = proc.live.sibAmount > .3f ? proc.live.sibHz.load() : 0; histPos = (histPos + 1) % kCols;
}
void ImanEditor::tick() {
    if (getWidth() == 0) return;
    const double ms = Time::getMillisecondCounterHiRes(); if (proc.getSampleRate() > 0) sr = proc.getSampleRate();
    if (const auto b = proc.live.blocks.load(); b != lastBlocks) { lastBlocks = b; lastAlive = ms; } alive = ms - lastAlive < 250;
    params = proc.readParams(); if (selected >= 0 && proc.get(selected, pOn) < .5f) select(-1);
    if (proc.live.f0 > 0) f0 = proc.live.f0; voiced = alive && proc.live.voiced;
    if ((int) params.mode != lastMode) { lastMode = (int) params.mode; lo = lastMode == 1 ? 28 : 60; hi = lastMode == 1 ? 4000 : 12000; history.clear(history.getBounds()); std::fill(histF0.begin(), histF0.end(), 0.f); std::fill(histSib.begin(), histSib.end(), 0.f); }
    if (selected >= 0) { const int t = (int) proc.get(selected, pType), a = (int) proc.get(selected, pAnchor), d = params.bands[(size_t) selected].dynRange != 0; if (t != lastType || a != lastAnchor || d != lastDyn) { lastType = t; lastAnchor = a; lastDyn = d; updateBandUI(); } }

    int a, na, b, nb; const int ready = proc.fifo.getNumReady(); proc.fifo.prepareToRead(ready, a, na, b, nb); const int skip = jmax(0, ready - 8 * 1024); // si se atrasó, saltea
    for (int i = 0; i < na + nb; ++i) { ring[(size_t) ringPos] = proc.scope[(size_t) (i < na ? a + i : b + i - na)]; ringPos = (ringPos + 1) % kFft; if (++since >= 1024) { since = 0; if (i >= skip) column(); } }
    proc.fifo.finishedRead(na + nb);

    // curva exacta con los mismos filtros que suenan
    std::array<float, Metal::kPts> target {}; bool notSide = false; for (auto& x : params.bands) notSide |= x.on && x.channel != iman::Channel::Side;
    for (int i = 0; i < kBands; ++i) {
        const auto& x = params.bands[(size_t) i]; double g = x.gain * params.force; if (x.anchor == iman::Anchor::Sibilance) g *= alive ? proc.live.sibAmount.load() : 0.f; if (alive) g += proc.live.dyn[(size_t) i]; shownGain[(size_t) i] = (float) g;
        if (!x.on || (x.channel == iman::Channel::Side && notSide && i != selected)) continue;
        double fs[iman::Engine::kSlots]; const int n = freqsFor(i, fs); for (int j = 0; j < n; ++j) { iman::Svf s; iman::design(s, x, j, jlimit(10., sr * .49, fs[j]), g, sr); for (int k = 0; k < Metal::kPts; ++k) target[(size_t) k] += (float) s.response(fOf((float) k / (Metal::kPts - 1) * (float) getWidth()), sr); }
    }
    const bool byp = proc.get("bypass") > .5f; const float W = (float) getWidth(), H = (float) getHeight(); std::array<float, Metal::kPts> raw;
    for (int k = 0; k < Metal::kPts; ++k) {
        auto& c = curve[(size_t) k]; c += ((byp ? 0 : target[(size_t) k]) - c) * .42f; if (!std::isfinite(c)) c = 0;
        const int b0 = jlimit(1, kFft / 2 - 1, (int) (fOf((float) k / (Metal::kPts - 1) * W) * kFft / sr)), b1 = jlimit(b0, kFft / 2 - 1, (int) (fOf((float) (k + 1) / (Metal::kPts - 1) * W) * kFft / sr)); float v = -120; for (int i = b0; i <= b1; ++i) v = jmax(v, dbs[(size_t) i]);
        v = alive ? jlimit(0.f, 1.f, (v + 72) / 58) : 0.f; v *= v; auto& l = level[(size_t) k]; l += (v - l) * (v > l ? .5f : .11f); raw[(size_t) k] = l;
    }
    noteAlpha += ((voiced ? 1.f : .4f) - noteAlpha) * .15f; if (f0 > 0) { const auto n = noteOf(f0); if (n != noteName) { noteName = n; drawNote(); } }
    {
        const ScopedLock l(metal.lock); auto& f = metal.next; f.time = (float) std::fmod((ms - t0) * .001, 6000.); f.floor = 1 - panelTop() / H; f.noteAlpha = melody ? 0.f : noteAlpha;
        const float pool = 1 - (panelTop() + 2) / H; morph += ((melody ? 1.f : 0.f) - morph) * .14f; // en Melodía el metal baja hasta el borde del panel
        auto blur = [](const float* in, float* o, float sigma) { const int n = jmax(1, (int) (sigma * 2.6f)); std::vector<float> w((size_t) n + 1); float t = 0; for (int j = 0; j <= n; ++j) { w[(size_t) j] = std::exp(-(float) (j * j) / (2 * sigma * sigma)); t += w[(size_t) j] * (j ? 2.f : 1.f); }
            for (int k = 0; k < Metal::kPts; ++k) { float s = in[k] * w[0]; for (int j = 1; j <= n; ++j) s += (in[jmax(0, k - j)] + in[jmin(Metal::kPts - 1, k + j)]) * w[(size_t) j]; o[k] = s / t; } };
        std::array<float, Metal::kPts> breath; blur(raw.data(), breath.data(), 8);
        for (int k = 0; k < Metal::kPts; ++k) f.curve[(size_t) k] = jmap(morph, 1 - yOf(jlimit(-26.f, 26.f, curve[(size_t) k])) / H, pool) + breath[(size_t) k] * jmap(morph, .05f, .012f);
        for (int r = 1; r < Metal::kRows; ++r) blur(f.curve.data(), f.curve.data() + r * Metal::kPts, 3.f + 5.f * (float) (r - 1));
    }
    ab.setButtonText(proc.slotB ? "B" : "A"); undoB.setEnabled(proc.undo.canUndo()); redoB.setEnabled(proc.undo.canRedo()); soloB.setToggleState(proc.solo >= 0, dontSendNotification);
    stage.repaint(); metal.context.triggerRepaint();
}

//==============================================================================
void Stage::handle(Graphics& g, int b, Point<float> p, bool tracked, bool up, bool off) {
    const bool s = b == ed.selected; const float al = off ? .4f : 1.f;
    if (!tracked) {
        const float r = s ? 12.f : 9.f; g.setColour(Colours::black.withAlpha(.35f * al)); g.fillEllipse(Rectangle<float>(r * 2, r * 2).withCentre(p.translated(0, 2)));
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(al), p.x, p.y - r, (s ? Colour(0xffe9dcd6) : Colour(0xffb9aaa4)).withAlpha(al), p.x, p.y + r, false)); g.fillEllipse(Rectangle<float>(r * 2, r * 2).withCentre(p));
        g.setColour((s ? red : ink).withMultipliedAlpha(al)); g.fillEllipse(Rectangle<float>(r * .8f, r * .8f).withCentre(p)); hits.push_back({ b, p }); return;
    }
    const float r = s ? 15.f : 12.f, w = r * .72f, q = r * .68f, dir = up ? -1.f : 1.f; const auto c = p.translated(0, dir * (r + 7));
    const auto t = AffineTransform::scale(1, up ? 1.f : -1.f).translated(c);
    if (s) for (int i = 1; i <= 3; ++i) { Path f; const float e = r * (1.05f + .55f * (float) i), h = MathConstants<float>::halfPi, a = .62f; f.addCentredArc(0, 0, e, e, 0, h - a, h + a, true); f.addCentredArc(0, 0, e, e, 0, -h - a, -h + a, true); g.setColour(Colours::white.withAlpha(.75f - .2f * (float) i)); g.strokePath(f, PathStrokeType(1.6f, PathStrokeType::curved, PathStrokeType::rounded), t); }
    Path m; m.startNewSubPath(-q, r * .85f); m.lineTo(-q, 0); m.addCentredArc(0, 0, q, q, 0, -MathConstants<float>::halfPi, MathConstants<float>::halfPi, false); m.lineTo(q, r * .85f);
    Path o; PathStrokeType(w, PathStrokeType::mitered, PathStrokeType::butt).createStrokedPath(o, m);
    g.setColour(Colours::black.withAlpha(.35f * al)); g.fillPath(o, t.translated(0, 2));
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(al), c.x - r, c.y - r, (s ? Colour(0xffe9dcd6) : Colour(0xffb3a49e)).withAlpha(al), c.x + r, c.y + r, false)); g.fillPath(o, t);
    Path tip; tip.addRectangle(-q - w / 2, r * .48f, w, r * .38f); tip.addRectangle(q - w / 2, r * .48f, w, r * .38f); g.setColour((s ? red.darker(.1f) : ink).withMultipliedAlpha(al)); g.fillPath(tip, t); if (s) { g.setColour(ink); g.strokePath(tip, PathStrokeType(1), t); }
    hits.push_back({ b, c });
}
void Stage::paint(Graphics& g) {
    const float W = (float) getWidth(), top = ed.panelTop(); hits.clear(); marks.clear();
    if (!ed.metal.ready) { g.fillAll(red); Path p; p.startNewSubPath(0, (float) getHeight()); for (int k = 0; k < Metal::kPts; ++k) p.lineTo((float) k / (Metal::kPts - 1) * W, ed.melody ? top : ed.yOf(ed.curve[(size_t) k])); p.lineTo(W, (float) getHeight()); p.closeSubPath(); g.setGradientFill(ColourGradient(Colour(0xff6a5a56), 0, 80, ink, 0, top, false)); g.fillPath(p); }
    g.setColour(ink); g.setFont(ed.look.big(34)); g.drawText(tx("Imán"), 20, 10, 130, 38, Justification::centredLeft, false);
    if (ed.selected < 0) { g.setFont(ed.look.body(16)); g.setColour(cream); g.drawFittedText(tx("Tocá un número para imantar una banda a ese armónico, o hacé doble clic en el fondo para crear una fija."), Rectangle<int>(20, (int) top + 26, roundToInt(W * .5f), 130), Justification::centredLeft, 3, 1.f); }
    g.setColour(cream.withAlpha(.14f)); g.fillRect(20.f + (W - 40) * .686f, top + 34, 1.f, 112.f);
    if (ed.melody) { paintMelody(g); return; }
    const float y0 = ed.yOf(0); g.setColour(Colours::white.withAlpha(.16f)); const float dash[] = { 2, 6 }; g.drawDashedLine({ 0, y0, W, y0 }, dash, 2, 1);
    g.setFont(ed.look.body(13)); for (int d : { 12, -12 }) { g.setColour(d > 0 ? Colour(0xff5c140a) : dim); g.drawText((d > 0 ? "+" : tx("−")) + String(std::abs(d)) + " dB", roundToInt(W) - 80, roundToInt(ed.yOf(d)) - 9, 66, 18, Justification::centredRight); }
    Path c; for (int k = 0; k < Metal::kPts; ++k) { const Point<float> p((float) k / (Metal::kPts - 1) * W, ed.yOf(jlimit(-40.f, 40.f, ed.curve[(size_t) k]))); k ? c.lineTo(p) : c.startNewSubPath(p); }
    g.setColour(Colours::white); g.strokePath(c, PathStrokeType(1.8f, PathStrokeType::curved));
    g.setColour(dim); for (int f : { 50, 100, 200, 500, 1000, 2000, 5000, 10000 }) g.drawText(f < 1000 ? String(f) : String(f / 1000) + " k", roundToInt(ed.xOf(f)) - 30, roundToInt(top) - 4, 60, 18, Justification::centred);
    if (ed.f0 > 0) { float lx = -99; for (int n = 1; n <= 12; ++n) { const float x = ed.xOf(ed.f0 * (float) n); if (x > W - 14) break; if (x - lx < 25) continue; lx = x; const Point<float> p(x, top - 22); bool used = false; for (auto& b : ed.params.bands) if (b.on) { using A = iman::Anchor; used |= (b.anchor == A::Harmonic && b.harmonic == n) || (b.anchor == A::Even && n % 2 == 0) || (b.anchor == A::Odd && n % 2 && n > 1) || (b.anchor == A::Upper && n >= 5); }
        const float al = ed.voiced ? 1.f : .5f; g.setColour((used ? red : cream).withAlpha(al)); g.fillEllipse(Rectangle<float>(23, 23).withCentre(p)); g.setColour(ink); g.setFont(ed.look.body(14)); g.drawText(String(n), Rectangle<float>(24, 24).withCentre(p), Justification::centred, false); marks.push_back({ n, p }); } }
    auto one = [&](int b) { if (ed.proc.get(b, pOn) < .5f) return; const auto& q = ed.params.bands[(size_t) b]; double fs[iman::Engine::kSlots]; const int n = ed.freqsFor(b, fs); const float gn = flatType(q.type) ? 0 : jlimit(-24.f, 24.f, q.gain * ed.params.force);
        for (int j = n; --j >= 0;) { if (q.type == iman::Type::Tilt && j) continue; const Point<float> p(ed.xOf(fs[j]), ed.yOf(gn)); if (p.x > W || p.x < 0) continue; const bool off = ed.proc.get(b, pMute) > .5f; if (j) { const float r = b == ed.selected ? 6.f : 4.5f; g.setColour(Colours::white.withAlpha(off ? .4f : 1.f)); g.fillEllipse(Rectangle<float>(r * 2, r * 2).withCentre(p)); hits.push_back({ b, p }); } else handle(g, b, p, q.anchor != iman::Anchor::Fixed, gn >= 0, off); } };
    for (int b = 0; b < kBands; ++b) if (b != ed.selected) one(b); if (ed.selected >= 0) one(ed.selected);
    const int h = dragging >= 0 ? dragging : hover; if (h >= 0) for (auto& z : hits) if (z.id == h) {
        const auto& q = ed.params.bands[(size_t) h]; double fs[iman::Engine::kSlots]; ed.freqsFor(h, fs); const String s = (q.anchor == iman::Anchor::Fixed ? String() : anchorNames()[(int) ed.proc.get(h, pAnchor)] + tx(" · ")) + fmtHz(fs[0]) + (flatType(q.type) ? String() : tx(" · ") + fmtDb(q.gain));
        const auto f = ed.look.body(15); const float w = GlyphArrangement::getStringWidth(f, s) + 22; Rectangle<float> r(w, 30); r = r.withCentre({ jlimit(w / 2 + 8, W - w / 2 - 8, z.at.x), z.at.y > 110 ? z.at.y - 42 : z.at.y + 42 }); g.setColour(cream); g.fillRoundedRectangle(r, 7); g.setColour(ink); g.setFont(f); g.drawText(s, r, Justification::centred, false); break; }
}
void Stage::paintMelody(Graphics& g) {
    const float W = (float) getWidth(), t = 60, bot = ed.panelTop() - 6, Hh = bot - t; const float cw = W / (float) ImanEditor::kCols; const int n = ImanEditor::kCols, p = ed.histPos;
    auto Y = [&](double f) { return bot - Hh * (float) (std::log(f / ed.lo) / std::log(ed.hi / ed.lo)); };
    g.setOpacity(1); g.setImageResamplingQuality(Graphics::mediumResamplingQuality);
    if (p < n) g.drawImage(ed.history, Rectangle<float>(0, t, (float) (n - p) * cw, Hh).toNearestInt().getX(), (int) t, roundToInt((float) (n - p) * cw), (int) Hh, p, 0, n - p, ImanEditor::kRows);
    if (p > 0) g.drawImage(ed.history, roundToInt((float) (n - p) * cw), (int) t, roundToInt((float) p * cw), (int) Hh, 0, 0, p, ImanEditor::kRows);
    auto trace = [&](const std::vector<float>& v, double mul, Colour c, float w) { Path q; bool on = false; for (int i = 0; i < n; ++i) { const double f = v[(size_t) ((p + i) % n)] * mul; if (f > ed.lo && f < ed.hi) { const Point<float> a(((float) i + .5f) * cw, Y(f)); on ? q.lineTo(a) : q.startNewSubPath(a); on = true; } else on = false; } g.setColour(c); g.strokePath(q, PathStrokeType(w, PathStrokeType::curved, PathStrokeType::rounded)); };
    trace(ed.histF0, 1, Colours::white.withAlpha(.45f), 2);
    for (int b = 0; b < kBands; ++b) { const auto& q = ed.params.bands[(size_t) b]; if (!q.on) continue; const bool s = b == ed.selected; const auto c = s ? Colours::white : cream.withAlpha(.7f); const float w = s ? 5.f : 3.f;
        if (q.anchor == iman::Anchor::Fixed) { const float y = Y(q.freq); if (y > t && y < bot) { const float d[] = { 3, 7 }; g.setColour(c); g.drawDashedLine({ 0, y, W, y }, d, 2, 1.5f); } }
        else if (q.anchor == iman::Anchor::Sibilance) trace(ed.histSib, 1, c, w); else { auto u = q; u.type = iman::Type::Bell; double fs[iman::Engine::kSlots]; const int m = iman::bandFreqs(u, 1, 0, fs); for (int j = 0; j < m; ++j) trace(ed.histF0, fs[j], c, w); } }
    // nombre de cada nota sostenida
    g.setFont(ed.look.big(17)); g.setColour(Colours::white); String prev; int run = 0; float lx = -99; for (int i = 0; i < n; ++i) { const float f = ed.histF0[(size_t) ((p + i) % n)]; const String s = f > 0 ? noteOf(f) : String(); run = s == prev ? run + 1 : 0; prev = s; if (run == 5 && s.isNotEmpty()) { const float x = (float) (i - 5) * cw; if (x - lx > 58) { g.drawText(s, roundToInt(x), roundToInt(jmin(bot - 22, Y(f) + 10)), 80, 20, Justification::centredLeft, false); lx = x; } } }
}
static int nearest(const std::vector<Stage::Hit>& v, Point<float> p, float r) { int best = -1; for (int i = (int) v.size(); --i >= 0;) { const float d = v[(size_t) i].at.getDistanceFrom(p); if (d < r) { r = d; best = v[(size_t) i].id; } } return best; }
void Stage::mouseMove(const MouseEvent& e) { hover = nearest(hits, e.position, 26); setMouseCursor(hover >= 0 || nearest(marks, e.position, 16) >= 0 ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor); }
void Stage::mouseDown(const MouseEvent& e) {
    grabKeyboardFocus(); dragging = -1; if (ed.melody) return;
    if (const int m = nearest(marks, e.position, 16); m >= 0) {
        for (int b = 0; b < kBands; ++b) if (ed.proc.get(b, pOn) > .5f && (int) ed.proc.get(b, pAnchor) == m) { ed.select(b); return; }
        ed.proc.undo.beginNewTransaction(); if (const int b = ed.proc.addBand(m, iman::Type::Bell, 1000, 4, 4); b >= 0) ed.select(b); return;
    }
    const int h = nearest(hits, e.position, 26); if (h < 0) return; ed.select(h); dragging = h; moved = false; startGain = ed.proc.get(h, pGain); double fs[iman::Engine::kSlots]; ed.params = ed.proc.readParams(); ed.freqsFor(h, fs); startFreq = (float) fs[0];
}
void Stage::mouseDrag(const MouseEvent& e) {
    if (dragging < 0) return; auto& P = ed.proc; auto par = [&](BandParam p) { return P.state.getParameter(ImanProcessor::id(dragging, p)); }; auto put = [&](BandParam p, float v) { auto* a = par(p); a->setValueNotifyingHost(a->convertTo0to1(v)); };
    if (!moved) { if (e.getDistanceFromDragStart() < 3) return; moved = true; P.undo.beginNewTransaction(); for (auto p : { pGain, pFreq, pAnchor }) par(p)->beginChangeGesture(); }
    const float fine = e.mods.isShiftDown() ? .2f : 1.f; put(pGain, jlimit(-24.f, 24.f, startGain - (float) e.getDistanceFromDragStartY() / ed.perDb() * fine / jmax(.3f, ed.params.force)));
    const double f = jlimit(20., 20000., ed.fOf(ed.xOf(startFreq) + (float) e.getDistanceFromDragStartX() * fine)); const int a = (int) P.get(dragging, pAnchor); if (a == 0) put(pFreq, (float) f); else if (a <= 12 && ed.f0 > 0) put(pAnchor, (float) jlimit(1, 12, roundToInt(f / ed.f0)));
}
void Stage::mouseUp(const MouseEvent&) { if (dragging >= 0 && moved) for (auto p : { pGain, pFreq, pAnchor }) ed.proc.state.getParameter(ImanProcessor::id(dragging, p))->endChangeGesture(); dragging = -1; }
void Stage::mouseDoubleClick(const MouseEvent& e) {
    if (ed.melody || e.position.y < 56 || e.position.y > ed.panelTop() - 6 || nearest(marks, e.position, 16) >= 0 || nearest(hits, e.position, 26) >= 0) return;
    ed.proc.undo.beginNewTransaction(); if (const int b = ed.proc.addBand(0, iman::Type::Bell, (float) jlimit(20., 20000., ed.fOf(e.position.x)), jlimit(-18.f, 18.f, std::round(ed.dbOf(e.position.y))), 1.5f); b >= 0) ed.select(b);
}
void Stage::mouseWheelMove(const MouseEvent&, const MouseWheelDetails& w) { if (ed.selected >= 0 && !ed.melody) ed.proc.set(ImanProcessor::id(ed.selected, pQ), jlimit(.3f, 20.f, ed.proc.get(ed.selected, pQ) * std::exp(w.deltaY * 1.2f))); }
bool Stage::keyPressed(const KeyPress& k) {
    if ((k == KeyPress::deleteKey || k == KeyPress::backspaceKey) && ed.selected >= 0) { ed.proc.undo.beginNewTransaction(); ed.proc.set(ImanProcessor::id(ed.selected, pOn), 0); ed.select(-1); return true; }
    if (k == KeyPress('z', ModifierKeys::commandModifier, 0)) { ed.proc.undo.undo(); return true; } if (k == KeyPress('z', ModifierKeys::commandModifier | ModifierKeys::shiftModifier, 0)) { ed.proc.undo.redo(); return true; }
    return false; // el resto (espacio incluido) sigue de largo hacia el host
}
