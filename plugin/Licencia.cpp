#include "Licencia.h"
#include <juce_cryptography/juce_cryptography.h>
using namespace juce;

static const char* const kProduct = "Fu6ViBu28DBpRWSAJTP85g=="; // Imán en Gumroad

License::License(const File& f) : Thread("Imán: activación"), file(f) { ask = [this](const String& k, bool c) { return gumroad(k, c); }; load(); }
License::~License() { signalThreadShouldExit(); { const ScopedLock l(webLock); if (web != nullptr) web->cancel(); } stopThread(20000); }

File License::defaultFile() { return File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Phone Studio").getChildFile("Iman").getChildFile("licencia.txt"); }

static String machine() {
   #if JUCE_WINDOWS // no cambia al actualizar la BIOS ni al cambiar piezas, así no se gastan activaciones
    if (const auto g = WindowsRegistry::getValue("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Cryptography\\MachineGuid"); g.isNotEmpty()) return g;
   #endif
    return SystemStats::getUniqueDeviceID();
}
String License::sign(const String& key) { return SHA256(("iman|" + key + "|" + machine() + "|phone-studio").toUTF8()).toHexString(); }

bool License::load() {
    if (active) return true;
    StringArray l; l.addLines(file.loadFileAsString());
    if (l.size() >= 2 && l[0].isNotEmpty() && l[1] == sign(l[0])) active = true;
    return active;
}

void License::activate(const String& k) {
    if (status == working || active) return;
    const auto key = k.removeCharacters(" \t\r\n").toUpperCase(); if (key.isEmpty()) { status = empty; return; }
    stopThread(1000); pending = key; status = working; startThread();
}
void License::run() { const auto s = check(pending); if (threadShouldExit()) return; if (s == done) active = true; status = s; }

License::Status License::check(const String& key) {
    // Antes de gastar un equipo: que la activación se pueda guardar y que la clave sirva.
    const auto dir = file.getParentDirectory(); if (dir.createDirectory().failed() || !dir.hasWriteAccess()) return cannotSave;
    for (const bool count : { false, true }) {
        const auto r = ask(key, count); const auto j = JSON::parse(r.body);
        if (r.code == 0 || r.code >= 500 || !j.isObject()) return offline;
        if (!j["success"]) return j["message"].toString().contains("does not exist") ? unknownKey : revoked;
        const auto p = j["purchase"]; if (p["refunded"] || p["chargebacked"] || (p["disputed"] && !p["dispute_won"])) return revoked;
        if (!count && (int) j["uses"] >= kSeats * jmax(1, (int) p["quantity"])) return noSeats;
    }
    return file.replaceWithText(key + "\n" + sign(key) + "\n") ? done : cannotSave;
}

License::Reply License::gumroad(const String& key, bool count) {
    const auto url = URL("https://api.gumroad.com/v2/licenses/verify").withParameter("product_id", kProduct).withParameter("license_key", key).withParameter("increment_uses_count", count ? "true" : "false");
    WebInputStream s(url, true); s.withConnectionTimeout(12000);
    { const ScopedLock l(webLock); if (threadShouldExit()) return {}; web = &s; }
    Reply r; if (s.connect(nullptr)) { r.body = s.readEntireStreamAsString(); r.code = s.getStatusCode(); }
    { const ScopedLock l(webLock); web = nullptr; } return r;
}

String License::message(Status s) {
    auto t = [](const char* u) { return String::fromUTF8(u); };
    switch (s) {
        case working: return t("Verificando la clave…");
        case done: return t("Listo. Imán quedó activado en este equipo.");
        case empty: return t("Primero pegá tu clave.");
        case unknownKey: return t("Esa clave no es de Imán. Fijate que esté completa.");
        case revoked: return t("Esta clave ya no está activa. Escribime al mail que figura en tu recibo.");
        case noSeats: return t("Esta clave ya se usó en 3 equipos. Escribime al mail que figura en tu recibo y la libero.");
        case offline: return t("No pude conectarme con Gumroad. Revisá internet y probá de nuevo.");
        case cannotSave: return t("No pude guardar la activación en este equipo. Revisá los permisos de tu carpeta AppData.");
        default: return {};
    }
}
