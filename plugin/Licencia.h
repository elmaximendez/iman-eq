#pragma once
#include <juce_events/juce_events.h>

// Activación con la clave que Gumroad genera por compra. Se conecta una sola vez; después alcanza con el archivo guardado en este equipo.
// Una sola instancia por proceso, compartida por todos los Imán del proyecto (SharedResourcePointer).
class License : private juce::Thread {
public:
    static constexpr int kSeats = 3; // equipos por clave
    enum Status { idle, working, done, empty, unknownKey, revoked, noSeats, offline, cannotSave };
    struct Reply { int code = 0; juce::String body; }; // code 0: no hubo conexión

    License() : License(defaultFile()) {}
    explicit License(const juce::File&);
    ~License() override;

    void activate(const juce::String& key); // vuelve enseguida; el resultado queda en status
    bool load();                            // lee la activación guardada, sin internet
    static juce::String message(Status);
    static const char* shop() { return "https://melodist4284.gumroad.com/l/iman"; }

    std::atomic<bool> active { false };     // la lee el hilo de audio
    std::atomic<Status> status { idle };
    std::function<Reply(const juce::String& key, bool count)> ask; // por defecto, Gumroad; las pruebas ponen otra

private:
    static juce::File defaultFile();
    static juce::String sign(const juce::String& key);
    void run() override;
    Status check(const juce::String& key);
    Reply gumroad(const juce::String& key, bool count);
    juce::File file; juce::String pending;
    juce::CriticalSection webLock; juce::WebInputStream* web = nullptr;
};
