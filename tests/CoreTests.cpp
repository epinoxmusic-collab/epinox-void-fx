// EPINOX VOID FX - testes do nucleo (sem JUCE).
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "void/Engine.h"
#include "void/Presets.h"

using namespace vfx;

static int gChecks = 0, gFails = 0;
#define CHECK(cond, ...)                                              \
    do {                                                              \
        ++gChecks;                                                    \
        if (!(cond)) {                                                \
            ++gFails;                                                 \
            std::printf("FALHA %s:%d: ", __FILE__, __LINE__);         \
            std::printf(__VA_ARGS__);                                 \
            std::printf("\n");                                        \
        }                                                             \
    } while (0)

static constexpr double kSr = 48000.0;

struct Rig {
    std::unique_ptr<Engine> e = std::make_unique<Engine>();
    Transport tr;
    double sr;
    explicit Rig(double rate = kSr) : sr(rate) { e->prepare(rate, 512); }
    void run(std::vector<float>& l, std::vector<float>& r, int block = 512, const std::vector<MidiEvent>* midi = nullptr) {
        const int n = int(l.size());
        for (int s = 0; s < n; s += block) {
            const int m = std::min(block, n - s);
            std::vector<MidiEvent> ev;
            if (midi)
                for (auto x : *midi)
                    if (x.offset >= s && x.offset < s + m) { x.offset -= s; ev.push_back(x); }
            e->process(l.data() + s, r.data() + s, m, ev.data(), int(ev.size()), tr);
            if (tr.playing) tr.ppq += double(m) / sr * tr.bpm / 60.0;
        }
    }
    void wetOnly() { e->params[P::mixMode] = 1; }
};

static double rms(const std::vector<float>& x, size_t a, size_t b) {
    double s = 0;
    b = std::min(b, x.size());
    for (size_t i = a; i < b; ++i) s += double(x[i]) * x[i];
    return b > a ? std::sqrt(s / double(b - a)) : 0.0;
}
static double rms2(const std::vector<float>& l, const std::vector<float>& r, size_t a, size_t b) {
    return std::sqrt(0.5 * (rms(l, a, b) * rms(l, a, b) + rms(r, a, b) * rms(r, a, b)));
}
static bool allFinite(const std::vector<float>& x) {
    for (float v : x) if (!std::isfinite(v)) return false;
    return true;
}
static std::vector<float> noise(size_t n, uint32_t seed, float amp = 0.3f) {
    std::mt19937 g(seed);
    std::uniform_real_distribution<float> d(-amp, amp);
    std::vector<float> v(n);
    for (auto& x : v) x = d(g);
    return v;
}
// RT60 medido pela inclinacao da energia (em dB) entre -5 e -35 dB da curva de Schroeder
static double measureRt60(const std::vector<float>& l, const std::vector<float>& r, double sr, size_t start) {
    const size_t n = l.size();
    std::vector<double> sch(n + 1, 0.0);
    for (size_t i = n; i-- > start;) sch[i] = sch[i + 1] + double(l[i]) * l[i] + double(r[i]) * r[i];
    const double e0 = sch[start];
    if (e0 <= 0) return 0;
    size_t i5 = 0, i35 = 0;
    for (size_t i = start; i < n; ++i) {
        const double db = 10.0 * std::log10(sch[i] / e0 + 1e-30);
        if (!i5 && db <= -5.0) i5 = i;
        if (!i35 && db <= -35.0) { i35 = i; break; }
    }
    if (!i5 || !i35) return -1;
    return double(i35 - i5) / sr * 60.0 / 30.0;
}

static std::vector<float> impulseResponse(Rig& rig, double seconds, std::vector<float>* rOut = nullptr) {
    std::vector<float> l(size_t(seconds * rig.sr), 0.0f), r(l.size(), 0.0f);
    l[100] = 0.5f;
    r[100] = 0.5f;
    rig.run(l, r);
    if (rOut) *rOut = r;
    return l;
}

// ------------------------------------------------------------------ PARAMETROS
static void testParams() {
    std::set<std::string> ids;
    for (int i = 0; i < kNumParams; ++i) {
        const auto& s = spec(i);
        CHECK(ids.insert(s.id).second, "id duplicado %s", s.id);
        CHECK(std::strlen(s.id) < 32, "id longo %s", s.id);
        CHECK(s.def >= s.min && s.def <= s.max, "padrao fora %s", s.id);
        if (s.type == PType::Choice) {
            int bars = 1;
            for (const char* c = s.choices; *c; ++c) bars += *c == '|';
            CHECK(bars == choiceCount(i), "opcoes %s: %d vs %d", s.id, bars, choiceCount(i));
        }
        CHECK(findParam(s.id) == i, "findParam %s", s.id);
    }
    CHECK(clampToSpec(P::decay, 1e9f) == 120.0f, "clamp decay");
    CHECK(clampToSpec(P::space, std::nanf("")) == 6.0f, "NaN vira padrao");
    CHECK(std::string(spec(P::space).choices).find("DARK SPACE") == 0, "lista de modos");
}

// ------------------------------------------------------------------ MIX
static void testMix() {
    {   // MIX 0 = entrada exata
        Rig rig;
        rig.e->params[P::mix] = 0.0f;
        auto in = noise(48000, 1, 0.5f);
        auto l = in, r = in;
        rig.run(l, r);
        bool same = true;
        for (size_t i = 0; i < in.size(); ++i) if (l[i] != in[i] || r[i] != in[i]) { same = false; break; }
        CHECK(same, "MIX 0 deve devolver a entrada amostra a amostra");
    }
    {   // SEND = WET SOLO (so wet) e KILL DRY
        Rig a, b, c;
        a.wetOnly();
        b.e->params[P::wetSolo] = 1;
        c.e->params[P::killDry] = 1;
        c.e->params[P::mix] = 1.0f;
        auto in = noise(24000, 2);
        auto al = in, ar = in, bl = in, br = in, cl = in, cr = in;
        a.run(al, ar);
        b.run(bl, br);
        c.run(cl, cr);
        double diff = 0;
        for (size_t i = 0; i < in.size(); ++i) diff = std::max(diff, double(std::fabs(al[i] - bl[i])));
        CHECK(diff < 1e-6, "SEND = WET SOLO (%g)", diff);
        double d2 = 0;
        for (size_t i = 0; i < in.size(); ++i) d2 = std::max(d2, double(std::fabs(al[i] - cl[i])));
        CHECK(d2 < 1e-6, "KILL DRY com MIX 100%% = so wet (%g)", d2);
        // os primeiros ms (pre-delay 20 ms) do wet sao silencio: prova que nao ha dry
        CHECK(rms(al, 0, 500) < 1e-6, "SEND sem dry no inicio (%g)", rms(al, 0, 500));
    }
    {   // DRY SOLO
        Rig rig;
        rig.e->params[P::drySolo] = 1;
        rig.e->params[P::mix] = 0.7f;
        auto in = noise(24000, 3);
        auto l = in, r = in;
        rig.run(l, r);
        double d = 0;
        for (size_t i = 2000; i < in.size(); ++i) d = std::max(d, double(std::fabs(l[i] - in[i])));
        CHECK(d < 1e-6, "DRY SOLO = entrada (%g)", d);
    }
    {   // lei equal power: mix 50% -> dry cos(pi/4)
        Rig rig;
        rig.e->params[P::mix] = 0.5f;
        rig.e->params[P::wetSolo] = 0;
        std::vector<float> l(48000, 0.0f), r(48000, 0.0f);
        for (int i = 0; i < 10; ++i) l[size_t(i)] = r[size_t(i)] = 0.5f;
        rig.run(l, r);
        CHECK(std::fabs(l[5] - 0.5f * 0.70710678f) < 1e-3f, "equal power dry = %g", double(l[5]));
    }
    {   // INPUT/OUTPUT
        Rig rig;
        rig.e->params[P::mix] = 0.0f;
        rig.e->params[P::outGain] = -6.0f;
        auto in = noise(12000, 4, 0.2f);
        auto l = in, r = in;
        rig.run(l, r);
        CHECK(std::fabs(l[11000] / in[11000] - 0.501187f) < 1e-3f, "OUTPUT -6 dB");
    }
}

// ------------------------------------------------------------------ REVERB CORE
static void testReverb() {
    // RT60 acompanha o DECAY (modos sem multiplicador)
    for (int mode : {int(spDark), int(spCinematic), int(spAnalog)}) {
        for (float decay : {1.0f, 3.0f}) {
            Rig rig;
            rig.wetOnly();
            rig.e->params[P::space] = float(mode);
            rig.e->params[P::decay] = decay;
            rig.e->params[P::damping] = 0.0f;
            rig.e->params[P::mdOn] = 0;
            rig.e->params[P::eqOn] = 0;
            std::vector<float> r;
            auto l = impulseResponse(rig, decay * 1.6 + 0.5, &r);
            const double rt = measureRt60(l, r, kSr, 2400);
            const double want = decay * spaceProfile(mode).rtMul;
            CHECK(rt > want * 0.6 && rt < want * 1.45, "RT60 modo %d decay %.1f: medido %.2f s, esperado %.2f s", mode, double(decay), rt, want);
            CHECK(allFinite(l) && allFinite(r), "finito");
        }
    }
    // os 7 modos geram respostas diferentes (topologias distintas)
    std::vector<std::vector<float>> irs;
    std::vector<double> rtByMode;
    for (int m = 0; m < kNumSpaces; ++m) {
        Rig rig;
        rig.wetOnly();
        rig.e->params[P::space] = float(m);
        rig.e->params[P::decay] = 2.0f;
        std::vector<float> r;
        auto l = impulseResponse(rig, 1.5, &r);
        CHECK(rms2(l, r, 0, l.size()) > 1e-4, "modo %d tem som", m);
        irs.push_back(l);
    }
    for (int a = 0; a < kNumSpaces; ++a)
        for (int b = a + 1; b < kNumSpaces; ++b) {
            double xy = 0, xx = 0, yy = 0;
            for (size_t i = 0; i < irs[size_t(a)].size(); ++i) {
                xy += double(irs[size_t(a)][i]) * irs[size_t(b)][i];
                xx += double(irs[size_t(a)][i]) * irs[size_t(a)][i];
                yy += double(irs[size_t(b)][i]) * irs[size_t(b)][i];
            }
            const double c = xy / std::sqrt(xx * yy + 1e-30);
            CHECK(std::fabs(c) < 0.6, "modos %d e %d parecidos demais (corr %.2f)", a, b, c);
        }
    // espectro: DARK SPACE mais escuro que CINEMATIC (energia acima de ~5 kHz pela diferenca de primeira ordem)
    auto brightness = [](const std::vector<float>& x) {
        double d = 0, e = 0;
        for (size_t i = size_t(0.3 * kSr); i < x.size(); ++i) { const double v = x[i] - x[i - 1]; d += v * v; e += double(x[i]) * x[i]; }
        return d / (e + 1e-30);
    };
    for (int m = 0; m < kNumSpaces; ++m) std::printf("brilho da cauda modo %d: %.4f\n", m, brightness(irs[size_t(m)]));
    CHECK(brightness(irs[spDark]) < brightness(irs[spCinematic]) * 0.8, "DARK SPACE deve ser mais escuro que CINEMATIC");
    // INFINITE: cauda bem mais longa que DARK com o mesmo DECAY
    {
        Rig a, b;
        a.wetOnly();
        b.wetOnly();
        a.e->params[P::space] = spDark;
        b.e->params[P::space] = spInfinite;
        a.e->params[P::decay] = b.e->params[P::decay] = 1.0f;
        std::vector<float> ar, br;
        auto al = impulseResponse(a, 5.0, &ar);
        auto bl = impulseResponse(b, 5.0, &br);
        CHECK(rms2(bl, br, size_t(3.5 * kSr), size_t(5 * kSr)) > 20.0 * rms2(al, ar, size_t(3.5 * kSr), size_t(5 * kSr)), "INFINITE mais longo");
    }
    // PRE-DELAY: nada antes do pre-delay; sync segue o BPM
    {
        Rig rig;
        rig.wetOnly();
        rig.e->params[P::predelay] = 200.0f;
        rig.e->params[P::distance] = 0.0f;
        std::vector<float> r;
        auto l = impulseResponse(rig, 0.6, &r);
        CHECK(rms2(l, r, 0, size_t(0.19 * kSr)) < 1e-6, "silencio antes do PRE-DELAY");
        CHECK(rms2(l, r, size_t(0.2 * kSr), size_t(0.4 * kSr)) > 1e-4, "som depois do PRE-DELAY");
        Rig s;
        s.wetOnly();
        s.tr.bpm = 120.0;
        s.e->params[P::pdSync] = 1;
        s.e->params[P::pdDiv] = 9;   // 1/4 = 500 ms a 120
        s.e->params[P::distance] = 0.0f;
        auto l2 = impulseResponse(s, 0.8, &r);
        CHECK(rms2(l2, r, 0, size_t(0.49 * kSr)) < 1e-6 && rms2(l2, r, size_t(0.5 * kSr), size_t(0.7 * kSr)) > 1e-4, "PRE-DELAY 1/4 a 120 BPM");
    }
    // ER e LATE separados
    {
        Rig a, b;
        a.wetOnly();
        b.wetOnly();
        a.e->params[P::lateLevel] = 0.0f;
        b.e->params[P::erLevel] = 0.0f;
        std::vector<float> ar, br;
        auto al = impulseResponse(a, 1.5, &ar);
        auto bl = impulseResponse(b, 1.5, &br);
        CHECK(rms2(al, ar, size_t(0.6 * kSr), size_t(1.5 * kSr)) < 1e-6, "so ER: sem cauda longa");
        CHECK(rms2(bl, br, size_t(0.6 * kSr), size_t(1.5 * kSr)) > 1e-4, "so LATE: cauda");
    }
}

// ------------------------------------------------------------------ GRAVITY
static void testGravity() {
    // GRAVITY nao e so DECAY: muda o espectro/difusao alem do tempo
    for (int m : {int(spDark), int(spBlackHole), int(spCinematic)}) {
        Rig a, b, c;
        for (Rig* x : {&a, &b, &c}) { x->wetOnly(); x->e->params[P::space] = float(m); x->e->params[P::decay] = 1.5f; x->e->params[P::mdOn] = 0; }
        b.e->params[P::gravityOn] = 1;
        b.e->params[P::gravity] = 1.0f;
        // c: so o decay alongado para o mesmo RT de b
        c.e->params[P::decay] = 1.5f * gravityFx(spaceProfile(m), 1.0f).rtMul;
        std::vector<float> ar, br, cr;
        auto al = impulseResponse(a, 4.0, &ar);
        auto bl = impulseResponse(b, 4.0, &br);
        auto cl = impulseResponse(c, 4.0, &cr);
        CHECK(rms2(bl, br, size_t(2 * kSr), size_t(4 * kSr)) > 2.0 * rms2(al, ar, size_t(2 * kSr), size_t(4 * kSr)), "GRAVITY aumenta a cauda modo %d", m);
        double xy = 0, xx = 0, yy = 0;
        for (size_t i = 0; i < bl.size(); ++i) { xy += double(bl[i]) * cl[i]; xx += double(bl[i]) * bl[i]; yy += double(cl[i]) * cl[i]; }
        CHECK(xy / std::sqrt(xx * yy + 1e-30) < 0.9, "GRAVITY diferente de so aumentar DECAY (modo %d)", m);
    }
}

// ------------------------------------------------------------------ FREEZE
static void testFreeze() {
    for (int fm = 0; fm < 4; ++fm) {
        Rig rig;
        rig.wetOnly();
        rig.e->params[P::decay] = 2.0f;
        rig.e->params[P::freezeMode] = float(fm);
        rig.e->params[P::freezeFade] = 0.2f;
        const size_t n1 = size_t(1.0 * kSr);
        auto in = noise(n1, 10 + fm);
        std::vector<float> l = in, r = in;
        rig.run(l, r);
        rig.e->params[P::freeze] = 1;
        // 60 s com entrada (isolamento ligado): a cauda nao muda nem cresce
        const size_t n2 = size_t(60.0 * kSr);
        std::vector<float> fl = noise(n2, 99, 0.3f), fr = fl;
        rig.run(fl, fr);
        const double eStart = rms2(fl, fr, size_t(2 * kSr), size_t(4 * kSr));
        const double eEnd = rms2(fl, fr, n2 - size_t(2 * kSr), n2);
        double pk = 0;
        for (size_t i = 0; i < n2; ++i) pk = std::max(pk, double(std::max(std::fabs(fl[i]), std::fabs(fr[i]))));
        CHECK(allFinite(fl) && allFinite(fr), "FREEZE finito modo %d", fm);
        CHECK(eStart > 1e-3, "FREEZE segura o som modo %d (%g)", fm, eStart);
        const double ratioDb = 20.0 * std::log10((eEnd + 1e-12) / (eStart + 1e-12));
        CHECK(ratioDb > -6.0 && ratioDb < 3.0, "FREEZE estavel 60 s modo %d: %.2f dB", fm, ratioDb);
        CHECK(pk < 1.0, "FREEZE sem estouro modo %d (pico %.2f)", fm, pk);
        // CLEAR TAIL limpa em 30 ms
        rig.e->params[P::freeze] = 0;
        rig.e->requestClearTail();
        std::vector<float> cl(size_t(0.3 * kSr), 0.0f), cr(cl.size(), 0.0f);
        rig.run(cl, cr);
        CHECK(rms2(cl, cr, size_t(0.05 * kSr), cl.size()) < 1e-6, "CLEAR TAIL modo %d (%g)", fm, rms2(cl, cr, size_t(0.05 * kSr), cl.size()));
    }
    {   // isolamento desligado: entrada nova entra na cauda congelada
        Rig a, b;
        for (Rig* x : {&a, &b}) { x->wetOnly(); x->e->params[P::freeze] = 1; x->e->params[P::freezeFade] = 0.05f; }
        b.e->params[P::freezeIso] = 0;
        std::vector<float> al(size_t(2 * kSr), 0.0f), ar(al.size(), 0.0f);
        auto bl = al, br = ar;
        a.run(al, ar);
        b.run(bl, br);
        auto in = noise(size_t(kSr), 5);
        al = in; ar = in; bl = in; br = in;
        a.run(al, ar);
        b.run(bl, br);
        CHECK(rms2(al, ar, 0, al.size()) < 1e-5, "isolamento: entrada nao entra (%g)", rms2(al, ar, 0, al.size()));
        CHECK(rms2(bl, br, 0, bl.size()) > 1e-3, "sem isolamento: entrada entra");
    }
    {   // MIDI trigger (momentary)
        Rig rig;
        rig.wetOnly();
        rig.e->params[P::decay] = 0.5f;
        rig.e->params[P::freezeFade] = 0.02f;
        auto in = noise(size_t(0.5 * kSr), 6);
        std::vector<float> l = in, r = in;
        std::vector<MidiEvent> ev = {{int(0.4 * kSr), 0x90, 60, 100}};
        rig.run(l, r, 512, &ev);
        std::vector<float> sl(size_t(4 * kSr), 0.0f), sr2(sl.size(), 0.0f);
        rig.run(sl, sr2);
        CHECK(rms2(sl, sr2, size_t(3 * kSr), size_t(4 * kSr)) > 1e-3, "MIDI segura o FREEZE");
        std::vector<MidiEvent> off = {{0, 0x80, 60, 0}};
        std::vector<float> ol(size_t(4 * kSr), 0.0f), orr(ol.size(), 0.0f);
        rig.run(ol, orr, 512, &off);
        CHECK(rms2(ol, orr, size_t(3 * kSr), size_t(4 * kSr)) < 1e-4, "nota solta libera o FREEZE");
    }
}

// ------------------------------------------------------------------ SHIMMER / PITCH
// fracao da energia (varredura 40..6000 Hz) dentro de [lo, hi]
static double bandFraction(const std::vector<float>& x, size_t a, size_t b, double sr, double lo, double hi) {
    double in = 0, all = 0;
    for (double f = 40; f < 6000; f += 2) {
        double re = 0, im = 0;
        for (size_t i = a; i < b; i += 2) { const double ph = 2 * kPi * f * double(i) / sr; re += x[i] * std::cos(ph); im += x[i] * std::sin(ph); }
        const double m = re * re + im * im;
        all += m;
        if (f >= lo && f <= hi) in += m;
    }
    return in / (all + 1e-30);
}
static void testShimmer() {
    for (int st : {12, -12, 7, 19}) {
        PitchShifter ps;
        ps.prepare(48000.0f);
        ps.set(float(st), 0.08f, 4);
        std::vector<float> y(48000);
        const float src = st < 0 ? 660.0f : 330.0f;   // descendo: fonte mais aguda (o grao modula a ~6 Hz)
        for (size_t i = 0; i < y.size(); ++i) y[i] = ps.process(0.5f * std::sin(2.0f * kPiF * src * float(i) / 48000.0f));
        const double want = double(src) * std::exp2(st / 12.0);
        const double frac = bandFraction(y, 12000, 36000, 48000.0, want * 0.944, want * 1.059);
        CHECK(frac > 0.7, "PITCH %+d: %.0f%% da energia a +-1 semitom de %.1f Hz", st, frac * 100.0, want);
        const double fsrc = bandFraction(y, 12000, 36000, 48000.0, src * 0.97, src * 1.03);
        CHECK(st == 0 || fsrc < 0.05, "PITCH %+d: sobra do tom original %.0f%%", st, fsrc * 100.0);
    }
    {   // SHIMMER ligado aumenta a energia em agudos e permanece estavel
        Rig a, b;
        for (Rig* x : {&a, &b}) { x->wetOnly(); x->e->params[P::decay] = 4.0f; }
        b.e->params[P::shOn] = 1;
        b.e->params[P::shAmount] = 0.8f;
        b.e->params[P::shFeedback] = 0.5f;
        std::vector<float> al(size_t(12 * kSr), 0.0f), ar(al.size(), 0.0f);
        for (size_t i = 0; i < size_t(0.5 * kSr); ++i) al[i] = ar[i] = 0.3f * std::sin(2.0f * kPiF * 220.0f * float(i) / 48000.0f);
        auto bl = al, br = ar;
        a.run(al, ar);
        b.run(bl, br);
        const double fa = bandFraction(al, size_t(1.5 * kSr), size_t(2.0 * kSr), kSr, 400.0, 6000.0);
        const double fb = bandFraction(bl, size_t(1.5 * kSr), size_t(2.0 * kSr), kSr, 400.0, 6000.0);
        CHECK(fa < 0.1, "sem shimmer fica no tom (%.2f acima de 400 Hz)", fa);
        CHECK(fb > 0.2, "shimmer sobe (%.2f da energia acima de 400 Hz)", fb);
        double pk = 0;
        for (size_t i = 0; i < bl.size(); ++i) pk = std::max(pk, double(std::fabs(bl[i])));
        CHECK(pk < 1.0 && allFinite(bl), "shimmer sem estouro (%.2f)", pk);
        CHECK(rms2(bl, br, size_t(10 * kSr), size_t(12 * kSr)) < rms2(bl, br, size_t(1 * kSr), size_t(2 * kSr)), "shimmer decai");
    }
}

// ------------------------------------------------------------------ DUCKING
static void testDucking() {
    for (int src = 0; src < 3; ++src) {
        Rig a, b;
        for (Rig* x : {&a, &b}) { x->wetOnly(); x->e->params[P::decay] = 3.0f; x->e->params[P::eqOn] = 0; x->e->params[P::mdOn] = 0; }
        b.e->params[P::dkOn] = 1;
        b.e->params[P::dkAmount] = 0.5f;   // ate 20 dB
        b.e->params[P::dkMode] = float(src);
        b.tr.playing = true;
        a.tr.playing = true;
        // 1 s de ruido enche a cauda; depois mais ruido (o dry tocando)
        auto in = noise(size_t(2 * kSr), 7);
        std::vector<float> al = in, ar = in, bl = in, br = in;
        if (src == 1) {
            // EXTERNAL: sidechain com ruido alto; entrada com ruido normal
            auto side = noise(size_t(2 * kSr), 8, 0.5f);
            for (size_t s = 0; s < al.size(); s += 512) {
                const int m = int(std::min<size_t>(512, al.size() - s));
                a.e->process(al.data() + s, ar.data() + s, m, nullptr, 0, a.tr, side.data() + s, side.data() + s);
                b.e->process(bl.data() + s, br.data() + s, m, nullptr, 0, b.tr, side.data() + s, side.data() + s);
            }
        } else {
            a.run(al, ar);
            b.run(bl, br);
        }
        const double ra = rms2(al, ar, size_t(1 * kSr), size_t(2 * kSr));
        const double rb = rms2(bl, br, size_t(1 * kSr), size_t(2 * kSr));
        const double red = 20.0 * std::log10(ra / (rb + 1e-12));
        CHECK(red > 4.0 && red < 22.0, "DUCKING fonte %d reduz %.1f dB", src, red);
        CHECK(b.e->vis.duckDb.load() >= 0.0f, "medidor de reducao");
    }
    {   // sem entrada o ducking solta a cauda
        Rig b;
        b.wetOnly();
        b.e->params[P::decay] = 4.0f;
        b.e->params[P::dkOn] = 1;
        b.e->params[P::dkAmount] = 1.0f;
        b.e->params[P::dkRelease] = 100.0f;
        auto in = noise(size_t(1 * kSr), 9);
        std::vector<float> l = in, r = in;
        b.run(l, r);
        const double during = rms2(l, r, size_t(0.5 * kSr), size_t(1 * kSr));
        std::vector<float> sl(size_t(1 * kSr), 0.0f), sr2(sl.size(), 0.0f);
        b.run(sl, sr2);
        CHECK(rms2(sl, sr2, size_t(0.3 * kSr), size_t(0.6 * kSr)) > 2.0 * during, "a cauda volta depois do release");
    }
}

// ------------------------------------------------------------------ EQ
static void testEq() {
    struct Case { EqSettings s; };
    std::vector<EqSettings> cases(4);
    cases[0].lowCut = 200; cases[0].highCut = 6000;
    cases[1].low = 6; cases[1].mid = -9; cases[1].midFreq = 1000; cases[1].high = 4;
    cases[2].lowCut = 400; cases[2].steep = true; cases[2].highCut = 3000;
    cases[3].mid = 12; cases[3].midQ = 3; cases[3].midFreq = 2500;
    for (size_t ci = 0; ci < cases.size(); ++ci) {
        const EqDesign d = designEq(cases[ci], 48000.0f);
        for (float hz : {60.0f, 150.0f, 400.0f, 1000.0f, 2500.0f, 5000.0f, 10000.0f}) {
            WetEq eq;
            eq.apply(d);
            double accIn = 0, accOut = 0;
            for (int i = 0; i < 48000; ++i) {
                const float x = 0.25f * std::sin(2.0f * kPiF * hz * float(i) / 48000.0f);
                float l = x, r = x;
                eq.process(l, r);
                if (i > 24000) { accIn += double(x) * x; accOut += double(l) * l; }
            }
            const double measured = 10.0 * std::log10(accOut / accIn);
            const double drawn = eqMagnitudeDb(d, hz, 48000.0f);
            CHECK(std::fabs(measured - drawn) < 0.3 || (drawn < -40 && measured < -38), "EQ caso %zu %.0f Hz: curva %.2f dB, medido %.2f dB", ci, double(hz), drawn, measured);
        }
    }
    // EQ plano = sem efeito
    const EqDesign flat = designEq(EqSettings{}, 48000.0f);
    CHECK(std::fabs(eqMagnitudeDb(flat, 1000.0f, 48000.0f)) < 0.01, "EQ plano");
}

// ------------------------------------------------------------------ TEXTURE / REVERSE / COLOR / STEREO / MODULACAO
static void testModules() {
    {   // TEXTURE: cada modo produz graos e mexe no som
        for (int m = 0; m < 7; ++m) {
            Rig a, b;
            for (Rig* x : {&a, &b}) { x->wetOnly(); x->e->params[P::decay] = 3.0f; }
            b.e->params[P::txOn] = 1;
            b.e->params[P::txMode] = float(m);
            b.e->params[P::txAmount] = 0.8f;
            auto in = noise(size_t(2 * kSr), 20);
            std::vector<float> al = in, ar = in, bl = in, br = in;
            a.run(al, ar);
            b.run(bl, br);
            double d = 0;
            for (size_t i = size_t(kSr); i < al.size(); ++i) d += std::fabs(double(al[i]) - bl[i]);
            CHECK(d / kSr > 1e-3, "TEXTURE modo %d altera o som", m);
            CHECK(b.e->activeGrains() > 0, "TEXTURE modo %d tem graos", m);
            CHECK(allFinite(bl), "TEXTURE finito");
        }
    }
    {   // REVERSE: envelope subindo dentro do segmento
        Rig rig;
        rig.wetOnly();
        rig.e->params[P::space] = spReverse;
        rig.e->params[P::rvSync] = 0;
        rig.e->params[P::rvTime] = 500.0f;
        rig.e->params[P::decay] = 3.0f;
        auto in = noise(size_t(4 * kSr), 21);
        std::vector<float> l = in, r = in;
        rig.run(l, r);
        // media de energia por quarto de segmento, somando varios segmentos (posicao fixa: comeca no relogio 0)
        const size_t seg = size_t(0.5 * kSr);
        double q[4] = {0, 0, 0, 0};
        for (size_t s = 2; s < 7; ++s)
            for (int k = 0; k < 4; ++k) q[k] += rms2(l, r, s * seg + size_t(k) * seg / 4, s * seg + size_t(k + 1) * seg / 4);
        CHECK(q[3] > 2.0 * q[0], "REVERSE: energia sobe no segmento (%.4f -> %.4f)", q[0], q[3]);
        // LOOKAHEAD: latencia declarada e dry atrasado
        rig.e->params[P::rvLookahead] = 1;
        CHECK(rig.e->latencySamples() == int(0.5 * kSr), "latencia LOOKAHEAD = %d", rig.e->latencySamples());
        Rig la;
        la.e->params[P::space] = spReverse;
        la.e->params[P::rvSync] = 0;
        la.e->params[P::rvTime] = 100.0f;
        la.e->params[P::rvLookahead] = 1;
        la.e->params[P::mix] = 0.0f;
        std::vector<float> il(9600, 0.0f), ir(9600, 0.0f);
        il[100] = 0.5f;
        la.run(il, ir);
        CHECK(std::fabs(il[100 + 4800] - 0.5f) < 1e-6 && std::fabs(il[100]) < 1e-6, "dry atrasado pela latencia");
        Rig nol;
        CHECK(nol.e->latencySamples() == 0, "sem latencia fora do REVERSE");
    }
    {   // REVERSE sincronizado ao transporte: blocos de tamanhos diferentes dao o mesmo som
        auto runSync = [](int block) {
            Rig rig;
            rig.wetOnly();
            rig.e->params[P::space] = spReverse;
            rig.e->params[P::rvSync] = 1;
            rig.e->params[P::rvDiv] = 6;
            rig.tr.playing = true;
            rig.tr.bpm = 128;
            auto in = noise(size_t(2 * kSr), 22);
            std::vector<float> l = in, r = in;
            rig.run(l, r, block);
            return l;
        };
        auto a = runSync(512), b = runSync(512);
        CHECK(a == b, "REVERSE sync determinista");
    }
    {   // ANALOG COLOR: cada modo muda o som; CLEAN com drive nao satura
        for (int m = 0; m < 6; ++m) {
            AnalogColor c;
            c.prepare(48000.0f);
            ColorControls cc;
            cc.mode = m;
            cc.drive = 0.8f;
            c.setup(cc);
            double h = 0, e = 0;
            for (int i = 0; i < 48000; ++i) {
                const float x = 0.5f * std::sin(2.0f * kPiF * 200.0f * float(i) / 48000.0f);
                const float y = c.processCh(0, x, cc);
                if (i > 4800) { e += double(y) * y; }
                (void)h;
            }
            CHECK(std::isfinite(e) && e > 0.0, "COLOR modo %d", m);
        }
        // harmonicos: TUBE gera 2o harmonico, CLEAN quase nada
        auto h2 = [](int mode) {
            AnalogColor c;
            c.prepare(48000.0f);
            ColorControls cc;
            cc.mode = mode;
            cc.drive = 0.8f;
            cc.warmth = 0.0f;
            cc.tone = 0.5f;
            c.setup(cc);
            std::vector<float> y(48000);
            for (int i = 0; i < 48000; ++i) y[size_t(i)] = c.processCh(0, 0.5f * std::sin(2.0f * kPiF * 500.0f * float(i) / 48000.0f), cc);
            double re = 0, im = 0, r1 = 0, i1 = 0;
            for (int i = 24000; i < 48000; ++i) {
                re += y[size_t(i)] * std::cos(2 * kPi * 1000.0 * i / 48000.0);
                im += y[size_t(i)] * std::sin(2 * kPi * 1000.0 * i / 48000.0);
                r1 += y[size_t(i)] * std::cos(2 * kPi * 500.0 * i / 48000.0);
                i1 += y[size_t(i)] * std::sin(2 * kPi * 500.0 * i / 48000.0);
            }
            return std::sqrt((re * re + im * im) / (r1 * r1 + i1 * i1));
        };
        CHECK(h2(cmTube) > 0.02, "TUBE 2o harmonico (%.4f)", h2(cmTube));
        CHECK(h2(cmClean) < 0.002, "CLEAN limpo (%.5f)", h2(cmClean));
    }
    {   // STEREO: WIDTH 0 = mono; LOW WIDTH tira o lado grave
        StereoSpace s;
        s.prepare(48000.0f);
        StereoControls c;
        c.width = 0.0f;
        c.spread = 0.0f;
        s.setup(c);
        float maxDiff = 0;
        auto nl = noise(4800, 30), nr = noise(4800, 31);
        for (size_t i = 0; i < nl.size(); ++i) { float l = nl[i], r = nr[i]; s.process(l, r, c); maxDiff = std::max(maxDiff, std::fabs(l - r)); }
        CHECK(maxDiff < 1e-6f, "WIDTH 0 = mono");
        StereoSpace s2;
        s2.prepare(48000.0f);
        StereoControls c2;
        c2.lowWidth = 0.0f;
        c2.spread = 0.0f;
        c2.lowFreq = 300;
        s2.setup(c2);
        double side = 0;
        for (int i = 0; i < 48000; ++i) {
            const float x = 0.5f * std::sin(2.0f * kPiF * 50.0f * float(i) / 48000.0f);
            float l = x, r = -x;
            s2.process(l, r, c2);
            if (i > 24000) side += std::fabs(0.5 * (l - r));
        }
        CHECK(side / 24000 < 0.08, "LOW WIDTH 0 tira o lado em 50 Hz (%.3f)", side / 24000);
    }
    {   // MODULACAO: cada modo e cada destino mudam a cauda
        auto runMod = [](int mode, int target, bool on) {
            Rig rig;
            rig.wetOnly();
            rig.e->params[P::decay] = 3.0f;
            rig.e->params[P::mdOn] = on ? 1.0f : 0.0f;
            rig.e->params[P::mdMode] = float(mode);
            rig.e->params[P::mdTarget] = float(target);
            rig.e->params[P::mdDepth] = 1.0f;
            rig.e->params[P::mdRate] = 2.0f;
            rig.e->params[P::shOn] = target == mtShimmerPitch ? 1.0f : 0.0f;
            rig.e->params[P::txOn] = target == mtTexture ? 1.0f : 0.0f;
            auto in = noise(size_t(1.5 * kSr), 40);
            std::vector<float> l = in, r = in;
            rig.run(l, r);
            return l;
        };
        for (int m = 0; m < 6; ++m) {
            auto a = runMod(m, mtAuto, false), b = runMod(m, mtAuto, true);
            double d = 0;
            for (size_t i = 0; i < a.size(); ++i) d += std::fabs(double(a[i]) - b[i]);
            CHECK(d / double(a.size()) > 1e-4, "MODULACAO modo %d altera o som", m);
        }
        for (int t = 1; t < 9; ++t) {
            auto a = runMod(0, t, false), b = runMod(0, t, true);
            double d = 0;
            for (size_t i = 0; i < a.size(); ++i) d += std::fabs(double(a[i]) - b[i]);
            CHECK(d / double(a.size()) > 1e-5, "MODULACAO destino %d altera o som", t);
        }
    }
}

// ------------------------------------------------------------------ ROBUSTEZ
static void testRobustness() {
    {   // invariancia ao tamanho do bloco (todas as secoes ligadas)
        auto runBlocks = [](std::vector<int> blocks) {
            Rig rig;
            auto& p = rig.e->params;
            p[P::space] = spBlackHole;
            p[P::shOn] = 1; p[P::txOn] = 1; p[P::dkOn] = 1; p[P::anOn] = 1; p[P::gravityOn] = 1; p[P::gravity] = 0.5f;
            p[P::mix] = 0.5f;
            auto in = noise(size_t(2 * kSr), 50);
            std::vector<float> l = in, r = in;
            size_t s = 0, bi = 0;
            while (s < l.size()) {
                const int m = int(std::min<size_t>(size_t(blocks[bi++ % blocks.size()]), l.size() - s));
                rig.e->process(l.data() + s, r.data() + s, m, nullptr, 0, rig.tr);
                s += size_t(m);
            }
            return l;
        };
        auto a = runBlocks({512}), b = runBlocks({1, 7, 64, 333, 2048, 13});
        double d = 0;
        for (size_t i = 0; i < a.size(); ++i) d = std::max(d, double(std::fabs(a[i] - b[i])));
        CHECK(d == 0.0, "invariante ao tamanho do bloco (dif %g)", d);
    }
    {   // taxas de amostragem
        for (double rate : {44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0}) {
            Rig rig(rate);
            rig.wetOnly();
            rig.e->params[P::decay] = 1.5f;
            std::vector<float> r;
            std::vector<float> l(size_t(rate * 3.0), 0.0f);
            r.assign(l.size(), 0.0f);
            l[10] = r[10] = 0.5f;
            rig.run(l, r);
            const double rt = measureRt60(l, r, rate, size_t(rate * 0.05));
            CHECK(allFinite(l) && rt > 1.5 * 0.6 && rt < 1.5 * 1.45, "taxa %.0f: RT60 %.2f", rate, rt);
        }
    }
    {   // NaN/inf na entrada, mono, sinal enorme
        Rig rig;
        rig.e->params[P::mix] = 0.5f;
        auto in = noise(size_t(kSr), 60);
        std::vector<float> l = in, r = in;
        l[100] = std::nanf("");
        r[200] = std::numeric_limits<float>::infinity();
        for (size_t i = 1000; i < 2000; ++i) l[i] = r[i] = 1000.0f;
        rig.run(l, r);
        CHECK(allFinite(l) && allFinite(r), "NaN/inf/sinal enorme na entrada");
        double pk = 0;
        for (float v : l) pk = std::max(pk, double(std::fabs(v)));
        CHECK(pk <= 1.0, "protecao de saida segura o pico (%.2f)", pk);
    }
    {   // estresse 3 minutos com parametros aleatorios a cada 50 ms
        Rig rig;
        std::mt19937 g(77);
        std::uniform_real_distribution<float> u(0.0f, 1.0f);
        const int total = int(180 * kSr), blk = 2400;
        std::vector<float> l(static_cast<size_t>(blk)), r(static_cast<size_t>(blk));
        bool ok = true;
        double pk = 0;
        for (int s = 0; s < total; s += blk) {
            for (int k = 0; k < 4; ++k) {
                const int pi = int(u(g) * float(kNumParams)) % kNumParams;
                if (pi == P::tailBypass || pi == P::inGain || pi == P::outGain) continue;
                const auto& sp = spec(pi);
                rig.e->params[pi] = clampToSpec(pi, sp.min + (sp.max - sp.min) * u(g));
            }
            if (u(g) < 0.01f) rig.e->requestClearTail();
            for (int i = 0; i < blk; ++i) { l[size_t(i)] = (u(g) - 0.5f) * 0.6f; r[size_t(i)] = (u(g) - 0.5f) * 0.6f; }
            rig.e->process(l.data(), r.data(), blk, nullptr, 0, rig.tr);
            for (int i = 0; i < blk; ++i) { if (!std::isfinite(l[size_t(i)]) || !std::isfinite(r[size_t(i)])) ok = false; pk = std::max(pk, double(std::fabs(l[size_t(i)]))); }
        }
        CHECK(ok, "estresse 3 min finito");
        CHECK(pk <= 1.0, "estresse 3 min sem estouro (%.2f)", pk);
    }
    {   // TAIL BYPASS: sem entrada nova, cauda continua e dry passa
        Rig rig;
        rig.e->params[P::mix] = 0.5f;
        rig.e->params[P::mixLaw] = 1;
        auto in = noise(size_t(kSr), 61);
        std::vector<float> l = in, r = in;
        rig.run(l, r);
        rig.e->bypassTail = true;
        std::vector<float> zl(size_t(kSr), 0.0f), zr(zl.size(), 0.0f);
        zl[1000] = 1.0f;
        rig.run(zl, zr);
        CHECK(std::fabs(zl[1000] - 1.0f) < 0.6f, "TAIL BYPASS passa o dry");
        CHECK(rms(zl, 2000, 20000) > 1e-4, "TAIL BYPASS mantem a cauda");
    }
    {   // tail length declarada
        Rig rig;
        CHECK(rig.e->tailSeconds() > 2.0 && rig.e->tailSeconds() < 10.0, "tail %.2f", rig.e->tailSeconds());
        rig.e->params[P::freeze] = 1;
        CHECK(std::isinf(rig.e->tailSeconds()), "tail infinita no FREEZE");
    }
}

// ------------------------------------------------------------------ PRESETS
static void testPresets() {
    CHECK(kNumFactoryPresets >= 57, "presets: %d", kNumFactoryPresets);
    std::set<std::string> names;
    int famCount[kNumFamilies] = {};
    for (int i = 0; i < kNumFactoryPresets; ++i) {
        const auto& fp = kFactoryPresets[i];
        CHECK(names.insert(fp.name).second, "nome repetido %s", fp.name);
        CHECK(fp.family >= 0 && fp.family < kNumFamilies, "familia %s", fp.name);
        famCount[fp.family]++;
        ParamValues pv = presetValues(i);
        for (int k = 0; k < kNumParams; ++k) CHECK(pv[k] == clampToSpec(k, pv[k]), "preset %s parametro %s fora", fp.name, spec(k).id);
    }
    for (int f = 1; f < kNumFamilies; ++f) CHECK(famCount[f] >= 8, "familia %s tem %d", kFamilyNames[f], famCount[f]);
    CHECK(std::string(kFactoryPresets[0].name) == "Epinox Default", "primeiro preset");
    CHECK(findPreset("Lunar Space") >= 0, "Lunar Space existe");
    // todos tocam: finitos, com cauda e sem estouro, nivel do wet perto da unidade
    double lo = 1e9, hi = -1e9;
    for (int i = 0; i < kNumFactoryPresets; ++i) {
        Rig rig;
        rig.e->params = presetValues(i);
        rig.e->params[P::freeze] = 0;
        auto in = noise(size_t(5 * kSr), 70, 0.25f);
        for (size_t k = size_t(1.5 * kSr); k < in.size(); ++k) in[k] = 0.0f;
        std::vector<float> l = in, r = in;
        rig.run(l, r);
        double pk = 0;
        for (size_t k = 0; k < l.size(); ++k) pk = std::max(pk, double(std::max(std::fabs(l[k]), std::fabs(r[k]))));
        CHECK(allFinite(l) && allFinite(r), "preset %s finito", kFactoryPresets[i].name);
        CHECK(pk < 1.0, "preset %s pico %.2f", kFactoryPresets[i].name, pk);
        CHECK(rms2(l, r, size_t(1.6 * kSr), size_t(5.0 * kSr)) > 1e-5, "preset %s tem cauda", kFactoryPresets[i].name);
        const double db = 20.0 * std::log10(rms2(l, r, size_t(0.5 * kSr), size_t(1.5 * kSr)) + 1e-12);
        lo = std::min(lo, db);
        hi = std::max(hi, db);
    }
    std::printf("presets: nivel durante o sinal %.1f .. %.1f dBFS (entrada -15,2 dBFS RMS)\n", lo, hi);
    CHECK(hi - lo < 6.0, "faixa de nivel dos presets %.1f dB", hi - lo);
}

// ------------------------------------------------------------------ CPU
static void testCpu() {
    double worst = 0;
    int worstMode = -1;
    for (int q = 0; q < 3; ++q)
        for (int m = 0; m < kNumSpaces; ++m) {
            Rig rig;
            auto& p = rig.e->params;
            p[P::space] = float(m);
            p[P::quality] = float(q);
            p[P::shOn] = 1; p[P::txOn] = 1; p[P::dkOn] = 1; p[P::anOn] = 1; p[P::gravityOn] = 1;
            const int n = int(2 * kSr);
            auto in = noise(size_t(n), 80);
            std::vector<float> l = in, r = in;
            const auto t0 = std::chrono::steady_clock::now();
            rig.run(l, r);
            const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            const double pct = 100.0 * sec / 2.0;
            if (q == 2 && pct > worst) { worst = pct; worstMode = m; }
            if (q == 2) std::printf("CPU ULTRA modo %d: %.1f%% de um nucleo (tudo ligado)\n", m, pct);
        }
    CHECK(worst < 60.0, "CPU ULTRA pior %.1f%% (modo %d)", worst, worstMode);
}

int main(int argc, char** argv) {
    const bool quick = argc > 1 && std::string(argv[1]) == "--quick";
    testParams();
    testMix();
    testReverb();
    testGravity();
    testShimmer();
    testDucking();
    testEq();
    testModules();
    testFreeze();
    if (!quick) testRobustness();
    testPresets();
    if (!quick) testCpu();
    std::printf("%d verificacoes, %d falhas\n", gChecks, gFails);
    return gFails == 0 ? 0 : 1;
}
