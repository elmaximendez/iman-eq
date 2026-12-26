// Pruebas del motor. Termina con código 1 si algo falla.
#include "Iman.h"
#include <chrono>
#include <cstdio>
#include <random>
using namespace iman; using V = std::vector<float>;
static int bad = 0; static void ok(bool c, const char* s) { std::printf("%s  %s\n", c ? "OK  " : "MAL ", s); bad += !c; }
static double cents(double a, double b) { return 1200 * std::log2(a / b); }
static double med(std::vector<double> v, double q = .5) { if (v.empty()) return NAN; std::sort(v.begin(), v.end()); return v[(size_t) (q * (v.size() - 1))]; }
struct Sig { V x; std::vector<double> f; };
static Sig tone(double sr, double f0, double dur, int kind, double snr, unsigned seed, double sil = .15) {
    std::mt19937 r(seed); std::normal_distribution<double> N(0, 1); Sig s; int a = sil * sr, n = a + dur * sr; s.x.assign(n, 0); s.f.assign(n, 0); double ph = 0;
    for (int i = a; i < n; ++i) { double t = (i - a) / sr, f = f0, y = 0;
        if (kind < 3) f *= 1 + .012 * std::min(1., t * 2) * std::sin(2 * kPi * 5.4 * t); // voz con vibrato
        else if (kind == 4) f *= 1 + 1.5 * std::exp(-t / .018);                          // 808 con caída de tono
        ph += 2 * kPi * f / sr;
        if (kind < 3) { for (int h = 1; h <= 20 && h * f < 9000; ++h) { double A = 1. / h; if (kind == 1 && h == 1) A = .12; if (kind == 2 && h == 2) A = 2; y += A * std::sin(h * ph + h * h * .7); } y *= .15 * std::min(1., t / .02); }
        else y = .5 * std::tanh(1.8 * std::sin(ph)) * std::exp(-t / .9) * std::min(1., t / .002);
        s.x[i] = y; s.f[i] = f; }
    double p = 0; for (float v : s.x) p += v * v; p = std::sqrt(p / (n - a)) * dbToGain(-snr); for (auto& v : s.x) v += p * N(r);
    return s; }
static void track(const char* name, double sr, Mode m, std::vector<double> notes, std::vector<int> kinds, double snr, double maxMs, double maxBad) {
    std::vector<double> lock, err; int fr = 0, oct = 0, gross = 0, miss = 0, never = 0; unsigned seed = 1;
    for (double f0 : notes) for (int k : kinds) { auto s = tone(sr, f0, .9, k, snr, seed++); PitchTracker t; t.prepare(sr, m); int a = .15 * sr, good = 0; double at = -1;
        for (int i = 0; i < (int) s.x.size(); ++i) { if (!t.push(s.x[i]) || i < a) continue; double c = t.voiced() ? cents(t.hz(0), s.f[i]) : 9999;
            if (at < 0) { good = std::abs(c) < 50 ? good + 1 : 0; if (good >= 8) at = (i - 7. * 32 * std::lround(sr / 12000)-a) / sr * 1000; }
            if (i > a + .15 * sr) { ++fr; if (!t.voiced()) ++miss; else if (std::abs(c) > 100) { ++gross; if (std::abs(std::abs(c) - 1200) < 100 || std::abs(std::abs(c) - 2400) < 100) ++oct; } else err.push_back(std::abs(c)); } }
        if (at < 0) ++never; else lock.push_back(at); }
    double g = 100. * gross / fr; std::printf("\n%s @%g kHz, ruido %g dB abajo\n  engancha: mediana %.0f ms, p95 %.0f ms, sin enganchar %d\n  error mediano %.1f cents | octava %.2f %% | otro error %.2f %% | sin nota %.2f %%\n", name, sr / 1000, snr, med(lock), med(lock, .95), never, med(err), 100. * oct / fr, g - 100. * oct / fr, 100. * miss / fr);
    ok(!never && med(lock, .95) < maxMs, "engancha a tiempo"); ok(g < maxBad, "casi sin errores de nota"); }
static double level(Engine& e, double sr, double f) { V l(sr * .6), r; for (size_t i = 0; i < l.size(); ++i) l[i] = .1 * std::sin(2 * kPi * f * i / sr); r = l; e.process(l.data(), r.data(), l.size()); double s = 0, c = 0; size_t a = l.size() / 2, n = l.size() - a; for (size_t i = a; i < l.size(); ++i) { s += l[i] * std::sin(2 * kPi * f * i / sr); c += l[i] * std::cos(2 * kPi * f * i / sr); } return 20 * std::log10(2 * std::sqrt(s * s + c * c) / n / .1); }
int main() {
    std::vector<double> voz, bajo; for (int m = 40; m <= 81; m += 2) voz.push_back(440 * std::exp2((m - 69) / 12.)); for (int m = 24; m <= 48; m += 2) bajo.push_back(440 * std::exp2((m - 69) / 12.));
    for (double sr : {44100., 48000., 96000.}) track("Voz (normal, fundamental débil, 2do armónico fuerte)", sr, Mode::Voice, voz, {0, 1, 2}, 40, 60, 1);
    track("Voz con ruido", 48000, Mode::Voice, voz, {0, 1, 2}, 15, 90, 2);
    track("808 sin caída", 48000, Mode::Bass, bajo, {3}, 50, 110, 1);
    track("808 con caída de tono", 48000, Mode::Bass, bajo, {4}, 50, 160, 1);
    std::printf("\nEcualizador\n"); const double sr = 48000;
    { Engine e; e.prepare(sr); Params p; e.setParams(p); auto s = tone(sr, 200, .5, 0, 40, 3); V l = s.x, r = s.x; for (auto& v : r) v *= .5f; V l0 = l, r0 = r; e.process(l.data(), r.data(), l.size()); double d = 0; for (size_t i = 0; i < l.size(); ++i) d = std::max({d, (double) std::abs(l[i] - l0[i]), (double) std::abs(r[i] - r0[i])}); ok(d < 1e-6, "sin bandas, sale lo mismo que entra"); }
    { auto one = [&](Band b, double f) { Engine e; e.prepare(sr); Params p; b.on = true; p.bands[0] = b; e.setParams(p); return level(e, sr, f); }; Band b; b.freq = 1000; b.gain = 6; b.q = 2;
      ok(std::abs(one(b, 1000) - 6) < .05, "campana +6 dB en su centro"); ok(std::abs(one(b, 60)) < .1, "campana no toca lejos"); b.gain = -9; ok(std::abs(one(b, 1000) + 9) < .05, "campana -9 dB");
      b.type = Type::LowShelf; b.gain = 6; ok(std::abs(one(b, 40) - 6) < .1 && std::abs(one(b, 15000)) < .1, "shelf grave"); b.type = Type::HighShelf; ok(std::abs(one(b, 15000) - 6) < .1 && std::abs(one(b, 40)) < .1, "shelf agudo");
      b.type = Type::LowCut; b.q = .7071; ok(std::abs(one(b, 1000) + 3) < .1 && std::abs(one(b, 250) + 24) < .6, "corte grave 12 dB/oct"); b.type = Type::Notch; ok(one(b, 1000) < -50, "notch"); b.type = Type::Tilt; ok(std::abs(one(b, 30) + 3) < .15 && std::abs(one(b, 16000) - 3) < .15, "inclinación");
      Band d; d.freq = 1000; d.q = 1; d.dynRange = -8; d.threshold = -50; ok(std::abs(one(d, 1000) + 8) < .2, "banda dinámica actúa arriba del umbral"); d.threshold = 0; ok(std::abs(one(d, 1000)) < .05, "banda dinámica quieta abajo del umbral");
      Band m; m.freq = 1000; m.gain = 12; m.channel = Channel::Side; ok(std::abs(one(m, 1000)) < .01, "costados no toca señal centrada"); }
    { Band b; b.freq = 900; b.gain = 7; b.q = 3; double w = 0; for (int t = 0; t < 6; ++t) { b.type = (Type) t; for (double f : {200., 700., 1200., 9000.}) { Engine e; e.prepare(sr); Params p; b.on = true; p.bands[0] = b; e.setParams(p); Svf s; design(s, b, 0, b.freq, b.gain, sr); w = std::max(w, std::abs(level(e, sr, f) - s.response(f, sr))); } } std::printf("  diferencia entre la curva dibujada y el sonido: %.3f dB\n", w); ok(w < .1, "la curva dibujada es la que suena"); }
    { Engine e; e.prepare(sr); Params p; p.matchLoudness = true; auto& b = p.bands[0]; b.on = true; b.freq = 500; b.gain = 12; b.q = .7f; e.setParams(p); auto s = tone(sr, 200, 8, 0, 60, 3, 0); V l = s.x, r = l; e.process(l.data(), r.data(), l.size()); double a = 0, c = 0; for (size_t i = l.size() / 2; i < l.size(); ++i) { a += s.x[i] * s.x[i]; c += l[i] * l[i]; } double d = 10 * std::log10(c / a); std::printf("  igualar volumen, con +12 dB en medios: %.1f dB\n", d); ok(std::abs(d) < 2, "igualar volumen"); }
    { Engine e; e.prepare(sr); Params p; Band b; b.on = true; b.anchor = Anchor::Harmonic; b.harmonic = 3; b.q = 4; b.gain = -12; p.bands[0] = b; p.firmness = 0; e.setParams(p); double worst = 0; for (double f0 : {150., 300., 220.}) { auto s = tone(sr, f0, .5, 0, 60, 7, 0); V l = s.x, r = l; e.process(l.data(), r.data(), l.size()); worst = std::max(worst, std::abs(cents(e.bandHz(0), 3 * s.f.back()))); } std::printf("  desvío de la banda en el 3er armónico: %.0f cents\n", worst); ok(worst < 50, "la banda cambia de nota con la melodía"); }
    { auto run = [&](int blk) { Engine e; e.prepare(sr); Params p; for (int i = 0; i < 16; ++i) { auto& b = p.bands[i]; b.on = true; b.anchor = (Anchor) (i % 6); b.harmonic = 1 + i % 4; b.type = i % 6 == 0 ? (Type) (i / 6 * 2) : Type::Bell; b.gain = i % 2 ? 12 : -12; b.q = 8; b.dynRange = i % 3 ? 0 : -6; } p.force = 1; e.setParams(p); V L; std::mt19937 r(1); for (int k = 0; k < 14; ++k) { auto s = tone(sr, 90 + r() % 600, .15, k % 3, 25, k, .02); L.insert(L.end(), s.x.begin(), s.x.end()); } V R = L; for (size_t i = 0; i < L.size(); i += blk) e.process(&L[i], &R[i], std::min<size_t>(blk, L.size() - i)); return L; };
      auto a = run(64), b = run(777); float pk = 0; bool fin = true; for (float v : a) { fin &= std::isfinite(v); pk = std::max(pk, std::abs(v)); } std::printf("  pico con 16 bandas saltando: %.2f\n", pk); ok(fin && pk < 20, "estable con 16 bandas moviéndose"); ok(a == b, "igual con cualquier tamaño de buffer"); }
    { for (int n : {5, 16}) for (Mode md : {Mode::Voice, Mode::Bass}) { Engine e; e.prepare(sr); Params p; p.mode = md; for (int i = 0; i < n; ++i) { auto& b = p.bands[i]; b.on = true; b.anchor = Anchor::Harmonic; b.harmonic = i % 12 + 1; b.gain = 3; } e.setParams(p); auto s = tone(sr, md == Mode::Bass ? 50 : 200, 10, 0, 40, 1); V r = s.x; auto t = std::chrono::steady_clock::now(); for (size_t i = 0; i + 256 <= r.size(); i += 256) e.process(&s.x[i], &r[i], 256); double c = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() / 10.15 * 100; std::printf("  CPU %s, %d bandas: %.2f %% de un núcleo\n", md == Mode::Bass ? "bajo" : "voz", n, c); ok(c < 10, "CPU razonable"); } }
    std::printf("\n%s\n", bad ? "HAY FALLAS" : "TODO OK"); return bad != 0; }
