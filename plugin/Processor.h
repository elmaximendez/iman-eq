#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Iman.h"
#include "Licencia.h"

inline juce::String tx(const char* utf8) { return juce::String::fromUTF8(utf8); }

// Un parámetro por dato de cada banda, en este orden.
enum BandParam { pOn, pType, pAnchor, pChannel, pFreq, pGain, pQ, pDyn, pThr, pAtt, pRel, pMute, numBandParams };
constexpr int kBands = 16;

struct PresetBand { iman::Type type; int anchor; float freq, gain, q, dyn = 0, thr = -30; };
struct Preset { const char* name; int mode; float firm; std::vector<PresetBand> bands; };
const std::vector<Preset>& presets();
const juce::StringArray& anchorNames();
const juce::StringArray& typeNames();
const juce::StringArray& channelNames();
juce::String fmtHz(double);
juce::String fmtDb(double);

class ImanProcessor : public juce::AudioProcessor {
public:
    ImanProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Iman"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Inicial"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("bypass"); }

    static juce::String id(int band, BandParam);
    float get(int band, BandParam p) const { return bandValues[(size_t) band][p]->load(); }
    float get(const char* name) const { return state.getRawParameterValue(name)->load(); }
    void set(const juce::String& paramId, float plainValue); // con gesto, para que el host lo grabe
    iman::Params readParams() const;
    void loadPreset(int);
    void swapAB();
    int addBand(int anchor, iman::Type, float freq, float gain, float q); // -1 si no hay lugar

    juce::SharedResourcePointer<License> license; // sin activar, el audio pasa sin cambios
    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState state;
    juce::ValueTree other;
    bool slotB = false;
    int uiW = 1120, uiH = 720;
    std::atomic<int> solo { -1 };

    // Lo que la pantalla lee del hilo de audio.
    struct Live { std::atomic<float> f0 { 0 }, sibHz { 7000 }, sibAmount { 0 }; std::atomic<bool> voiced { false }; std::atomic<juce::uint32> blocks { 0 }; std::array<std::atomic<float>, kBands> dyn {}; } live;
    juce::AbstractFifo fifo { 1 << 15 };
    std::vector<float> scope = std::vector<float>(1 << 15);

private:
    bool dryOnly() const { return bypass->load() > .5f || !license->active; }
    std::array<std::array<std::atomic<float>*, numBandParams>, kBands> bandValues;
    std::atomic<float>*firm, *force, *outDb, *mode, *match, *side, *bypass;
    iman::Engine engine;
    juce::AudioBuffer<float> dry;
    std::vector<float> key;
    juce::SmoothedValue<float> wet;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ImanProcessor)
};
