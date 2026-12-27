#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Processor.h"
#include "Metal.h"

struct Look : juce::LookAndFeel_V4 {
    Look();
    juce::Typeface::Ptr title, text, digits;
    juce::Font big(float h) const { return juce::Font(juce::FontOptions(title).withHeight(h)); }
    juce::Font body(float h) const { return juce::Font(juce::FontOptions(text).withHeight(h)); }
    juce::Font number(float h) const { return juce::Font(juce::FontOptions(digits).withPointHeight(h)); }
    juce::Typeface::Ptr getTypefaceForFont(const juce::Font&) override { return text; }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return body(15); }
    juce::Font getPopupMenuFont() override { return body(16); }
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void drawComboBoxTextWhenNothingSelected(juce::Graphics&, juce::ComboBox&, juce::Label&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground(juce::Graphics&, int, int) override;
    void drawPopupMenuItem(juce::Graphics&, const juce::Rectangle<int>&, bool, bool, bool, bool, bool, const juce::String&, const juce::String&, const juce::Drawable*, const juce::Colour*) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawTooltip(juce::Graphics&, const juce::String&, int, int) override;
};

// Un valor: nombre, número y una regla fina. Se arrastra, se gira con la rueda, y un clic permite escribirlo.
class Dial : public juce::Slider {
public:
    Dial(const juce::String& name, const Look&);
    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent&) override;
    bool bipolar = false, inBar = false; juce::String live; // live: lo que se muestra cuando el valor lo decide la nota
private:
    juce::Rectangle<int> valueArea() const { return inBar ? getLocalBounds().withTrimmedLeft(nameW).withTrimmedBottom(6) : getLocalBounds().withTrimmedTop(18).withTrimmedBottom(10); }
    std::pair<juce::String, juce::String> parts(); // número y unidad
    const Look& look; int nameW = 0; std::unique_ptr<juce::TextEditor> box;
};

// Tipo de filtro, dibujado con la forma de su curva.
class Shape : public juce::Button {
public:
    explicit Shape(int t) : Button(typeNames()[t]), kind(t) { setTooltip(typeNames()[t]); }
    void paintButton(juce::Graphics&, bool over, bool down) override;
    const int kind;
};

class ImanEditor;
// Ventana flotante de la banda elegida. El vidrio lo dibuja Metal; acá van los controles. Se mueve arrastrando el fondo.
class Card : public juce::Component {
public:
    explicit Card(ImanEditor&);
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override { drag.startDraggingComponent(this, e); }
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    static constexpr int kW = 372; int fullHeight() const { return dynamic ? 290 : 226; }
    bool pinned = false, dynamic = false;
    juce::ComboBox anchor, channel; juce::OwnedArray<Shape> shapes;
    juce::TextButton soloB { "Sola" }, muteB { "Apagar" }, del { "Borrar" }; juce::ShapeButton close { "Cerrar", juce::Colour(0xffb9a39b), juce::Colours::white, juce::Colours::white };
    Dial freq, gain, q, dyn, thr, att, rel;
private:
    ImanEditor& ed; juce::ComponentDragger drag;
};

// Pantalla de activación: una ventana del mismo vidrio, con el metal vivo detrás.
class Activation : public juce::Component {
public:
    explicit Activation(ImanEditor&);
    void paint(juce::Graphics&) override;
    void resized() override;
    void refresh(); // copia el estado de la licencia a los controles
    static constexpr int kW = 456, kH = 262;
private:
    void submit();
    ImanEditor& ed; juce::TextEditor key; juce::TextButton paste { "Pegar" }, go { "Activar" }, buy { tx("Comprar Imán") }; int shown = -1;
};

class Stage : public juce::Component {
public:
    explicit Stage(ImanEditor& e) : ed(e) { setWantsKeyboardFocus(true); }
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override { hover = -1; }
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed(const juce::KeyPress&) override;
    struct Hit { int id; juce::Point<float> at; };
    std::vector<Hit> hits, marks; int hover = -1;
private:
    void label(juce::Graphics&, const juce::String&, juce::Rectangle<int>, juce::Justification);
    void paintMelody(juce::Graphics&);
    void handle(juce::Graphics&, int band, juce::Point<float>, bool tracked, bool up, bool dim);
    ImanEditor& ed; float startGain = 0, startFreq = 0;
public:
    int dragging = -1; bool moved = false;
};

class ImanEditor : public juce::AudioProcessorEditor {
public:
    explicit ImanEditor(ImanProcessor&);
    ~ImanEditor() override;
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff17100f)); }
    void resized() override;
    void select(int band);
    void showMelody(bool);

    float xOf(double f) const { return (float) (std::log(f / 22.) / std::log(20000. / 22.)) * (float) getWidth(); }
    double fOf(float x) const { return 22. * std::pow(20000. / 22., x / (float) getWidth()); }
    float midY() const { return 56 + (panelTop() - 56) * .50f; }
    float perDb() const { return (panelTop() - 56) * .0195f; }
    float yOf(double db) const { return midY() - (float) db * perDb(); }
    float dbOf(float y) const { return (midY() - y) / perDb(); }
    float panelTop() const { return (float) getHeight() - 84; }
    void placeCard(); void clampCard(); void setLocked(bool);

    ImanProcessor& proc; Look look; Metal metal; Stage stage { *this }; Card card { *this }; Activation activation { *this };
    int selected = -1; bool melody = false, locked = false;
    // estado de la pantalla
    double sr = 48000; float f0 = 0; bool voiced = false, alive = false; juce::String noteName;
    iman::Params params; std::array<float, kBands> shownGain {};
    std::array<float, Metal::kPts> curve {}, level {};
    static constexpr int kCols = 480, kRows = 256, kFft = 4096;
    juce::Image history; std::vector<float> histF0, histSib; int histPos = 0; double lo = 60, hi = 12000;
    int freqsFor(int band, double* fs) const;
private:
    void tick(); void column(); void drawNote(); void updateBandUI();
    juce::ComboBox preset, mode;
    juce::TextButton ab { "A" }, undoB { "Deshacer" }, redoB { "Rehacer" }, viewC { "Curva" }, viewM { tx("Melodía") }, original { "Original" };
    juce::TextButton match { "Igualar" }, side { "Sidechain" };
    Dial firm, force, out;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment; using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment; using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::vector<std::unique_ptr<SA>> bandS, mainS; std::vector<std::unique_ptr<CA>> bandC, mainC; std::vector<std::unique_ptr<BA>> bandB, mainB;
    juce::dsp::FFT fft { 12 }; std::vector<float> ring, work, window; int ringPos = 0, since = 0; std::vector<float> dbs;
    juce::uint32 lastBlocks = 0; double lastAlive = 0, t0 = 0; double unlockAt = 0; float pull = .3f; float noteAlpha = .4f, morph = 0; int lastType = -1, lastAnchor = -1, lastDyn = -1, lastMode = -1;
    juce::TooltipWindow tips { &stage, 600 };
    juce::VBlankAttachment vblank;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ImanEditor)
};
