// Motor en vivo de Imán: seguimiento de nota + ecualizador que se mueve con ella.
// Sin dependencias y sin pedir memoria dentro de process(). No agrega latencia al audio:
// lo que llega tarde es la banda, no el sonido.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <vector>

namespace iman {
constexpr double kPi = 3.14159265358979323846;
inline float dbToGain(float d) { return std::pow(10.f, d * .05f); }

// Filtro de estado variable (TPT). Sigue estable aunque la frecuencia cambie rápido.
struct Svf {
    double g = 0, k = 1, a1 = 1, a2 = 0, a3 = 0, m0 = 1, m1 = 0, m2 = 0;
    struct State { double s1 = 0, s2 = 0; };
    enum Kind { Bell, LowShelf, HighShelf, HighPass, LowPass, Notch, BandPass };
    void set(Kind t, double f, double q, double dB, double sr) {
        const double A = std::pow(10., dB / 40.);
        g = std::tan(kPi * std::clamp(f, 10., sr * .49) / sr);
        k = 1. / q;
        switch (t) {
            case Bell:      k = 1. / (q * A); m0 = 1; m1 = k * (A * A - 1); m2 = 0; break;
            case LowShelf:  g /= std::sqrt(A); m0 = 1; m1 = k * (A - 1); m2 = A * A - 1; break;
            case HighShelf: g *= std::sqrt(A); m0 = A * A; m1 = k * (1 - A) * A; m2 = 1 - A * A; break;
            case HighPass:  m0 = 1; m1 = -k; m2 = -1; break;
            case LowPass:   m0 = 0; m1 = 0; m2 = 1; break;
            case Notch:     m0 = 1; m1 = -k; m2 = 0; break;
            case BandPass:  m0 = 0; m1 = k; m2 = 0; break;
        }
        a1 = 1. / (1. + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    // Ganancia en dB a la frecuencia f, exacta para dibujar la curva.
    double response(double f, double sr) const {
        const std::complex<double> s(0, std::tan(kPi * std::min(f, sr * .4999) / sr) / g);
        return 20 * std::log10(std::abs(m0 + (m1 * s + m2) / (s * s + k * s + 1.)) + 1e-9);
    }
    double tick(double x, State& s) const {
        const double v3 = x - s.s2, v1 = a1 * s.s1 + a2 * v3, v2 = s.s2 + a2 * s.s1 + a3 * v3;
        s.s1 = 2 * v1 - s.s1; s.s2 = 2 * v2 - s.s2;
        return m0 * x + m1 * v1 + m2 * v2;
    }
};

enum class Mode { Voice, Bass, Instrument };

// Autocorrelación normalizada con ventana proporcional al período:
// las notas agudas se enganchan rápido y las graves esperan solo lo necesario.
class PitchTracker {
public:
    void prepare(double sampleRate, Mode m) {
        sr = sampleRate; mode = m;
        dec = std::max(1, (int) std::lround(sr / 12000.)); dr = sr / dec;
        const double lo = m == Mode::Voice ? 70 : m == Mode::Bass ? 28 : 55, hi = m == Mode::Voice ? 1000 : m == Mode::Bass ? 330 : 1500;
        tMin = std::max(3, (int) (dr / hi)); tMax = (int) std::ceil(dr / lo) + 1;
        wMin = (int) (dr * (m == Mode::Bass ? .009 : .008)); len = 2 * tMax + 8 + wMin;
        ring.assign(len, 0.f); x.assign(len, 0.f); e.assign(len + 1, 0.); n.assign(tMax + 2, 0.f);
        lp1.set(Svf::LowPass, m == Mode::Bass ? 900 : 2600, .541, 0, sr); lp2.set(Svf::LowPass, m == Mode::Bass ? 900 : 2600, 1.307, 0, sr);
        hp.set(Svf::HighPass, m == Mode::Bass ? 18 : 45, .707, 0, sr);
        reset();
    }
    void reset() {
        std::fill(ring.begin(), ring.end(), 0.f); s1 = s2 = s3 = {}; w = cnt = hop = agree = away = lost = 0;
        cand = raw = note = 0; isVoiced = false; clarity = 0;
    }
    // Devuelve true cuando hay una medición nueva (cada ~2,7 ms).
    bool push(double in) {
        const double v = lp2.tick(lp1.tick(hp.tick(in, s3), s1), s2);
        if (++cnt < dec) return false;
        cnt = 0; ring[w] = (float) v; w = (w + 1) % len;
        if (++hop < 32) return false;
        hop = 0; analyse(); return true;
    }
    bool voiced() const { return isVoiced; }
    float confidence() const { return clarity; }
    // firmeza 0: sigue el vibrato; 1: se mueve solo cuando cambia la nota. 0 Hz si todavía no oyó ninguna.
    float hz(float firm) const { return raw > 0 ? (float) std::exp2(raw + (note - raw) * firm) : 0.f; }
private:
    float nsdf(int t) const {
        const int W = std::min(std::max(wMin, t + t / 8), len - t), a = len - W; double r = 0;
        const float *p = x.data() + a, *q = p - t;
        for (int i = 0; i < W; ++i) r += p[i] * q[i];
        const double d = e[len] - e[a] + e[len - t] - e[a - t];
        return d > 1e-12 ? (float) (2 * r / d) : 0.f;
    }
    // altura del pico entre muestras: sin esto, las notas agudas caen a la octava de abajo
    float peak(int t) const {
        const float a = n[t - 1], b = n[t], c = n[t + 1], den = a - 2 * b + c;
        return den < 0 ? std::min(1.f, b - .125f * (a - c) * (a - c) / den) : b;
    }
    void analyse() {
        for (int i = 0; i < len; ++i) x[i] = ring[(w + i) % len];
        for (int i = 0; i < len; ++i) e[i + 1] = e[i] + (double) x[i] * x[i];
        const int rw = std::min(len, (int) (dr * .02));
        double f = 0; clarity = 0;
        if ((e[len] - e[len - rw]) / rw > 1e-7) {
            for (int t = tMin - 1; t <= tMax + 1 && t < (int) n.size(); ++t) n[t] = nsdf(t);
            float best = 0; bool dipped = false;
            for (int t = tMin; t <= tMax; ++t) { if (n[t] < .5f) dipped = true; if (dipped && n[t] >= n[t - 1] && n[t] > n[std::min(t + 1, tMax)]) best = std::max(best, peak(t)); }
            dipped = n[tMin - 1] < .5f;
            if (best > (isVoiced ? .72f : .84f))
                for (int t = tMin; t < tMax; ++t) {
                    if (n[t] < .5f) dipped = true;
                    if (dipped && n[t] >= n[t - 1] && n[t] > n[t + 1] && peak(t) > best * .93f) {
                        const double a = n[t - 1], b = n[t], c = n[t + 1], den = a - 2 * b + c;
                        f = std::log2(dr / (t + (den < 0 ? std::clamp(.5 * (a - c) / den, -.5, .5) : 0.))); clarity = (float) b; break;
                    }
                }
        }
        decide(f);
    }
    void decide(double f) {
        const double semi = 1. / 12;
        if (f == 0) { agree = 0; if (++lost > 3) isVoiced = false; return; }
        agree = std::abs(f - cand) < .6 * semi ? agree + 1 : 0; cand = f;
        const double jump = std::abs(f - raw);
        // un salto de octava tiene que insistir más que un cambio de nota normal
        const bool octave = isVoiced && std::abs(jump - std::round(jump)) < semi * .7 && jump > .5;
        const int need = !isVoiced ? 2 : jump < semi * 1.2 ? 0 : octave ? 5 : 2;
        lost = 0;
        if (agree < need) return;
        const bool fresh = !isVoiced || jump > semi * 1.2;
        raw = fresh ? f : raw + (f - raw) * .6; isVoiced = true;
        if (fresh) { note = raw; away = 0; }
        else { away = std::abs(raw - note) > .8 * semi ? away + 1 : 0; note += (raw - note) * (away > 12 ? .3 : .02); }
    }
    double sr = 48000, dr = 12000, raw = 0, note = 0, cand = 0;
    int dec = 4, tMin = 12, tMax = 170, wMin = 96, len = 400, w = 0, cnt = 0, hop = 0, agree = 0, away = 0, lost = 0;
    bool isVoiced = false; float clarity = 0; Mode mode = Mode::Voice;
    Svf lp1, lp2, hp; Svf::State s1, s2, s3;
    std::vector<float> ring, x, n; std::vector<double> e;
};

// Detecta eses y dónde está su centro.
class SibilanceTracker {
public:
    void prepare(double s) { sr = s; hp.set(Svf::HighPass, 4500, .707, 0, sr); up = 1 - std::exp(-1 / (.002 * sr)); dn = 1 - std::exp(-1 / (.02 * sr)); reset(); }
    void reset() { st = {}; all = hf = df = p = 0; f = 7000; }
    void push(double x) {
        const double h = hp.tick(x, st), d = h - p; p = h;
        auto go = [&](double& a, double v) { a += (v - a) * (v > a ? up : dn); };
        go(all, x * x); hf += (h * h - hf) * up; df += (d * d - df) * up;
    }
    void update() { if (amount() > .3) f += (sr / kPi * std::asin(std::sqrt(std::clamp(df / (4 * hf), 0., 1.))) - f) * .1; }
    double amount() const { return all > 1e-6 ? std::clamp((hf / all - .25) / .3, 0., 1.) : 0; }
    double hz() const { return std::clamp(f, 4500., 12000.); }
private:
    double sr = 48000, up = 0, dn = 0, all = 0, hf = 0, df = 0, p = 0, f = 7000; Svf hp; Svf::State st;
};

enum class Type { Bell, LowShelf, HighShelf, LowCut, HighCut, Notch, Tilt };
enum class Anchor { Fixed, Harmonic, Even, Odd, Upper, Sibilance };
enum class Channel { Stereo, Mid, Side };

struct Band {
    bool on = false; Type type = Type::Bell; Anchor anchor = Anchor::Fixed; int harmonic = 1; Channel channel = Channel::Stereo;
    float freq = 1000, gain = 0, q = 1, dynRange = 0, threshold = -30, attackMs = 5, releaseMs = 120;
};
// Frecuencias de una banda para una fundamental dada. Devuelve cuántos filtros usa.
inline int bandFreqs(const Band& q, double f0, double sibHz, double* fs) {
    int n = 0;
    switch (q.anchor) {
        case Anchor::Fixed: fs[n++] = q.freq; break;
        case Anchor::Sibilance: fs[n++] = sibHz; break;
        case Anchor::Harmonic: fs[n++] = f0 * q.harmonic; break;
        case Anchor::Even: for (int h = 2; h <= 12; h += 2) fs[n++] = f0 * h; break;
        case Anchor::Odd: for (int h = 3; h <= 13; h += 2) fs[n++] = f0 * h; break;
        case Anchor::Upper: for (int h = 5; h <= 12; ++h) fs[n++] = f0 * h; break;
    }
    if (q.type == Type::Tilt) { fs[1] = fs[0]; n = 2; }
    return n;
}
inline void design(Svf& s, const Band& q, int j, double f, double g, double sr) {
    using K = Svf::Kind; const double G = f < sr * .45 ? std::clamp(g, -30., 30.) : 0;
    switch (q.type) {
        case Type::Bell: s.set(K::Bell, f, q.q, G, sr); break;
        case Type::LowShelf: s.set(K::LowShelf, f, .7071, G, sr); break;
        case Type::HighShelf: s.set(K::HighShelf, f, .7071, G, sr); break;
        case Type::LowCut: s.set(K::HighPass, f, q.q, 0, sr); break;
        case Type::HighCut: s.set(K::LowPass, f, q.q, 0, sr); break;
        case Type::Notch: s.set(K::Notch, f, q.q, 0, sr); break;
        case Type::Tilt: s.set(j ? K::HighShelf : K::LowShelf, f, .7071, j ? G / 2 : -G / 2, sr); break;
    }
}
struct Params { std::array<Band, 16> bands; float firmness = .5f, force = 1, outputDb = 0; int solo = -1; bool matchLoudness = false; Mode mode = Mode::Voice; };

class Engine {
public:
    static constexpr int kSlots = 8, kStep = 16;
    void prepare(double s) {
        sr = s; for (int m = 0; m < 3; ++m) trackers[m].prepare(sr, (Mode) m);
        sib.prepare(sr); wSh.set(Svf::HighShelf, 1500, .707, 4, sr); wHp.set(Svf::HighPass, 38, .5, 0, sr); soloF.set(Svf::BandPass, 1000, 1.5, 0, sr); cL = 1 - std::exp(-1 / (1.5 * sr)); glide = 1 - std::exp(-kStep / (.004 * sr)); reset();
    }
    void reset() { for (auto& t : trackers) t.reset(); sib.reset(); for (auto& b : v) b = {}; step = 0; out = -1; eIn = eOut = inst = 0; soloM = soloS = {}; for (int i = 0; i < 4; ++i) lsh[i] = lhp[i] = {}; }
    // Llamar desde el hilo de audio. La interfaz debe pasar los parámetros sin bloquearlo.
    void setParams(const Params& n) {
        if (n.matchLoudness != p.matchLoudness) eIn = eOut = inst = 0;
        if (n.mode != p.mode) trackers[(int) n.mode].reset();
        for (int i = 0; i < 16; ++i) { const auto &a = n.bands[i], &b = p.bands[i]; if (a.on != b.on || a.type != b.type || a.anchor != b.anchor || a.channel != b.channel) v[i] = {}; }
        p = n;
    }
    const PitchTracker& pitch() const { return trackers[(int) p.mode]; }
    const SibilanceTracker& sibilance() const { return sib; }
    float bandDyn(int i) const { return (float) v[i].dyn; }
    float bandHz(int i) const { return (float) std::exp2(v[i].lf[0]); }
    // key: entrada externa opcional para el seguimiento (sidechain).
    void process(float* L, float* R, int n, const float* key = nullptr) {
        auto& t = trackers[(int) p.mode];
        for (int i = 0; i < n; ++i) {
            const double l = L[i], r = R ? R[i] : l; double M = .5 * (l + r), S = .5 * (l - r);
            const double k = key ? key[i] : M; t.push(k); sib.push(M);
            for (int b = 0; b < 16; ++b) if (p.bands[b].on && p.bands[b].dynRange != 0) detect(b, M, S);
            if (step == 0) update();
            step = (step + 1) % kStep;
            for (int b = 0; b < 16; ++b) {
                auto& z = v[b]; if (!p.bands[b].on) continue;
                for (int j = 0; j < z.used; ++j) {
                    if (p.bands[b].channel != Channel::Side) M = z.f[j].tick(M, z.sm[j]);
                    if (p.bands[b].channel != Channel::Mid && R) S = z.f[j].tick(S, z.ss[j]);
                }
            }
            if (p.matchLoudness) loud(.5 * (l + r), .5 * (l - r), M, S);
            if (p.solo >= 0) { M = soloF.tick(M, soloM); S = soloF.tick(S, soloS); }
            L[i] = (float) ((M + S) * out); if (R) R[i] = (float) ((M - S) * out);
        }
    }
private:
    // Igualar volumen: compara la energía de entrada y salida, pesada como el oído, y corrige despacio.
    void loud(double m0, double s0, double m1, double s1) {
        const double in[4] = {m0, s0, m1, s1}; double e[2] = {};
        for (int i = 0; i < 4; ++i) { const double y = wHp.tick(wSh.tick(in[i], lsh[i]), lhp[i]); e[i / 2] += y * y; }
        inst += (e[0] - inst) * .0005;
        if (inst > 1e-6) { eIn += (e[0] - eIn) * cL; eOut += (e[1] - eOut) * cL; }
    }
    struct Voice { std::array<Svf, kSlots> f; std::array<Svf::State, kSlots> sm, ss; std::array<double, kSlots> lf{}; Svf det; Svf::State ds; double env = 0, g = 0, dyn = 0; int used = 0; bool ready = false; };
    void detect(int b, double M, double S) {
        auto& z = v[b]; const auto& q = p.bands[b]; const double x = std::abs(z.det.tick(q.channel == Channel::Side ? S : M, z.ds));
        const double c = 1 - std::exp(-1 / ((x > z.env ? q.attackMs : q.releaseMs) * .001 * sr)); z.env += (x - z.env) * c;
    }
    void update() {
        sib.update(); double tgt = dbToGain(p.outputDb);
        if (p.matchLoudness && eIn > 1e-9 && eOut > 1e-12) tgt *= std::clamp(std::sqrt(eIn / eOut), .125, 8.); out = out < 0 ? tgt : out + (tgt - out) * glide;
        const double f0 = pitch().hz(p.firmness);
        for (int b = 0; b < 16; ++b) {
            const auto& q = p.bands[b]; auto& z = v[b]; if (!q.on) continue;
            double fs[kSlots] = {}; const int n = bandFreqs(q, f0, sib.hz(), fs); double g = q.gain * p.force;
            if (q.anchor == Anchor::Sibilance) g *= sib.amount();
            // antes de oír la primera nota, la banda imantada no hace nada
            const bool idle = fs[0] <= 0; if (idle) { z.used = 0; z.ready = false; continue; }
            z.dyn = q.dynRange != 0 ? q.dynRange * p.force * std::clamp((20 * std::log10(z.env * 1.57 + 1e-9) - q.threshold) / 12, 0., 1.) : 0; g += z.dyn;
            const bool first = !z.ready; z.g = first && q.anchor == Anchor::Fixed ? g : z.g + (g - z.g) * glide;
            for (int j = 0; j < n; ++j) {
                const double lf = std::log2(std::max(10., fs[j])); z.lf[j] = first ? lf : z.lf[j] + (lf - z.lf[j]) * glide;
                design(z.f[j], q, j, std::exp2(z.lf[j]), z.g, sr);
            }
            z.used = n; z.ready = true;
            if (p.solo == b) soloF.set(Svf::BandPass, std::exp2(z.lf[0]), std::max(1.5f, q.q), 0, sr);
            if (q.dynRange != 0) z.det.set(Svf::BandPass, std::exp2(z.lf[0]), std::max(1.f, q.q), 0, sr);
        }
    }
    double sr = 48000, glide = 0, out = -1; int step = 0; Params p;
    std::array<PitchTracker, 3> trackers; SibilanceTracker sib; std::array<Voice, 16> v;
    Svf wSh, wHp, soloF; Svf::State lsh[4], lhp[4], soloM, soloS; double eIn = 0, eOut = 0, inst = 0, cL = 0;
};
} // namespace iman
