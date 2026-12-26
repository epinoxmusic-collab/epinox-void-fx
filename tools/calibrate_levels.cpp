// EPINOX VOID FX - calibra o OUTPUT de cada preset para o nivel da entrada (ganho de volume unitario).
// Uso: rodar tools/gen_presets.py, compilar e rodar este programa; ele grava tools/preset_levels.txt e
// imprime o desvio de cada preset. Repetir ate todos ficarem a menos de 0,5 dB.
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include "void/Engine.h"
#include "void/Presets.h"

using namespace vfx;

int main(int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "tools/preset_levels.txt";
    std::map<std::string, double> old;
    if (FILE* f = std::fopen(path, "r")) {
        char line[256];
        while (std::fgets(line, sizeof line, f)) {
            std::string s(line);
            const auto eq = s.rfind('=');
            if (s.empty() || s[0] == '#' || eq == std::string::npos) continue;
            std::string k = s.substr(0, eq);
            while (!k.empty() && k.back() == ' ') k.pop_back();
            old[k] = std::atof(s.c_str() + eq + 1);
        }
        std::fclose(f);
    }
    const double sr = 48000.0;
    const int n = int(4 * sr);
    // ruido rosa aproximado (3 polos), -18 dBFS RMS
    std::vector<float> in(static_cast<size_t>(n));
    {
        std::mt19937 g(123);
        std::normal_distribution<float> d(0.0f, 1.0f);
        float b0 = 0, b1 = 0, b2 = 0;
        for (auto& x : in) {
            const float w = d(g);
            b0 = 0.99765f * b0 + w * 0.0990460f;
            b1 = 0.96300f * b1 + w * 0.2965164f;
            b2 = 0.57000f * b2 + w * 1.0526913f;
            x = b0 + b1 + b2 + w * 0.1848f;
        }
        double e = 0;
        for (float x : in) e += double(x) * x;
        const float k = float(0.125893 / std::sqrt(e / n));
        for (auto& x : in) x *= k;
    }
    double inE = 0;
    for (int i = int(1.5 * sr); i < n; ++i) inE += double(in[size_t(i)]) * in[size_t(i)];
    const double inDb = 10.0 * std::log10(inE / (n - 1.5 * sr));
    FILE* out = std::fopen(path, "w");
    std::fprintf(out, "# OUTPUT (dB) de cada preset para volume unitario - gerado por tools/calibrate_levels.cpp\n");
    double worst = 0;
    for (int p = 0; p < kNumFactoryPresets; ++p) {
        auto e = std::make_unique<Engine>();
        e->prepare(sr, 512);
        e->params = presetValues(p);
        e->params[P::freeze] = 0;
        std::vector<float> l = in, r = in;
        Transport tr;
        for (int s = 0; s < n; s += 512) e->process(l.data() + s, r.data() + s, std::min(512, n - s), nullptr, 0, tr);
        double oE = 0;
        for (int i = int(1.5 * sr); i < n; ++i) oE += 0.5 * (double(l[size_t(i)]) * l[size_t(i)] + double(r[size_t(i)]) * r[size_t(i)]);
        const double outDb = 10.0 * std::log10(oE / (n - 1.5 * sr) + 1e-20);
        const double delta = inDb - outDb;
        const std::string name = kFactoryPresets[p].name;
        const double prev = old.count(name) ? old[name] : 0.0;
        const double now = std::max(-12.0, std::min(9.0, prev + delta));
        worst = std::max(worst, std::fabs(delta));
        std::fprintf(out, "%s = %.2f\n", name.c_str(), now);
        std::printf("%-22s saida %6.2f dB (entrada %6.2f)  ajuste %+5.2f -> OUTPUT %+5.2f\n", name.c_str(), outDb, inDb, delta, now);
    }
    std::fclose(out);
    std::printf("maior desvio: %.2f dB\n", worst);
    return 0;
}
