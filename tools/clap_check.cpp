// EPINOX VOID FX - verificacao do formato CLAP: abre o .clap, cria o plugin, passa uma rajada de ruido e mede a cauda.
// Uso: clap_check "<caminho>/EPINOX VOID FX.clap"   (Linux/Windows: o arquivo; Mac: o bundle)
#include <clap/clap.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#if defined(_WIN32)
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#else
 #include <dlfcn.h>
#endif

static const void* hostExt(const clap_host*, const char*) { return nullptr; }
static void hostNoop(const clap_host*) {}
static uint32_t evSize(const clap_input_events*) { return 0; }
static const clap_event_header* evGet(const clap_input_events*, uint32_t) { return nullptr; }
static bool outPush(const clap_output_events*, const clap_event_header*) { return true; }

int main(int argc, char** argv) {
    if (argc < 2) { std::printf("uso: clap_check <plugin.clap>\n"); return 2; }
    std::string path = argv[1];
#if defined(_WIN32)
    HMODULE lib = LoadLibraryA(path.c_str());
    auto* entry = lib ? reinterpret_cast<const clap_plugin_entry*>(GetProcAddress(lib, "clap_entry")) : nullptr;
#else
    std::string bin = path;
 #if defined(__APPLE__)
    bin = path + "/Contents/MacOS/EPINOX VOID FX";
 #endif
    void* lib = dlopen(bin.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!lib) std::printf("dlopen: %s\n", dlerror());
    auto* entry = lib ? static_cast<const clap_plugin_entry*>(dlsym(lib, "clap_entry")) : nullptr;
#endif
    int fails = 0;
    auto check = [&](bool ok, const char* msg) { std::printf("%s %s\n", ok ? "ok    " : "FALHOU", msg); if (!ok) ++fails; };
    check(entry != nullptr, "clap_entry encontrado");
    if (!entry) return 1;
    check(entry->init(path.c_str()), "init");
    auto* fac = static_cast<const clap_plugin_factory*>(entry->get_factory(CLAP_PLUGIN_FACTORY_ID));
    check(fac && fac->get_plugin_count(fac) == 1, "fabrica com 1 plugin");
    const auto* desc = fac->get_plugin_descriptor(fac, 0);
    check(desc && std::strcmp(desc->id, "com.epinoxmusic.voidfx") == 0, "id com.epinoxmusic.voidfx");
    if (desc) std::printf("       nome: %s  fabricante: %s  versao: %s\n", desc->name, desc->vendor, desc->version);
    bool isEffect = false, isReverb = false;
    for (auto f = desc ? desc->features : nullptr; f && *f; ++f) {
        if (std::strcmp(*f, CLAP_PLUGIN_FEATURE_AUDIO_EFFECT) == 0) isEffect = true;
        if (std::strcmp(*f, CLAP_PLUGIN_FEATURE_REVERB) == 0) isReverb = true;
    }
    check(isEffect && isReverb, "features audio-effect + reverb");
    clap_host host{};
    host.clap_version = CLAP_VERSION;
    host.name = "EPINOX clap_check";
    host.vendor = "EPINOX";
    host.version = "1";
    host.get_extension = hostExt;
    host.request_restart = hostNoop;
    host.request_process = hostNoop;
    host.request_callback = hostNoop;
    const clap_plugin* pl = fac->create_plugin(fac, &host, desc->id);
    check(pl != nullptr, "create_plugin");
    if (!pl) return 1;
    check(pl->init(pl), "plugin init");
    auto* params = static_cast<const clap_plugin_params*>(pl->get_extension(pl, CLAP_EXT_PARAMS));
    const uint32_t np = params ? params->count(pl) : 0;
    std::printf("       parametros: %u\n", np);
    check(np > 100, "parametros expostos");
    auto* audioPorts = static_cast<const clap_plugin_audio_ports*>(pl->get_extension(pl, CLAP_EXT_AUDIO_PORTS));
    check(audioPorts && audioPorts->count(pl, true) >= 1 && audioPorts->count(pl, false) == 1, "entrada e saida de audio");
    const double sr = 48000.0;
    const uint32_t block = 512;
    check(pl->activate(pl, sr, 32, block), "activate");
    check(pl->start_processing(pl), "start_processing");
    std::vector<float> iL(block), iR(block), L(block), R(block);
    float* ich[2] = {iL.data(), iR.data()};
    float* och[2] = {L.data(), R.data()};
    clap_audio_buffer in{}, out{};
    in.data32 = ich;
    in.channel_count = 2;
    out.data32 = och;
    out.channel_count = 2;
    clap_input_events inEv{nullptr, evSize, evGet};
    clap_output_events outEv{nullptr, outPush};
    std::mt19937 rng(5);
    std::uniform_real_distribution<float> u(-0.25f, 0.25f);
    double tail = 0, during = 0;
    long nt = 0, nd = 0;
    bool finite = true;
    for (int b = 0; b < int(4.0 * sr / block); ++b) {
        const bool burst = b * block < uint32_t(1.0 * sr);
        for (uint32_t i = 0; i < block; ++i) { iL[i] = burst ? u(rng) : 0.0f; iR[i] = burst ? u(rng) : 0.0f; }
        clap_process pr{};
        pr.steady_time = int64_t(b) * block;
        pr.frames_count = block;
        pr.audio_inputs = &in;
        pr.audio_inputs_count = 1;
        pr.audio_outputs = &out;
        pr.audio_outputs_count = 1;
        pr.in_events = &inEv;
        pr.out_events = &outEv;
        pl->process(pl, &pr);
        for (uint32_t i = 0; i < block; ++i) {
            if (!std::isfinite(L[i]) || !std::isfinite(R[i])) finite = false;
            const double e = 0.5 * (double(L[i]) * L[i] + double(R[i]) * R[i]);
            if (b * block > uint32_t(0.5 * sr) && burst) { during += e; ++nd; }
            if (b * block > uint32_t(1.3 * sr) && b * block < uint32_t(2.3 * sr)) { tail += e; ++nt; }
        }
    }
    const double dbD = 10.0 * std::log10(during / double(std::max(1L, nd)) + 1e-20);
    const double dbT = 10.0 * std::log10(tail / double(std::max(1L, nt)) + 1e-20);
    std::printf("       nivel com sinal: %.1f dBFS, cauda depois do sinal: %.1f dBFS\n", dbD, dbT);
    check(finite, "saida finita");
    check(dbD > -30.0 && dbD < -6.0, "o sinal passa (preset padrao, MIX 25%)");
    check(dbT > -70.0 && dbT < -20.0, "a cauda do reverb continua depois do sinal");
    pl->stop_processing(pl);
    pl->deactivate(pl);
    pl->destroy(pl);
    entry->deinit();
    std::printf("%d falhas\n", fails);
    return fails == 0 ? 0 : 1;
}
