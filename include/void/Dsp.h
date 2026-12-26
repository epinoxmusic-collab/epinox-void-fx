// EPINOX VOID FX - blocos basicos de DSP (sem JUCE, sem alocacao no audio). Base vinda do EPINOX ATMOS.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace vfx {

inline constexpr double kPi = 3.14159265358979323846;
inline constexpr float kPiF = 3.14159265f;
inline constexpr float kTwoPiF = 6.28318531f;

template <typename T> inline T clampv(T x, T lo, T hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float dbToGain(float db) { return std::pow(10.0f, db * 0.05f); }
inline float gainToDb(float g) { return g > 1.0e-9f ? 20.0f * std::log10(g) : -180.0f; }
inline float noteToHz(float note) { return 440.0f * std::exp2((note - 69.0f) / 12.0f); }
inline float finiteOr0(float x) { return std::isfinite(x) ? x : 0.0f; }
inline float flushDenormal(float x) { return std::fabs(x) < 1.0e-20f ? 0.0f : x; }

// tanh racional (barata e suave; |x| grande -> +-1)
inline float fastTanh(float x) {
    if (x > 4.97f) return 1.0f;
    if (x < -4.97f) return -1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// ------------------------------------------------------------------ aleatorio deterministico (xorshift32)
struct Rng {
    uint32_t s = 0x9E3779B9u;
    explicit Rng(uint32_t seed = 1u) { setSeed(seed); }
    void setSeed(uint32_t seed) {
        s = seed * 2654435761u + 0x6D2B79F5u;
        if (s == 0) s = 0x9E3779B9u;
        for (int i = 0; i < 4; ++i) next();
    }
    uint32_t next() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
    float uni() { return float(next() >> 8) * (1.0f / 16777216.0f); }   // 0..1
    float bi() { return uni() * 2.0f - 1.0f; }                            // -1..1
};

// hash de inteiro -> -1..1 (para ruido de valor)
inline float hashBi(uint32_t x, uint32_t seed) {
    x ^= seed * 0x9E3779B1u;
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16;
    return float(x >> 8) * (2.0f / 16777216.0f) - 1.0f;
}

// Ruido de valor 1D suave (interpolacao cubica de Hermite), periodo infinito, deterministico pela semente.
inline float valueNoise(double t, uint32_t seed) {
    const double fl = std::floor(t);
    const auto i = uint32_t(int64_t(fl));
    const float f = float(t - fl);
    const float a = hashBi(i - 1, seed), b = hashBi(i, seed), c = hashBi(i + 1, seed), d = hashBi(i + 2, seed);
    // Catmull-Rom
    const float f2 = f * f, f3 = f2 * f;
    const float v = 0.5f * ((2.0f * b) + (-a + c) * f + (2.0f * a - 5.0f * b + 4.0f * c - d) * f2 + (-a + 3.0f * b - 3.0f * c + d) * f3);
    return clampv(v * 0.85f, -1.0f, 1.0f);
}

// fbm com 1..4 oitavas, normalizado para -1..1
inline float fbmNoise(double t, uint32_t seed, int octaves) {
    float sum = 0.0f, amp = 1.0f, norm = 0.0f;
    double ft = t;
    for (int o = 0; o < octaves; ++o) {
        sum += amp * valueNoise(ft, seed + uint32_t(o) * 7919u);
        norm += amp;
        amp *= 0.5f;
        ft = ft * 2.03 + 17.17;
    }
    return sum / norm;
}

// ------------------------------------------------------------------ suavizador de 1 polo
struct Smoother {
    float y = 0.0f, a = 0.0f;
    void setTime(float seconds, float sr) { a = seconds <= 0.0f ? 0.0f : std::exp(-1.0f / (seconds * sr)); }
    void reset(float v) { y = v; }
    float process(float target) { y = target + a * (y - target); return y; }
};

// ------------------------------------------------------------------ filtro de 1 polo (TPT)
struct OnePole {
    float g = 0.0f, s = 0.0f;
    void setCutoff(float hz, float sr) {
        hz = clampv(hz, 1.0f, 0.49f * sr);
        const float w = std::tan(kPiF * hz / sr);
        g = w / (1.0f + w);
    }
    float lp(float x) {
        const float v = (x - s) * g;
        const float y = v + s;
        s = flushDenormal(y + v);
        return y;
    }
    float hp(float x) { return x - lp(x); }
    void reset() { s = 0.0f; }
    // so recalcula quando a frequencia muda (chamado por amostra)
    float lastHz = -1.0f;
    void setCutoffFast(float hz, float sr) { if (hz != lastHz) { lastHz = hz; setCutoff(hz, sr); } }
};

// ------------------------------------------------------------------ filtro de estado variavel (TPT, Simper)
struct Svf {
    float g = 0.0f, k = 1.414f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    float ic1 = 0.0f, ic2 = 0.0f;
    void set(float hz, float q, float sr) {
        hz = clampv(hz, 10.0f, 0.47f * sr);
        g = std::tan(kPiF * hz / sr);
        k = 1.0f / clampv(q, 0.05f, 60.0f);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    struct Out { float lp, bp, hp; };
    Out tick(float x) {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = flushDenormal(2.0f * v1 - ic1);
        ic2 = flushDenormal(2.0f * v2 - ic2);
        return {v2, v1, x - k * v1 - v2};
    }
    float lp(float x) { return tick(x).lp; }
    float bp(float x) { return tick(x).bp; }
    float bpNorm(float x) { return tick(x).bp * k; }   // pico 0 dB
    float hp(float x) { return tick(x).hp; }
    void reset() { ic1 = ic2 = 0.0f; }
};

// ------------------------------------------------------------------ biquad (prateleiras / picos, RBJ)
struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void setLowShelf(float hz, float db, float sr) { shelf(hz, db, sr, true); }
    void setHighShelf(float hz, float db, float sr) { shelf(hz, db, sr, false); }
    void setPeak(float hz, float q, float db, float sr) {
        const float A = std::pow(10.0f, db / 40.0f);
        const float w = kTwoPiF * clampv(hz, 10.0f, 0.45f * sr) / sr;
        const float alpha = std::sin(w) / (2.0f * q), c = std::cos(w);
        const float a0 = 1.0f + alpha / A;
        b0 = (1.0f + alpha * A) / a0; b1 = -2.0f * c / a0; b2 = (1.0f - alpha * A) / a0;
        a1 = -2.0f * c / a0; a2 = (1.0f - alpha / A) / a0;
    }
    void shelf(float hz, float db, float sr, bool low) {
        const float A = std::pow(10.0f, db / 40.0f);
        const float w = kTwoPiF * clampv(hz, 10.0f, 0.45f * sr) / sr;
        const float c = std::cos(w), s = std::sin(w);
        const float alpha = s / 2.0f * std::sqrt(2.0f);
        const float sq = 2.0f * std::sqrt(A) * alpha;
        float a0;
        if (low) {
            a0 = (A + 1) + (A - 1) * c + sq;
            b0 = A * ((A + 1) - (A - 1) * c + sq) / a0;
            b1 = 2 * A * ((A - 1) - (A + 1) * c) / a0;
            b2 = A * ((A + 1) - (A - 1) * c - sq) / a0;
            a1 = -2 * ((A - 1) + (A + 1) * c) / a0;
            a2 = ((A + 1) + (A - 1) * c - sq) / a0;
        } else {
            a0 = (A + 1) - (A - 1) * c + sq;
            b0 = A * ((A + 1) + (A - 1) * c + sq) / a0;
            b1 = -2 * A * ((A - 1) + (A + 1) * c) / a0;
            b2 = A * ((A + 1) + (A - 1) * c - sq) / a0;
            a1 = 2 * ((A - 1) - (A + 1) * c) / a0;
            a2 = ((A + 1) - (A - 1) * c - sq) / a0;
        }
    }
    float process(float x) {
        const float y = b0 * x + z1;
        z1 = flushDenormal(b1 * x - a1 * y + z2);
        z2 = flushDenormal(b2 * x - a2 * y);
        return y;
    }
    void reset() { z1 = z2 = 0.0f; }
};

// ------------------------------------------------------------------ linha de atraso (memoria fornecida de fora, pre-alocada)
struct DelayLine {
    float* buf = nullptr;
    int size = 0, w = 0;   // size = potencia de 2
    void attach(float* mem, int pow2Size) { buf = mem; size = pow2Size; w = 0; clear(); }
    void clear() { if (buf) std::fill(buf, buf + size, 0.0f); }
    void push(float x) { buf[w] = x; w = (w + 1) & (size - 1); }
    float tap(int d) const { return buf[(w - 1 - d) & (size - 1)]; }
    // leitura fracionaria (Hermite 4 pontos); d em amostras (>= 1)
    float tapf(float d) const {
        d = clampv(d, 1.0f, float(size - 4));
        const int i = int(d);
        const float f = d - float(i);
        const float xm1 = tap(i - 1), x0 = tap(i), x1 = tap(i + 1), x2 = tap(i + 2);
        const float c1 = 0.5f * (x1 - xm1), c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }
};

inline int nextPow2(int n) { int p = 1; while (p < n) p <<= 1; return p; }

// ------------------------------------------------------------------ allpass de Schroeder com atraso fracionario (difusao)
struct Allpass {
    DelayLine d;
    float delay = 1.0f, g = 0.5f;
    float process(float x) {
        const float v = d.tapf(delay - 1.0f);   // tap(0) = ultima amostra gravada = atraso de 1
        const float u = x + g * v;
        d.push(flushDenormal(u));
        return v - g * u;
    }
};

// ------------------------------------------------------------------ Hadamard rapida normalizada (N = potencia de 2): preserva energia
inline void hadamard(float* x, int n) {
    for (int h = 1; h < n; h <<= 1)
        for (int i = 0; i < n; i += h << 1)
            for (int j = i; j < i + h; ++j) {
                const float a = x[j], b = x[j + h];
                x[j] = a + b;
                x[j + h] = a - b;
            }
    const float k = 1.0f / std::sqrt(float(n));
    for (int i = 0; i < n; ++i) x[i] *= k;
}

// ------------------------------------------------------------------ meia banda (2x) para saturacao com oversampling
// FIR de 31 coeficientes: sinc de meia banda com janela de Blackman (calculado uma vez; ~75 dB de rejeicao).
struct HalfBand2x {
    static constexpr int kTaps = 31;
    float hist[kTaps]{};
    int pos = 0;
    static const float* coefs() {
        static const auto table = [] {
            std::array<float, kTaps> c{};
            const int m = kTaps - 1;
            double sum = 0.0;
            for (int n = 0; n < kTaps; ++n) {
                const double t = double(n - m / 2);
                const double sinc = t == 0.0 ? 1.0 : std::sin(kPi * 0.5 * t) / (kPi * 0.5 * t);
                const double w = 0.42 - 0.5 * std::cos(2.0 * kPi * n / m) + 0.08 * std::cos(4.0 * kPi * n / m);
                c[size_t(n)] = float(0.5 * sinc * w);
                sum += c[size_t(n)];
            }
            for (auto& v : c) v = float(v / sum);   // ganho 1 em DC
            return c;
        }();
        return table.data();
    }
    float process(float x) {
        hist[pos] = x;
        const float* c = coefs();
        float y = 0.0f;
        int idx = pos;
        for (int k = 0; k < kTaps; ++k) {
            y += c[k] * hist[idx];
            idx = idx == 0 ? kTaps - 1 : idx - 1;
        }
        pos = (pos + 1) % kTaps;
        return flushDenormal(y);
    }
    void reset() { std::fill(hist, hist + kTaps, 0.0f); pos = 0; }
};

}  // namespace vfx
