#include "Editor.h"
#include "BinaryData.h"
using namespace juce;

static const Colour ink(0xff17100f), cream(0xfff6e9e2), red(0xffe5402a), dim(0xffb9a39b), line(0xff5b4640);

//==============================================================================
Look::Look() {
    title = Typeface::createSystemTypefaceFor(datos::ArchivoTitulo_ttf, datos::ArchivoTitulo_ttfSize);
    text = Typeface::createSystemTypefaceFor(datos::ArchivoTexto_ttf, datos::ArchivoTexto_ttfSize);
    digits = Typeface::createSystemTypefaceFor(datos::ArchivoNumero_ttf, datos::ArchivoNumero_ttfSize);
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
    if (b.getProperties()["fuerte"]) { g.setColour((down ? red.darker(.12f) : over ? red.brighter(.12f) : red).withMultipliedAlpha(b.isEnabled() ? 1.f : .45f)); g.fillRoundedRectangle(b.getLocalBounds().toFloat(), 7); if (b.hasKeyboardFocus(false)) { g.setColour(cream); g.drawRoundedRectangle(b.getLocalBounds().toFloat().reduced(1), 6, 1.5f); } return; }
    const auto r = b.getLocalBounds().toFloat(); const float a = (over ? .1f : 0.f) + (down ? .08f : 0.f);
    if (b.getToggleState()) g.setColour(onRed(b) ? ink : cream); else g.setColour(onRed(b) ? ink.withAlpha(.12f + a) : cream.withAlpha(.09f + a * .6f));
    g.fillRoundedRectangle(r, 7);
    if (b.hasKeyboardFocus(false)) { g.setColour(onRed(b) ? ink : cream); g.drawRoundedRectangle(r.reduced(1), 6, 1.5f); }
}
void Look::drawButtonText(Graphics& g, TextButton& b, bool, bool) {
    const auto on = b.getToggleState(); g.setColour((onRed(b) == on ? cream : ink).withAlpha(b.isEnabled() ? 1.f : .35f));
    if (!onRed(b)) g.setColour((on ? ink : cream).withAlpha(b.isEnabled() ? 1.f : .35f));
    if (b.getProperties()["fuerte"]) g.setColour(ink);
    g.setFont(body(15)); g.drawFittedText(b.getButtonText(), b.getLocalBounds().reduced(4, 0), Justification::centred, 1);
}
void Look::drawTooltip(Graphics& g, const String& t, int w, int h) { g.fillAll(cream); g.setColour(ink); g.setFont(body(14)); g.drawFittedText(t, 6, 0, w - 12, h, Justification::centred, 4, 1.f); }

//==============================================================================
Dial::Dial(const String& name, const Look& l) : Slider(RotaryHorizontalVerticalDrag, NoTextBox), look(l) {
    setName(name); setTitle(name); setRotaryParameters(MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true); setMouseDragSensitivity(240); setWantsKeyboardFocus(true); setMouseCursor(MouseCursor::UpDownResizeCursor);
}
void Dial::paint(Graphics& g) {
    const bool on = isEnabled(), hot = on && (isMouseOverOrDragging() || hasKeyboardFocus(true)); const float W = (float) getWidth(), H = (float) getHeight();
    const auto fl = look.body(inBar ? 15.f : 13.f), fn = look.number(inBar ? 19.f : 24.f), fu = look.body(12); nameW = inBar ? GlyphArrangement::getStringWidthInt(fl, getName()) + 7 : 0;
    const float base = inBar ? 21.f : 41.f; g.setFont(fl); g.setColour((hot ? Colours::white : Colour(0xffd3c2bb)).withMultipliedAlpha(on ? 1.f : .75f)); g.drawSingleLineText(getName(), 0, inBar ? (int) base : 12);
    if (box == nullptr) {
        const auto [num, unit] = parts(); const float x = (float) nameW, wu = GlyphArrangement::getStringWidth(fu, unit), wn = jmax(1.f, GlyphArrangement::getStringWidth(fn, num)), sx = jmin(1.f, (W - x - 13 - wu) / wn);
        GlyphArrangement ga; ga.addLineOfText(fn, num, 0, 0); g.setColour((hot ? Colours::white : cream).withMultipliedAlpha(on ? 1.f : .62f)); ga.draw(g, AffineTransform::scale(sx, 1).translated(x, base));
        g.setFont(fu); g.setColour(dim.withMultipliedAlpha(on ? 1.f : .5f)); g.drawSingleLineText(unit, roundToInt(x + wn * sx + 3), (int) base);
    }
    if (!on) return;
    const float y = H - 5, w = W - 10, v = (float) valueToProportionOfLength(getValue()), from = bipolar ? .5f : 0.f;
    g.setColour(cream.withAlpha(hot ? .42f : .24f)); g.fillRect(0.f, y - .75f, w, 1.5f);
    g.setColour(Colour(0xffff5a3d)); g.fillRect(jmin(from, v) * w, y - 1.25f, std::abs(v - from) * w, 2.5f);
    g.setColour(hot ? Colours::white : cream); g.fillRoundedRectangle(v * (w - 3), y - (hot ? 5.f : 4.f), 3, hot ? 10.f : 8.f, 1.5f);
}
std::pair<String, String> Dial::parts() {
    const auto s = !isEnabled() ? (live.isEmpty() ? tx("–") : live) : getTextFromValue(getValue()); if (s == tx("–")) return { s, {} }; const auto num = s.retainCharacters("0123456789,.+-" + tx("−")); return { num, s.removeCharacters("0123456789,.+-" + tx("−")).trim() };
}
// Arrastrar en cualquier parte mueve el valor; un clic sin arrastrar sobre el número permite escribirlo.
void Dial::mouseUp(const MouseEvent& e) {
    Slider::mouseUp(e); if (!isEnabled() || e.mouseWasDraggedSinceMouseDown() || e.mods.isAnyModifierKeyDown() || e.mods.isPopupMenu() || !valueArea().contains(e.getPosition())) return;
    box = std::make_unique<TextEditor>(); addAndMakeVisible(*box); box->setBounds(valueArea().withTrimmedRight(8)); box->setJustification(Justification::centredLeft); box->setFont(look.body(17)); box->setIndents(5, 0);
    box->setText(getTextFromValue(getValue()).retainCharacters("0123456789,.-" + tx("−") + "k"), false); box->selectAll(); box->grabKeyboardFocus(); repaint();
    auto close = [this](bool ok) { if (box == nullptr) return; auto b = std::move(box); if (ok) setValue(getValueFromText(b->getText().replace(tx("−"), "-").replaceCharacter(',', '.')), sendNotificationSync); repaint(); MessageManager::callAsync([k = std::shared_ptr<TextEditor>(std::move(b))] {}); };
    box->onReturnKey = [close] { close(true); }; box->onEscapeKey = [close] { close(false); }; box->onFocusLost = [close] { close(true); };
}

void Shape::paintButton(Graphics& g, bool over, bool down) {
    const auto r = getLocalBounds().toFloat(); const bool on = getToggleState(); g.setColour(on ? red : cream.withAlpha(down ? .24f : over ? .17f : .08f)); g.fillRoundedRectangle(r, 7);
    auto y = [this](float x) { switch ((iman::Type) kind) {
        case iman::Type::Bell: return 1.5f * std::exp(-x * x * 9) - .5f; case iman::Type::LowShelf: return 1.3f / (1 + std::exp(9 * x)) - .5f; case iman::Type::HighShelf: return 1.3f / (1 + std::exp(-9 * x)) - .5f;
        case iman::Type::LowCut: return .5f - 3.2f * std::pow(jmax(0.f, -x - .05f), 1.6f); case iman::Type::HighCut: return .5f - 3.2f * std::pow(jmax(0.f, x - .05f), 1.6f); case iman::Type::Notch: return .5f - 1.6f * std::exp(-x * x * 40); default: return x * .9f; } };
    Path p; bool open = false; for (int i = 0; i <= 48; ++i) { const float x = (float) i / 24.f - 1, py = y(x); if (py < -1.1f) continue; const Point<float> q(r.getCentreX() + x * 12, r.getCentreY() - py * 7); open ? p.lineTo(q) : p.startNewSubPath(q); open = true; }
    g.setColour(on ? ink : cream); g.strokePath(p, PathStrokeType(2, PathStrokeType::curved, PathStrokeType::rounded)); if (hasKeyboardFocus(false)) { g.setColour(cream); g.drawRoundedRectangle(r.reduced(1), 6, 1.5f); }
}

//==============================================================================
Card::Card(ImanEditor& e) : freq("Frecuencia", e.look), gain("Ganancia", e.look), q("Ancho", e.look), dyn(tx("Dinámica"), e.look), thr("Umbral", e.look), att("Ataque", e.look), rel("Release", e.look), ed(e) {
    gain.bipolar = dyn.bipolar = true; for (int i = 0; i < typeNames().size(); ++i) addAndMakeVisible(shapes.add(new Shape(i)));
    Path x; x.addLineSegment({ 0, 0, 10, 10 }, 1.6f); x.addLineSegment({ 10, 0, 0, 10 }, 1.6f); close.setShape(x, false, true, false); close.setBorderSize(BorderSize<int>(7)); close.setTooltip("Cerrar (Esc)");
    for (Component* c : std::initializer_list<Component*> { &anchor, &channel, &soloB, &muteB, &del, &close, &freq, &gain, &q, &dyn, &thr, &att, &rel }) addAndMakeVisible(c);
}
void Card::paint(Graphics& g) {
    if (!ed.metal.ready) { g.setColour(ink.withAlpha(.86f)); g.fillRoundedRectangle(getLocalBounds().toFloat(), 16); }
    g.setColour(cream.withAlpha(isMouseOver() ? .6f : .3f)); g.fillRoundedRectangle(Rectangle<float>((float) getWidth() * .5f - 17, 9, 34, 3.5f), 1.75f);
}
void Card::resized() {
    auto r = getLocalBounds().reduced(16, 0); close.setBounds(getWidth() - 32, 1, 26, 24); r.removeFromTop(26);
    auto t = r.removeFromTop(34); const int n = shapes.size(), x0 = t.getX(), full = t.getWidth() + 5; for (int i = 0; i < n; ++i) { const int a = full * i / n, b = full * (i + 1) / n; shapes[i]->setBounds(x0 + a, t.getY(), b - a - 5, t.getHeight()); }
    r.removeFromTop(8); auto c = r.removeFromTop(32); anchor.setBounds(c.removeFromLeft(196)); c.removeFromLeft(8); channel.setBounds(c); r.removeFromTop(12);
    auto row = [&](std::initializer_list<Dial*> v) { auto l = r.removeFromTop(56); const int k = l.getWidth() / 4; for (auto* x : v) x->setBounds(l.removeFromLeft(k)); r.removeFromTop(8); };
    row({ &freq, &gain, &q, &dyn }); if (dynamic) row({ &thr, &att, &rel }); r.removeFromTop(2);
    auto b = r.removeFromTop(32); const int k = (b.getWidth() - 16) / 3; for (auto* x : { &soloB, &muteB, &del }) { x->setBounds(b.removeFromLeft(k)); b.removeFromLeft(8); }
}
void Card::mouseDrag(const MouseEvent& e) { pinned = true; drag.dragComponent(this, e, nullptr); ed.clampCard(); }
void Card::mouseDoubleClick(const MouseEvent&) { pinned = false; ed.placeCard(); } // vuelve sola al lado de su imán

//==============================================================================
Activation::Activation(ImanEditor& e) : ed(e) {
    go.getProperties().set("fuerte", true); for (Component* c : std::initializer_list<Component*> { &key, &paste, &go, &buy }) addAndMakeVisible(c);
    key.setTitle("Clave"); key.setFont(e.look.body(16)); key.setIndents(12, 0); key.setJustification(Justification::centredLeft); key.setInputRestrictions(80); key.setPopupMenuEnabled(false);
    key.setColour(TextEditor::backgroundColourId, Colours::transparentBlack); key.setTextToShowWhenEmpty("Tu clave", ink.withAlpha(.5f)); key.onReturnKey = [this] { submit(); };
    key.onTextChange = [this] { auto& s = ed.proc.license->status; if (s != License::working && s != License::done) s = License::idle; };
    paste.onClick = [this] { key.setText(SystemClipboard::getTextFromClipboard().trim()); }; // por si el host se queda con Ctrl+V
    go.onClick = [this] { submit(); }; buy.onClick = [] { URL(License::shop()).launchInDefaultBrowser(); };
    setSize(kW, kH);
}
void Activation::submit() { ed.proc.license->activate(key.getText()); refresh(); }
void Activation::refresh() {
    const int s = ed.proc.license->status; if (s == shown) return; shown = s; const bool busy = s == License::working || s == License::done;
    for (Component* c : std::initializer_list<Component*> { &key, &paste, &go }) c->setEnabled(!busy); repaint();
}
void Activation::paint(Graphics& g) {
    if (!ed.metal.ready) { g.setColour(ink.withAlpha(.86f)); g.fillRoundedRectangle(getLocalBounds().toFloat(), 16); }
    auto r = getLocalBounds().reduced(24, 0).withTrimmedTop(22); g.setColour(cream); g.setFont(ed.look.big(30)); g.drawText(tx("Activá Imán"), r.removeFromTop(34), Justification::centredLeft, false);
    const auto s = (License::Status) shown; const bool bad = s > License::done; r.removeFromTop(6); g.setFont(ed.look.body(15)); g.setColour(Colour(0xffd3c2bb));
    g.drawFittedText(tx("Pegá la clave que te llegó con la compra.\nNecesitás internet solo esta vez."), r.removeFromTop(40), Justification::topLeft, 2, 1.f);
    g.setColour(cream.withMultipliedAlpha(key.isEnabled() ? 1.f : .7f)); g.fillRoundedRectangle(key.getBounds().toFloat(), 7);
    if (key.hasKeyboardFocus(true) || bad) { g.setColour(bad ? red : Colours::white); g.drawRoundedRectangle(key.getBounds().toFloat().expanded(1.5f), 8, 2); }
    g.setColour(bad || s == License::done ? cream : Colour(0xffd3c2bb)); g.drawFittedText(License::message(s), Rectangle<int>(24, go.getY() - 45, getWidth() - 48, 38), Justification::centredLeft, 2, 1.f);
}
void Activation::resized() {
    auto r = getLocalBounds().reduced(24, 0); auto a = r.withTop(108).withHeight(40); paste.setBounds(a.removeFromRight(72)); a.removeFromRight(8); key.setBounds(a);
    auto b = r.withTop(getHeight() - 58).withHeight(38); buy.setBounds(b.removeFromRight(130)); b.removeFromRight(8); go.setBounds(b);
}

//==============================================================================
static String noteOf(double f) {
    static const char* n[] = { "DO", "DO#", "RE", "RE#", "MI", "FA", "FA#", "SOL", "SOL#", "LA", "LA#", "SI" };
    const int m = roundToInt(69 + 12 * std::log2(f / 440)); return String(n[((m % 12) + 12) % 12]) + " " + String((int) std::floor(m / 12.) - 1);
}
static bool flatType(iman::Type t) { return t == iman::Type::LowCut || t == iman::Type::HighCut || t == iman::Type::Notch; }

ImanEditor::ImanEditor(ImanProcessor& p) : AudioProcessorEditor(p), proc(p),
    firm("Firmeza", look), force("Fuerza", look), out("Salida", look),
    vblank(this, [this] { tick(); }) {
    setLookAndFeel(&look); setOpaque(true); t0 = Time::getMillisecondCounterHiRes();
    addAndMakeVisible(stage);
    out.bipolar = true; for (auto* k : { &firm, &force, &out }) k->inBar = true;
    for (Component* c : std::initializer_list<Component*> { &preset, &ab, &undoB, &redoB, &viewC, &viewM, &original }) { c->getProperties().set("rojo", true); if (auto* x = dynamic_cast<ComboBox*>(c)) x->setColour(ComboBox::textColourId, ink); stage.addAndMakeVisible(c); }
    for (Component* c : std::initializer_list<Component*> { &mode, &side, &match, &firm, &force, &out, &card, &activation }) stage.addAndMakeVisible(c);

    for (int i = 0; i < (int) presets().size(); ++i) preset.addItem(tx(presets()[(size_t) i].name), i + 1);
    preset.setTextWhenNothingSelected("Presets"); preset.onChange = [this] { const int i = preset.getSelectedId(); if (i > 0) { proc.loadPreset(i - 1); select(i == 1 ? -1 : jmin(1, (int) presets()[(size_t) i - 1].bands.size() - 1)); } };
    card.anchor.addItemList(anchorNames(), 1); card.channel.addItemList(channelNames(), 1); mode.addItemList({ "Voz", "Bajo y 808", "Instrumento" }, 1);
    card.anchor.setTooltip(tx("A qué se imanta la banda")); card.channel.setTooltip(tx("Estéreo, centro o costados")); mode.setTooltip(tx("Qué tipo de sonido tiene que seguir"));
    side.setTooltip(tx("Seguir la nota de la entrada sidechain")); match.setTooltip(tx("Igualar volumen: corrige despacio la salida para que suene tan fuerte como la entrada. Para comparar; apagalo antes de exportar.")); firm.setTooltip(tx("0 %: sigue hasta el vibrato. 100 %: se mueve solo cuando cambia la nota")); force.setTooltip("Multiplica la ganancia de todas las bandas"); original.setTooltip("Escuchar sin el ecualizador");
    ab.onClick = [this] { proc.swapAB(); select(-1); }; undoB.onClick = [this] { proc.undo.undo(); }; redoB.onClick = [this] { proc.undo.redo(); };
    viewC.onClick = [this] { showMelody(false); }; viewM.onClick = [this] { showMelody(true); }; viewC.setToggleState(true, dontSendNotification);
    for (auto* x : card.shapes) x->onClick = [this, x] { if (selected >= 0) { proc.undo.beginNewTransaction(); proc.set(ImanProcessor::id(selected, pType), (float) x->kind); } };
    card.close.onClick = [this] { select(-1); };
    card.soloB.onClick = [this] { proc.solo = proc.solo == selected ? -1 : selected; }; card.del.onClick = [this] { if (selected >= 0) { proc.undo.beginNewTransaction(); proc.set(ImanProcessor::id(selected, pOn), 0); select(-1); } };
    for (auto* b : { &card.muteB, &match, &side, &original }) b->setClickingTogglesState(true);
    auto& s = proc.state; mainS.push_back(std::make_unique<SA>(s, "firmeza", firm)); mainS.push_back(std::make_unique<SA>(s, "fuerza", force)); mainS.push_back(std::make_unique<SA>(s, "salida", out));
    mainC.push_back(std::make_unique<CA>(s, "modo", mode)); mainB.push_back(std::make_unique<BA>(s, "igualar", match)); mainB.push_back(std::make_unique<BA>(s, "sidechain", side)); mainB.push_back(std::make_unique<BA>(s, "bypass", original));

    ring.assign(kFft, 0); work.assign(kFft * 2, 0); window.resize(kFft); for (int i = 0; i < kFft; ++i) window[(size_t) i] = .5f - .5f * std::cos(MathConstants<float>::twoPi * (float) i / kFft); dbs.assign(kFft / 2, -100);
    history = Image(Image::ARGB, kCols, kRows, true); histF0.assign(kCols, 0); histSib.assign(kCols, 0);
    { int a, na, b, nb; proc.fifo.prepareToRead(proc.fifo.getNumReady(), a, na, b, nb); proc.fifo.finishedRead(na + nb); }
    int first = -1; for (int b = kBands; --b >= 0;) if (proc.get(b, pOn) > .5f) first = b; select(first);

    const int w0 = proc.uiW, h0 = proc.uiH;
    metal.context.setOpenGLVersionRequired(OpenGLContext::openGL3_2); metal.context.setRenderer(&metal); metal.context.setContinuousRepainting(false); metal.context.attachTo(stage);
    setResizable(true, true); setResizeLimits(980, 600, 2000, 1300); setSize(w0, h0); setLocked(!proc.license->load());
}
void ImanEditor::setLocked(bool b) {
    locked = b; unlockAt = 0; if (b) showMelody(false);
    for (Component* c : std::initializer_list<Component*> { &preset, &ab, &undoB, &redoB, &viewC, &viewM, &original, &mode, &side, &match, &firm, &force, &out }) c->setVisible(!b);
    activation.setVisible(b); card.setVisible(!b && selected >= 0); drawNote();
}
ImanEditor::~ImanEditor() { proc.solo = -1; metal.context.detach(); bandS.clear(); bandC.clear(); bandB.clear(); mainS.clear(); mainC.clear(); mainB.clear(); setLookAndFeel(nullptr); }

void ImanEditor::showMelody(bool m) { melody = m; viewC.setToggleState(!m, dontSendNotification); viewM.setToggleState(m, dontSendNotification); }

void ImanEditor::select(int b) {
    bandS.clear(); bandC.clear(); bandB.clear(); if (proc.solo >= 0) proc.solo = b; selected = b; lastType = -1;
    if (b >= 0) {
        auto& s = proc.state; auto id = [b](BandParam p) { return ImanProcessor::id(b, p); };
        bandC.push_back(std::make_unique<CA>(s, id(pAnchor), card.anchor)); bandC.push_back(std::make_unique<CA>(s, id(pChannel), card.channel)); bandB.push_back(std::make_unique<BA>(s, id(pMute), card.muteB));
        for (auto [k, p] : std::initializer_list<std::pair<Dial*, BandParam>> { { &card.freq, pFreq }, { &card.gain, pGain }, { &card.q, pQ }, { &card.dyn, pDyn }, { &card.thr, pThr }, { &card.att, pAtt }, { &card.rel, pRel } }) {
            bandS.push_back(std::make_unique<SA>(s, id(p), *k)); if (auto* a = s.getParameter(id(p))) k->setDoubleClickReturnValue(true, a->convertFrom0to1(a->getDefaultValue()));
        }
        lastType = (int) proc.get(b, pType); lastAnchor = (int) proc.get(b, pAnchor); lastDyn = std::abs(proc.get(b, pDyn)) > .01f;
    }
    updateBandUI(); placeCard();
}
void ImanEditor::updateBandUI() {
    card.setVisible(selected >= 0); if (selected < 0) return;
    const auto t = (iman::Type) lastType; const bool flat = flatType(t); for (auto* x : card.shapes) x->setToggleState(x->kind == lastType, dontSendNotification);
    card.freq.setEnabled(lastAnchor == 0); card.gain.setEnabled(!flat); card.dyn.setEnabled(!flat); card.q.setEnabled(t == iman::Type::Bell || flat);
    // si aparece la fila de dinámica, la ventana crece hacia abajo sin moverse de donde está
    card.dynamic = lastDyn != 0 && !flat; for (auto* v : { &card.thr, &card.att, &card.rel }) v->setVisible(card.dynamic); card.setSize(Card::kW, card.fullHeight()); clampCard();
}
void ImanEditor::clampCard() { if (getWidth() > 0) card.setTopLeftPosition(jlimit(8, jmax(8, getWidth() - card.getWidth() - 8), card.getX()), jlimit(52, jmax(52, (int) panelTop() - 40 - card.getHeight()), card.getY())); }
// Al lado del imán elegido y por encima de la curva. Después se queda quieta, aunque la banda siga la melodía.
void ImanEditor::placeCard() {
    if (selected < 0 || getWidth() == 0) return; if (card.pinned) { clampCard(); return; }
    params = proc.readParams(); double fs[iman::Engine::kSlots]; freqsFor(selected, fs); const float x = xOf(fs[0]), w = (float) Card::kW, gap = params.bands[(size_t) selected].anchor == iman::Anchor::Fixed ? 40.f : 100.f; // las imantadas se mueven con la nota: más aire
    const float left = x + gap + w < (float) getWidth() - 8 ? x + gap : jmax(8.f, x - gap - w);
    float y = yOf(0); for (int k = 0; k < Metal::kPts; ++k) { const float px = (float) k / (Metal::kPts - 1) * (float) getWidth(); if (px > left && px < left + w) y = jmin(y, yOf(curve[(size_t) k])); }
    card.setTopLeftPosition(roundToInt(left), roundToInt(y) - 18 - card.getHeight()); clampCard();
}
void ImanEditor::resized() {
    stage.setBounds(getLocalBounds()); proc.uiW = getWidth(); proc.uiH = getHeight(); metal.width = getWidth(); metal.height = getHeight();
    auto h = Rectangle<int>(20, 13, getWidth() - 40, 32); h.removeFromLeft(122);
    auto put = [&](Component& c, int w) { c.setBounds(h.removeFromLeft(w)); h.removeFromLeft(6); }; put(preset, 158); put(ab, 36); put(undoB, 84); put(redoB, 84);
    auto putR = [&](Component& c, int w) { c.setBounds(h.removeFromRight(w)); h.removeFromRight(6); }; putR(original, 82); h.removeFromRight(10); putR(viewM, 84); putR(viewC, 72);
    auto p = Rectangle<int>(20, getHeight() - 46, getWidth() - 40, 34); mode.setBounds(p.removeFromLeft(132)); p.removeFromLeft(8); side.setBounds(p.removeFromLeft(96)); match.setBounds(p.removeFromRight(80)); p.removeFromRight(18);
    for (auto* v : { &out, &force, &firm }) { v->setBounds(p.removeFromRight(126)); p.removeFromRight(14); }
    activation.setTopLeftPosition(getWidth() - Activation::kW - jmax(24, getWidth() / 14), roundToInt((float) getHeight() * .5f) - Activation::kH / 2);
    placeCard(); drawNote();
}
void ImanEditor::drawNote() {
    Image im(Image::ARGB, 1024, 256, true); { Graphics g(im); g.setColour(Colours::white); g.setFont(look.big(250)); g.drawText(locked ? "HOLA" : noteName, 0, 0, 1024, 256, Justification::centredLeft, false); }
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

    if (locked) { activation.refresh(); if (proc.license->active) { if (unlockAt == 0) { proc.license->status = License::done; unlockAt = ms; } else if (ms - unlockAt > 1500) setLocked(false); } }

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
    if (locked) { // el metal se imanta al cursor; al activar, sube entero
        const float W = (float) getWidth(), t = (float) (ms - t0) * .001f, mx = stage.isMouseOver(true) ? (float) stage.getMouseXYRelative().x / W : .30f + .06f * std::sin(t * .4f);
        pull += (mx - pull) * .07f; const float up = unlockAt > 0 ? 8.f : 0.f;
        for (int k = 0; k < Metal::kPts; ++k) { const float x = (float) k / (Metal::kPts - 1), d = (x - pull) / .10f; target[(size_t) k] = -9 + up + 9 * std::exp(-d * d) + 1.4f * std::sin(x * 7 + t * .7f) + .8f * std::sin(x * 13 - t * .5f); }
    }
    const bool byp = !locked && proc.get("bypass") > .5f; const float W = (float) getWidth(), H = (float) getHeight(); std::array<float, Metal::kPts> raw;
    for (int k = 0; k < Metal::kPts; ++k) {
        auto& c = curve[(size_t) k]; c += ((byp ? 0 : target[(size_t) k]) - c) * (locked ? .1f : .42f); if (!std::isfinite(c)) c = 0;
        const int b0 = jlimit(1, kFft / 2 - 1, (int) (fOf((float) k / (Metal::kPts - 1) * W) * kFft / sr)), b1 = jlimit(b0, kFft / 2 - 1, (int) (fOf((float) (k + 1) / (Metal::kPts - 1) * W) * kFft / sr)); float v = -120; for (int i = b0; i <= b1; ++i) v = jmax(v, dbs[(size_t) i]);
        v = alive ? jlimit(0.f, 1.f, (v + 72) / 58) : 0.f; v *= v; auto& l = level[(size_t) k]; l += (v - l) * (v > l ? .5f : .11f); raw[(size_t) k] = l;
    }
    noteAlpha += ((voiced ? 1.f : .4f) - noteAlpha) * .15f; if (f0 > 0) { const auto n = noteOf(f0); if (n != noteName) { noteName = n; drawNote(); } }
    {
        const ScopedLock l(metal.lock); auto& f = metal.next; f.time = (float) std::fmod((ms - t0) * .001, 6000.); f.floor = jmap(morph, .03f, .05f); f.glass = locked ? activation.getBounds().toFloat() : card.isVisible() ? card.getBounds().toFloat() : Rectangle<float>(); f.noteAlpha = locked ? 1.f : melody ? 0.f : noteAlpha;
        const float pool = 1 - (panelTop() + 2) / H; morph += ((melody ? 1.f : 0.f) - morph) * .14f; f.grid = locked ? 0.f : 1 - morph; // en Melodía el metal baja hasta el borde del panel
        auto blur = [](const float* in, float* o, float sigma) { const int n = jmax(1, (int) (sigma * 2.6f)); std::vector<float> w((size_t) n + 1); float t = 0; for (int j = 0; j <= n; ++j) { w[(size_t) j] = std::exp(-(float) (j * j) / (2 * sigma * sigma)); t += w[(size_t) j] * (j ? 2.f : 1.f); }
            for (int k = 0; k < Metal::kPts; ++k) { float s = in[k] * w[0]; for (int j = 1; j <= n; ++j) s += (in[jmax(0, k - j)] + in[jmin(Metal::kPts - 1, k + j)]) * w[(size_t) j]; o[k] = s / t; } };
        std::array<float, Metal::kPts> breath; blur(raw.data(), breath.data(), 8);
        for (int k = 0; k < Metal::kPts; ++k) f.curve[(size_t) k] = jmap(morph, 1 - yOf(jlimit(-26.f, 26.f, curve[(size_t) k])) / H, pool) + breath[(size_t) k] * (locked ? 0.f : jmap(morph, .05f, .012f));
        for (int r = 1; r < Metal::kRows; ++r) blur(f.curve.data(), f.curve.data() + r * Metal::kPts, 3.f + 5.f * (float) (r - 1));
    }
    ab.setButtonText(proc.slotB ? "B" : "A"); undoB.setEnabled(proc.undo.canUndo()); redoB.setEnabled(proc.undo.canRedo()); card.soloB.setToggleState(proc.solo >= 0, dontSendNotification);
    if (selected >= 0) { double fs[iman::Engine::kSlots]; freqsFor(selected, fs); card.freq.live = fmtHz(fs[0]); }
    card.setVisible(!locked && selected >= 0 && !(stage.dragging >= 0 && stage.moved)); // mientras arrastrás un imán, la ventana no tapa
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
    auto curveLine = [&] { Path c; for (int k = 0; k < Metal::kPts; ++k) { const Point<float> p((float) k / (Metal::kPts - 1) * W, ed.yOf(jlimit(-40.f, 40.f, ed.curve[(size_t) k]))); k ? c.lineTo(p) : c.startNewSubPath(p); } g.setColour(Colours::white); g.strokePath(c, PathStrokeType(1.8f, PathStrokeType::curved)); };
    if (ed.locked) { g.excludeClipRegion(ed.activation.getBounds()); curveLine(); return; }
    bool any = false; for (int b = 0; b < kBands; ++b) any |= ed.proc.get(b, pOn) > .5f;
    if (!any && !ed.melody) { g.setFont(ed.look.body(16)); g.setColour(ink); g.drawFittedText(tx("Tocá un número de abajo para imantar una banda a ese armónico, o hacé doble clic en el fondo para crear una fija."), Rectangle<int>(roundToInt(W) - 400, 66, 380, 70), Justification::topLeft, 3, 1.f); }
    if (ed.card.isVisible()) g.excludeClipRegion(ed.card.getBounds());
    if (ed.melody) { paintMelody(g); return; }
    const float y0 = ed.yOf(0); g.setColour(Colours::white.withAlpha(.16f)); const float dash[] = { 2, 6 }; g.drawDashedLine({ 0, y0, W, y0 }, dash, 2, 1);
    g.setFont(ed.look.body(13)); for (int d : { 12, -12 }) { const String t = (d > 0 ? "+" : tx("−")) + String(std::abs(d)) + " dB"; const Rectangle<int> r(roundToInt(W) - 80, roundToInt(ed.yOf(d)) - 9, 66, 18); if (d > 0) { g.setColour(Colour(0xff5c140a)); g.drawText(t, r, Justification::centredRight); } else label(g, t, r, Justification::centredRight); }
    curveLine();
    for (int f : { 50, 100, 200, 500, 1000, 2000, 5000, 10000 }) label(g, f < 1000 ? String(f) : String(f / 1000) + " k", { roundToInt(ed.xOf(f)) - 30, roundToInt(top) - 4, 60, 18 }, Justification::centred);
    if (ed.f0 > 0) { float lx = -99; for (int n = 1; n <= 12; ++n) { const float x = ed.xOf(ed.f0 * (float) n); if (x > W - 14) break; if (x - lx < 25) continue; lx = x; const Point<float> p(x, top - 22); bool used = false; for (auto& b : ed.params.bands) if (b.on) { using A = iman::Anchor; used |= (b.anchor == A::Harmonic && b.harmonic == n) || (b.anchor == A::Even && n % 2 == 0) || (b.anchor == A::Odd && n % 2 && n > 1) || (b.anchor == A::Upper && n >= 5); }
        const float al = ed.voiced ? 1.f : .5f; g.setColour((used ? red : cream).withAlpha(al)); g.fillEllipse(Rectangle<float>(23, 23).withCentre(p)); g.setColour(ink); g.setFont(ed.look.body(14)); g.drawText(String(n), Rectangle<float>(24, 24).withCentre(p), Justification::centred, false); marks.push_back({ n, p }); } }
    auto one = [&](int b) { if (ed.proc.get(b, pOn) < .5f) return; const auto& q = ed.params.bands[(size_t) b]; double fs[iman::Engine::kSlots]; const int n = ed.freqsFor(b, fs); const float gn = flatType(q.type) ? 0 : jlimit(-24.f, 24.f, q.gain * ed.params.force);
        for (int j = n; --j >= 0;) { if (q.type == iman::Type::Tilt && j) continue; const Point<float> p(ed.xOf(fs[j]), ed.yOf(gn)); if (p.x > W || p.x < 0) continue; const bool off = ed.proc.get(b, pMute) > .5f; if (j) { const float r = b == ed.selected ? 6.f : 4.5f; g.setColour(Colours::white.withAlpha(off ? .4f : 1.f)); g.fillEllipse(Rectangle<float>(r * 2, r * 2).withCentre(p)); hits.push_back({ b, p }); } else handle(g, b, p, q.anchor != iman::Anchor::Fixed, gn >= 0, off); } };
    for (int b = 0; b < kBands; ++b) if (b != ed.selected) one(b); if (ed.selected >= 0) one(ed.selected);
    const int h = dragging >= 0 ? dragging : hover; if (h >= 0 && !(h == ed.selected && ed.card.isVisible())) for (auto& z : hits) if (z.id == h) {
        const auto& q = ed.params.bands[(size_t) h]; double fs[iman::Engine::kSlots]; ed.freqsFor(h, fs); const String s = (q.anchor == iman::Anchor::Fixed ? String() : anchorNames()[(int) ed.proc.get(h, pAnchor)] + tx(" · ")) + fmtHz(fs[0]) + (flatType(q.type) ? String() : tx(" · ") + fmtDb(q.gain));
        const auto f = ed.look.body(15); const float w = GlyphArrangement::getStringWidth(f, s) + 22; Rectangle<float> r(w, 30); r = r.withCentre({ jlimit(w / 2 + 8, W - w / 2 - 8, z.at.x), z.at.y > 110 ? z.at.y - 42 : z.at.y + 42 }); g.setColour(cream); g.fillRoundedRectangle(r, 7); g.setColour(ink); g.setFont(f); g.drawText(s, r, Justification::centred, false); break; }
}
// Texto sobre el metal: con un halo oscuro para que se lea también encima de los brillos.
void Stage::label(Graphics& g, const String& t, Rectangle<int> r, Justification j) { g.setColour(ink.withAlpha(.5f)); for (auto [x, y] : std::initializer_list<std::pair<int, int>> { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 }, { 1, 1 }, { -1, -1 } }) g.drawText(t, r.translated(x, y), j); g.setColour(Colour(0xffe6d6cf)); g.drawText(t, r, j); }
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
void Stage::mouseMove(const MouseEvent& e) { if (ed.locked) { hover = -1; setMouseCursor(MouseCursor::NormalCursor); return; } hover = nearest(hits, e.position, 26); setMouseCursor(hover >= 0 || nearest(marks, e.position, 16) >= 0 ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor); }
void Stage::mouseDown(const MouseEvent& e) {
    grabKeyboardFocus(); dragging = -1; if (ed.melody || ed.locked) return;
    if (const int m = nearest(marks, e.position, 16); m >= 0) {
        for (int b = 0; b < kBands; ++b) if (ed.proc.get(b, pOn) > .5f && (int) ed.proc.get(b, pAnchor) == m) { ed.select(b); return; }
        ed.proc.undo.beginNewTransaction(); if (const int b = ed.proc.addBand(m, iman::Type::Bell, 1000, 4, 4); b >= 0) ed.select(b); return;
    }
    const int h = nearest(hits, e.position, 26); if (h < 0) { if (e.position.y > 56) ed.select(-1); return; } if (h != ed.selected) ed.select(h); dragging = h; moved = false; startGain = ed.proc.get(h, pGain); double fs[iman::Engine::kSlots]; ed.params = ed.proc.readParams(); ed.freqsFor(h, fs); startFreq = (float) fs[0];
}
void Stage::mouseDrag(const MouseEvent& e) {
    if (dragging < 0) return; auto& P = ed.proc; auto par = [&](BandParam p) { return P.state.getParameter(ImanProcessor::id(dragging, p)); }; auto put = [&](BandParam p, float v) { auto* a = par(p); a->setValueNotifyingHost(a->convertTo0to1(v)); };
    if (!moved) { if (e.getDistanceFromDragStart() < 3) return; moved = true; P.undo.beginNewTransaction(); for (auto p : { pGain, pFreq, pAnchor }) par(p)->beginChangeGesture(); }
    const float fine = e.mods.isShiftDown() ? .2f : 1.f; put(pGain, jlimit(-24.f, 24.f, startGain - (float) e.getDistanceFromDragStartY() / ed.perDb() * fine / jmax(.3f, ed.params.force)));
    const double f = jlimit(20., 20000., ed.fOf(ed.xOf(startFreq) + (float) e.getDistanceFromDragStartX() * fine)); const int a = (int) P.get(dragging, pAnchor); if (a == 0) put(pFreq, (float) f); else if (a <= 12 && ed.f0 > 0) put(pAnchor, (float) jlimit(1, 12, roundToInt(f / ed.f0)));
}
void Stage::mouseUp(const MouseEvent&) { if (dragging >= 0 && moved) for (auto p : { pGain, pFreq, pAnchor }) ed.proc.state.getParameter(ImanProcessor::id(dragging, p))->endChangeGesture(); const bool was = dragging >= 0 && moved; dragging = -1; moved = false; if (was) ed.placeCard(); }
void Stage::mouseDoubleClick(const MouseEvent& e) {
    if (ed.locked || ed.melody || e.position.y < 56 || e.position.y > ed.panelTop() - 6 || nearest(marks, e.position, 16) >= 0 || nearest(hits, e.position, 26) >= 0) return;
    ed.proc.undo.beginNewTransaction(); if (const int b = ed.proc.addBand(0, iman::Type::Bell, (float) jlimit(20., 20000., ed.fOf(e.position.x)), jlimit(-18.f, 18.f, std::round(ed.dbOf(e.position.y))), 1.5f); b >= 0) ed.select(b);
}
void Stage::mouseWheelMove(const MouseEvent&, const MouseWheelDetails& w) { if (ed.selected >= 0 && !ed.melody && !ed.locked) ed.proc.set(ImanProcessor::id(ed.selected, pQ), jlimit(.3f, 20.f, ed.proc.get(ed.selected, pQ) * std::exp(w.deltaY * 1.2f))); }
bool Stage::keyPressed(const KeyPress& k) {
    if (ed.locked) return false;
    if ((k == KeyPress::deleteKey || k == KeyPress::backspaceKey) && ed.selected >= 0) { ed.proc.undo.beginNewTransaction(); ed.proc.set(ImanProcessor::id(ed.selected, pOn), 0); ed.select(-1); return true; }
    if (k == KeyPress::escapeKey && ed.selected >= 0) { ed.select(-1); return true; }
    if (k == KeyPress('z', ModifierKeys::commandModifier, 0)) { ed.proc.undo.undo(); return true; } if (k == KeyPress('z', ModifierKeys::commandModifier | ModifierKeys::shiftModifier, 0)) { ed.proc.undo.redo(); return true; }
    return false; // el resto (espacio incluido) sigue de largo hacia el host
}
