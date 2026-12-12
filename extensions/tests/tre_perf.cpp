// TRE plugin performance: runs the TeamSpeak plugin's real audio path (CSoundEngine, CSoundMixer, the effects, the RPC
// procedures that the game sends) with simulated talkers and measures it.
//
//   tre_perf [--quick] [--profile] [--json <file>]
//
// For each scenario:
//   - time of one audio tick (what TeamSpeak's playback thread does every 10 ms: one playback callback per talker,
//     then the mixdown), as percentiles and as % of one CPU core
//   - memory allocations made on the audio thread (a real-time thread should make none)
//   - memory per talker
// Paced runs (real-time ticks + a game-update thread like the RPC worker) show lock waits and jitter.
// --profile: a sampling profiler on the audio thread (x64): where the time goes, by function and source line.

#include "Engine.h"
#include "SoundEngine.h"
#include "SoundMixer.h"
#include "AcreSettings.h"
#include "TextMessage.h"
#include "RadioVoice.h"
#include "AudioDsp.h"
#include "updateSpeakingData.h"
#include "updateSelf.h"
#include "setRadioNoise.h"
#include "Log.h"

#include <windows.h>
#include <psapi.h>
#include <dbghelp.h>
#include <timeapi.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <malloc.h>
#include <new>
#include <random>
#include <string>
#include <thread>
#include <vector>

#pragma comment(lib, "dbghelp.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "winmm.lib")

// ------------------------------------------------------------------------------------------ allocation counting

namespace {
thread_local bool t_countAllocations = false;
std::atomic<uint64_t> g_allocations{0};
std::atomic<uint64_t> g_allocatedBytes{0};
std::atomic<int64_t> g_liveBytes{0};
// Call stacks of audio-thread allocations (fixed storage: recording must not allocate)
constexpr int kTraceDepth = 12;
constexpr int kMaxTraces = 64;
struct AllocTrace {
    void *frames[kTraceDepth];
    USHORT depth;
    size_t size;
};
AllocTrace g_traces[kMaxTraces];
std::atomic<int> g_traceCount{0};
bool g_traceAllocations = false;

void *countedAlloc(size_t size) {
    void *p = std::malloc(size == 0 ? 1 : size);
    if (p == nullptr) {
        throw std::bad_alloc();
    }
    g_liveBytes.fetch_add(static_cast<int64_t>(_msize(p)), std::memory_order_relaxed);
    if (t_countAllocations) {
        g_allocations.fetch_add(1, std::memory_order_relaxed);
        g_allocatedBytes.fetch_add(size, std::memory_order_relaxed);
        if (g_traceAllocations) {
            const int index = g_traceCount.fetch_add(1);
            if (index < kMaxTraces) {
                g_traces[index].depth = CaptureStackBackTrace(1, kTraceDepth, g_traces[index].frames, nullptr);
                g_traces[index].size = size;
            }
        }
    }
    return p;
}
void countedFree(void *p) {
    if (p != nullptr) {
        g_liveBytes.fetch_sub(static_cast<int64_t>(_msize(p)), std::memory_order_relaxed);
        std::free(p);
    }
}
void *countedAlignedAlloc(size_t size, size_t alignment) {
    void *p = _aligned_malloc(size == 0 ? 1 : size, alignment);
    if (p == nullptr) {
        throw std::bad_alloc();
    }
    if (t_countAllocations) {
        g_allocations.fetch_add(1, std::memory_order_relaxed);
        g_allocatedBytes.fetch_add(size, std::memory_order_relaxed);
    }
    return p;
}
} // namespace

void *operator new(size_t size) { return countedAlloc(size); }
void *operator new[](size_t size) { return countedAlloc(size); }
void *operator new(size_t size, const std::nothrow_t &) noexcept {
    try { return countedAlloc(size); } catch (...) { return nullptr; }
}
void *operator new[](size_t size, const std::nothrow_t &) noexcept {
    try { return countedAlloc(size); } catch (...) { return nullptr; }
}
void operator delete(void *p) noexcept { countedFree(p); }
void operator delete[](void *p) noexcept { countedFree(p); }
void operator delete(void *p, size_t) noexcept { countedFree(p); }
void operator delete[](void *p, size_t) noexcept { countedFree(p); }
void *operator new(size_t size, std::align_val_t a) { return countedAlignedAlloc(size, static_cast<size_t>(a)); }
void *operator new[](size_t size, std::align_val_t a) { return countedAlignedAlloc(size, static_cast<size_t>(a)); }
void operator delete(void *p, std::align_val_t) noexcept { _aligned_free(p); }
void operator delete[](void *p, std::align_val_t) noexcept { _aligned_free(p); }
void operator delete(void *p, size_t, std::align_val_t) noexcept { _aligned_free(p); }
void operator delete[](void *p, size_t, std::align_val_t) noexcept { _aligned_free(p); }

// ------------------------------------------------------------------------------------------ stand-ins

namespace {

class FakeServer : public IServer {
public:
    acre::Result initialize() override { return acre::Result::ok; }
    acre::Result shutdown() override { return acre::Result::ok; }
    acre::Result sendMessage(IMessage *const msg) override {
        delete msg;
        return acre::Result::ok;
    }
    acre::Result handleMessage(unsigned char *const) override { return acre::Result::ok; }
    acre::Result release() override { return acre::Result::ok; }
    void setConnected(const bool value) override { m_connected = value; }
    bool getConnected() const override { return m_connected; }
    void setId(const acre::id_t value) override { m_id = value; }
    acre::id_t getId() const override { return m_id; }

private:
    bool m_connected = true;
    acre::id_t m_id = 0;
};

class FakeClient : public IClient {
public:
    acre::Result initialize() override { return acre::Result::ok; }
    acre::Result setMuted(const acre::id_t, const bool) override { return acre::Result::ok; }
    acre::Result setMuted(std::list<acre::id_t>, const bool) override { return acre::Result::ok; }
    acre::Result getMuted(const acre::id_t) override { return acre::Result::error; }
    acre::Result stop() override { return acre::Result::ok; }
    acre::Result start(const acre::id_t) override { return acre::Result::ok; }
    acre::Result enableMicrophone(const bool) override { return acre::Result::ok; }
    acre::Result microphoneOpen(const bool) override { return acre::Result::ok; }
    acre::Result localStartSpeaking(const acre::Speaking) override { return acre::Result::ok; }
    acre::Result localStartSpeaking(const acre::Speaking, const std::string) override { return acre::Result::ok; }
    acre::Result localStopSpeaking(const acre::Speaking) override { return acre::Result::ok; }
    std::string getTempFilePath() override { return "."; }
    std::string getConfigFilePath() override { return "."; }
    std::string getUniqueId() override { return "perf"; }
    std::string getServerName() override { return "perf"; }
    std::string getChannelName() override { return "perf"; }
    std::string getChannelUniqueID() override { return "perf"; }
    acre::Result playSound(std::string, acre::vec3_fp32_t, const float32_t, const int32_t) override { return acre::Result::ok; }
    acre::Result unMuteAll() override { return acre::Result::ok; }
    acre::Result moveToServerTS3Channel() override { return acre::Result::ok; }
    acre::Result moveToPreviousTS3Channel() override { return acre::Result::ok; }
    acre::Result updateTs3ChannelDetails(const std::vector<std::string>) override { return acre::Result::ok; }
    acre::Result updateShouldSwitchTS3Channel(const bool) override { return acre::Result::ok; }
    bool shouldSwitchTS3Channel() override { return false; }
    void setState(const acre::State value) override { m_state = value; }
    acre::State getState() const override { return m_state; }
    bool radioBackgroundAllowed(std::string * = nullptr) override { return true; }

private:
    acre::State m_state = acre::State::running;
};

FakeServer g_gameServer;
FakeServer g_externalServer;
FakeClient g_client;

constexpr int kSampleRate = 48000;
constexpr int kBlock = 480; // samples per TeamSpeak callback (10 ms)
constexpr unsigned int kStereo = 0x1 | 0x2; // SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT (TeamSpeak stereo)

// ------------------------------------------------------------------------------------------ helpers

double cpuSeconds() {
    FILETIME created, exited, kernel, user;
    GetThreadTimes(GetCurrentThread(), &created, &exited, &kernel, &user);
    const auto value = [](const FILETIME &t) { return (static_cast<uint64_t>(t.dwHighDateTime) << 32) | t.dwLowDateTime; };
    return static_cast<double>(value(kernel) + value(user)) * 1e-7;
}

double nowSeconds() {
    static const double frequency = []() {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return static_cast<double>(c.QuadPart) / frequency;
}

double percentile(std::vector<double> values, const double p) {
    if (values.empty()) {
        return 0.0;
    }
    std::sort(values.begin(), values.end());
    const size_t index = std::min(values.size() - 1, static_cast<size_t>(p * static_cast<double>(values.size() - 1) + 0.5));
    return values[index];
}

void sendRpc(IRpcFunction &function, const std::string &text) {
    std::vector<char> buffer(text.begin(), text.end());
    buffer.push_back('\0');
    CTextMessage message(buffer.data(), buffer.size());
    function.call(&g_gameServer, &message);
}

std::string fmtFloat(const float v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.4f", v);
    return buf;
}

// Speech-like test voice: noise through a vowel-ish band, syllables at ~4 Hz, pauses between phrases.
std::vector<short> makeVoice(const float seconds, const uint32_t seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> uni(-1.0f, 1.0f);
    const size_t n = static_cast<size_t>(seconds * kSampleRate);
    std::vector<short> out(n);
    float lp1 = 0.0f, lp2 = 0.0f, hp = 0.0f, prev = 0.0f;
    float phase = 0.0f;
    for (size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float phrase = std::fmod(t + 0.37f * static_cast<float>(seed % 7), 3.0f) < 2.2f ? 1.0f : 0.0f;
        const float syllable = 0.5f + 0.5f * std::sin(2.0f * 3.14159265f * 4.0f * t + static_cast<float>(seed));
        phase += 2.0f * 3.14159265f * (120.0f + 20.0f * std::sin(t)) / kSampleRate;
        const float buzz = std::sin(phase) + 0.5f * std::sin(2.0f * phase) + 0.3f * std::sin(3.0f * phase);
        const float x = 0.6f * buzz + 0.4f * uni(rng);
        lp1 += 0.25f * (x - lp1);
        lp2 += 0.25f * (lp1 - lp2);
        hp = 0.98f * (hp + lp2 - prev);
        prev = lp2;
        const float s = 0.35f * hp * phrase * syllable * syllable;
        out[i] = static_cast<short>(std::lrint(std::max(-1.0f, std::min(1.0f, s)) * 32767.0f));
    }
    return out;
}

// ------------------------------------------------------------------------------------------ sampling profiler

#if defined(_M_X64)
class SamplingProfiler {
public:
    static constexpr int kMaxDepth = 48;
    struct Sample {
        uint8_t depth;
        DWORD64 pc[kMaxDepth];
    };

    void start(HANDLE thread) {
        m_samples.assign(400000, Sample{});
        m_count = 0;
        m_running = true;
        m_thread = thread;
        m_worker = std::thread([this]() { run(); });
    }
    void stop() {
        m_running = false;
        if (m_worker.joinable()) {
            m_worker.join();
        }
    }
    size_t count() const { return m_count; }

    void report(FILE *out, const int topFunctions, const int topLines) {
        HANDLE process = GetCurrentProcess();
        SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
        SymInitialize(process, nullptr, TRUE);
        std::map<DWORD64, std::string> nameCache;
        std::map<DWORD64, std::string> lineCache;
        auto nameOf = [&](const DWORD64 pc) -> const std::string & {
            auto it = nameCache.find(pc);
            if (it != nameCache.end()) {
                return it->second;
            }
            alignas(SYMBOL_INFO) char buffer[sizeof(SYMBOL_INFO) + 512] = {};
            auto *symbol = reinterpret_cast<SYMBOL_INFO *>(buffer);
            symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
            symbol->MaxNameLen = 511;
            DWORD64 displacement = 0;
            std::string name;
            if (SymFromAddr(process, pc, &displacement, symbol)) {
                name = symbol->Name;
            } else {
                char module[MAX_PATH] = "?";
                HMODULE handle = nullptr;
                if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                        reinterpret_cast<LPCSTR>(pc), &handle)) {
                    GetModuleFileNameA(handle, module, MAX_PATH);
                }
                const char *slash = std::strrchr(module, '\\');
                name = std::string("[") + (slash ? slash + 1 : module) + "]";
            }
            return nameCache.emplace(pc, name).first->second;
        };
        auto lineOf = [&](const DWORD64 pc) -> const std::string & {
            auto it = lineCache.find(pc);
            if (it != lineCache.end()) {
                return it->second;
            }
            IMAGEHLP_LINE64 line = {};
            line.SizeOfStruct = sizeof(line);
            DWORD displacement = 0;
            std::string text = nameOf(pc);
            if (SymGetLineFromAddr64(process, pc, &displacement, &line)) {
                const char *file = line.FileName;
                const char *slash = std::strrchr(file, '\\');
                text = std::string(slash ? slash + 1 : file) + ":" + std::to_string(line.LineNumber) + "  (" + nameOf(pc) + ")";
            }
            return lineCache.emplace(pc, text).first->second;
        };

        std::map<std::string, size_t> self, inclusive, lines;
        for (size_t s = 0; s < m_count; ++s) {
            const Sample &sample = m_samples[s];
            if (sample.depth == 0) {
                continue;
            }
            self[nameOf(sample.pc[0])]++;
            lines[lineOf(sample.pc[0])]++;
            std::vector<std::string> seen;
            for (int d = 0; d < sample.depth; ++d) {
                // return addresses point after the call: look up the call itself
                const std::string &name = nameOf(d == 0 ? sample.pc[d] : sample.pc[d] - 1);
                if (std::find(seen.begin(), seen.end(), name) == seen.end()) {
                    seen.push_back(name);
                    inclusive[name]++;
                }
            }
        }
        SymCleanup(process);
        const double total = static_cast<double>(std::max<size_t>(m_count, 1));
        auto print = [&](const char *title, const std::map<std::string, size_t> &table, const int top) {
            std::vector<std::pair<size_t, std::string>> sorted;
            for (const auto &entry : table) {
                sorted.emplace_back(entry.second, entry.first);
            }
            std::sort(sorted.rbegin(), sorted.rend());
            std::fprintf(out, "\n   %s\n", title);
            for (int i = 0; i < top && i < static_cast<int>(sorted.size()); ++i) {
                std::fprintf(out, "   %6.2f %%  %s\n", 100.0 * static_cast<double>(sorted[static_cast<size_t>(i)].first) / total,
                    sorted[static_cast<size_t>(i)].second.c_str());
            }
        };
        std::fprintf(out, "   %zu samples\n", m_count);
        print("self time by function (after inlining)", self, topFunctions);
        print("inclusive time by function (on the call stack)", inclusive, topFunctions);
        print("self time by source line (shows inlined code)", lines, topLines);
    }

private:
    void run() {
        // 4 kHz: busy wait on a core of its own (Sleep is too coarse)
        double next = nowSeconds();
        while (m_running.load() && m_count < m_samples.size()) {
            next += 0.00025;
            while (nowSeconds() < next) {
                YieldProcessor();
            }
            if (SuspendThread(m_thread) == static_cast<DWORD>(-1)) {
                continue;
            }
            // Nothing below allocates or takes a lock the sampled thread could hold
            CONTEXT context = {};
            context.ContextFlags = CONTEXT_FULL;
            Sample &sample = m_samples[m_count];
            sample.depth = 0;
            if (GetThreadContext(m_thread, &context)) {
                for (int d = 0; d < kMaxDepth && context.Rip != 0; ++d) {
                    sample.pc[sample.depth++] = context.Rip;
                    DWORD64 imageBase = 0;
                    PRUNTIME_FUNCTION entry = RtlLookupFunctionEntry(context.Rip, &imageBase, nullptr);
                    if (entry == nullptr) {
                        context.Rip = *reinterpret_cast<DWORD64 *>(context.Rsp);
                        context.Rsp += 8;
                    } else {
                        void *handlerData = nullptr;
                        DWORD64 establisher = 0;
                        RtlVirtualUnwind(UNW_FLAG_NHANDLER, imageBase, context.Rip, entry, &context, &handlerData, &establisher, nullptr);
                    }
                }
            }
            ResumeThread(m_thread);
            if (sample.depth > 0) {
                ++m_count;
            }
        }
    }

    std::vector<Sample> m_samples;
    size_t m_count = 0;
    std::atomic<bool> m_running{false};
    HANDLE m_thread = nullptr;
    std::thread m_worker;
};
#endif

// ------------------------------------------------------------------------------------------ scenarios

enum class Kind { direct, radio, intercom };

struct RadioLink {
    tre::dsp::RadioProfile profile = tre::dsp::RadioProfile::analog;
    tre::dsp::RadioModel model = tre::dsp::RadioModel::prc148;
    bool loudSpeaker = false;
    float quality = 0.7f;
};

struct Scenario {
    std::string name;
    int talkers = 0;
    Kind kind = Kind::direct;
    std::vector<RadioLink> radios; // per radio talker: received on these radios
    bool alsoDirect = false;       // radio talkers also heard directly (standing nearby)
    bool backgroundBand = false;   // radio talkers send the radio background band
    int jammedRadios = 0;          // receiver noise sources (jamming)
    bool transmitting = false;     // local talker transmitting with the background band (capture callback)
    bool hrtf = true;
    bool enhanced = true;
    bool moving = true;
};

struct Talker {
    acre::id_t id;
    std::vector<short> voice;
    size_t position = 0;
    float angle = 0.0f;
    float distance = 0.0f;
};

struct Result {
    std::string name;
    double audioSeconds = 0.0;
    double wallSeconds = 0.0;
    double cpu = 0.0;
    double p50 = 0.0, p99 = 0.0, p999 = 0.0, max = 0.0; // tick time, ms
    double playbackShare = 0.0;                        // share of the tick spent in the playback callbacks
    uint64_t allocations = 0;
    uint64_t allocatedBytes = 0;
    double bytesPerTalker = 0.0;
    double captureUs = 0.0; // capture callback, µs per call
};

std::string speakingDataDirect(const Talker &t, const float listenerX, const float listenerY, const float time, const bool moving) {
    const float angle = t.angle + (moving ? 0.6f * time : 0.0f);
    const float x = listenerX + t.distance * std::cos(angle);
    const float y = listenerY + t.distance * std::sin(angle);
    std::string s = "updateSpeakingData:d," + std::to_string(t.id) + ",0,1.0," + fmtFloat(x) + "," + fmtFloat(y) + ",11.6,";
    s += fmtFloat(std::cos(angle + 3.14159f)) + "," + fmtFloat(std::sin(angle + 3.14159f)) + ",0,";
    s += "0.9,0.15,"; // occlusion, cabin
    return s;
}

std::string speakingDataRadio(const Talker &t, const std::vector<RadioLink> &radios, const float listenerX, const float listenerY) {
    std::string s = "updateSpeakingData:r," + std::to_string(t.id) + ",0," + std::to_string(radios.size()) + ",";
    for (size_t r = 0; r < radios.size(); ++r) {
        const RadioLink &link = radios[r];
        tre::dsp::RadioSetup setup;
        setup.profile = link.profile;
        setup.transmitter = link.model;
        setup.receiver = link.model;
        setup.speaker = link.loudSpeaker ? tre::dsp::RadioModel::vehicleSpeaker : link.model;
        s += "1.0," + fmtFloat(link.quality) + "," + fmtFloat(tre::dsp::packRadioSetup(setup)) + "," + (link.loudSpeaker ? "1," : "0,");
        if (link.loudSpeaker) {
            s += fmtFloat(listenerX + 3.0f) + "," + fmtFloat(listenerY + 1.0f) + ",11,0.8,";
        } else {
            s += (r % 2 == 0 ? "-2,0,0,1," : "2,0,0,1,");
        }
    }
    return s;
}

class Bench {
public:
    Bench() {
        CEngine *engine = CEngine::getInstance();
        engine->setClient(&g_client);
        engine->setGameServer(&g_gameServer);
        engine->setExternalServer(&g_externalServer);
        engine->setSoundEngine(new CSoundEngine());
        engine->setSelf(new CSelf());
        engine->getSelf()->setId(1);
        engine->setSoundSystemOverride(false);
        engine->setState(acre::State::running);
    }

    Result run(const Scenario &sc, const double seconds, const bool paced, const bool profile, FILE *profileOut) {
        CAcreSettings::getInstance()->setDisableHrtf(!sc.hrtf);
        CAcreSettings::getInstance()->setDisableEnhancedAudio(!sc.enhanced);
        CEngine *engine = CEngine::getInstance();
        CSoundEngine *sound = engine->getSoundEngine();

        const float lx = 4000.0f, ly = 5000.0f;
        sendRpc(m_updateSelf, "updateSelf:" + fmtFloat(lx) + "," + fmtFloat(ly) + ",10,0,1,0,0,0.3,6,");

        const int64_t liveBefore = g_liveBytes.load();
        std::vector<Talker> talkers;
        for (int i = 0; i < sc.talkers; ++i) {
            Talker t;
            t.id = static_cast<acre::id_t>(100 + i);
            t.voice = makeVoice(4.0f, static_cast<uint32_t>(i + 1));
            t.position = static_cast<size_t>(i) * 1733 % t.voice.size();
            t.angle = static_cast<float>(i) * 0.71f;
            t.distance = 2.0f + static_cast<float>(i % 8) * 4.0f;
            talkers.push_back(std::move(t));
        }
        const int64_t voicesBytes = g_liveBytes.load() - liveBefore;
        for (const Talker &t : talkers) {
            const acre::Speaking type = sc.kind == Kind::radio ? acre::Speaking::radio : acre::Speaking::direct;
            engine->remoteStartSpeaking(t.id, 0, "2:" + std::to_string(t.id), type, sc.kind == Kind::radio ? "ACRE_PRC148_ID_1" : "",
                1.0f, sc.backgroundBand);
        }
        auto update = [&](const float time) {
            for (const Talker &t : talkers) {
                if (sc.kind == Kind::radio) {
                    if (sc.alsoDirect) {
                        sendRpc(m_updateSpeakingData, speakingDataDirect(t, lx, ly, time, sc.moving));
                    }
                    sendRpc(m_updateSpeakingData, speakingDataRadio(t, sc.radios, lx, ly));
                } else if (sc.kind == Kind::intercom) {
                    std::string s = speakingDataDirect(t, lx, ly, time, sc.moving);
                    s.replace(s.find(":d,"), 3, ":i,");
                    sendRpc(m_updateSpeakingData, s);
                } else {
                    sendRpc(m_updateSpeakingData, speakingDataDirect(t, lx, ly, time, sc.moving));
                }
            }
            for (int j = 0; j < sc.jammedRadios; ++j) {
                tre::dsp::RadioSetup setup;
                setup.transmitter = setup.receiver = setup.speaker = tre::dsp::RadioModel::prc148;
                sendRpc(m_setRadioNoise, "setRadioNoise:jam" + std::to_string(j) + ",0.3,1.0," + (j % 2 ? "2,0,0" : "-2,0,0") + ",0," +
                    fmtFloat(tre::dsp::packRadioSetup(setup)) + ",0,");
            }
        };
        update(0.0f);
        const int64_t liveAfter = g_liveBytes.load();

        if (sc.transmitting) {
            sound->setBackgroundBand(true);
        }

        // Warm up (first blocks create decoders and grow reused buffers)
        std::vector<short> block(kBlock);
        std::vector<short> mixed(kBlock * 2);
        std::vector<short> captured(kBlock);
        auto tick = [&](double *playbackSeconds) {
            const double t0 = nowSeconds();
            for (Talker &t : talkers) {
                for (int i = 0; i < kBlock; ++i) {
                    block[static_cast<size_t>(i)] = t.voice[t.position];
                    t.position = (t.position + 1) % t.voice.size();
                }
                sound->onEditPlaybackVoiceDataEvent(t.id, block.data(), kBlock, 1);
            }
            const double t1 = nowSeconds();
            sound->onEditMixedPlaybackVoiceDataEvent(mixed.data(), kBlock, 2, kStereo);
            if (playbackSeconds != nullptr) {
                *playbackSeconds += t1 - t0;
            }
        };
        for (int i = 0; i < 50; ++i) {
            tick(nullptr);
            if (sc.transmitting) {
                int edited = 0;
                sound->onEditCapturedVoiceDataEvent(captured.data(), kBlock, 1, &edited);
            }
        }

        const int blocks = static_cast<int>(seconds * kSampleRate / kBlock);
        std::vector<double> times;
        times.reserve(static_cast<size_t>(blocks));
        Result r;
        r.name = sc.name + (paced ? " (paced, game updates on another thread)" : "");
        r.audioSeconds = static_cast<double>(blocks) * kBlock / kSampleRate;
        r.bytesPerTalker = sc.talkers > 0 ? static_cast<double>(liveAfter - liveBefore - voicesBytes) / sc.talkers : 0.0;

#if defined(_M_X64)
        SamplingProfiler profiler;
        HANDLE self = nullptr;
        if (profile) {
            DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &self,
                THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, 0);
            profiler.start(self);
        }
#endif
        // Game updates: inline every 2nd tick (about one frame at 50 fps), or on their own thread when paced
        std::atomic<bool> rpcRunning{paced};
        std::vector<double> rpcTimes;
        std::thread rpc;
        if (paced) {
            rpc = std::thread([&]() {
                double next = nowSeconds();
                float time = 0.0f;
                while (rpcRunning.load()) {
                    next += 1.0 / 60.0;
                    const double a = nowSeconds();
                    update(time);
                    sendRpc(m_updateSelf, "updateSelf:" + fmtFloat(lx) + "," + fmtFloat(ly) + ",10,0,1,0,0,0.3,6,");
                    rpcTimes.push_back(nowSeconds() - a);
                    time += 1.0f / 60.0f;
                    while (nowSeconds() < next) {
                        Sleep(1);
                    }
                }
            });
        }

        g_allocations = 0;
        g_allocatedBytes = 0;
        double playback = 0.0;
        double captureTotal = 0.0;
        timeBeginPeriod(1);
        const double cpuBegin = cpuSeconds();
        const double wallBegin = nowSeconds();
        double nextTick = wallBegin;
        for (int b = 0; b < blocks; ++b) {
            if (!paced && (b % 2) == 0) {
                update(static_cast<float>(b) * kBlock / kSampleRate);
            }
            t_countAllocations = true;
            const double a = nowSeconds();
            tick(&playback);
            times.push_back((nowSeconds() - a) * 1000.0);
            if (sc.transmitting) {
                const double c = nowSeconds();
                int edited = 0;
                sound->onEditCapturedVoiceDataEvent(captured.data(), kBlock, 1, &edited);
                captureTotal += nowSeconds() - c;
            }
            t_countAllocations = false;
            if (paced) {
                nextTick += static_cast<double>(kBlock) / kSampleRate;
                while (nowSeconds() < nextTick - 0.0015) {
                    Sleep(1);
                }
                while (nowSeconds() < nextTick) {
                }
            }
        }
        const double cpuUsed = cpuSeconds() - cpuBegin;
        r.wallSeconds = nowSeconds() - wallBegin;
        timeEndPeriod(1);
        r.allocations = g_allocations.load();
        r.allocatedBytes = g_allocatedBytes.load();
        rpcRunning = false;
        if (rpc.joinable()) {
            rpc.join();
        }
#if defined(_M_X64)
        if (profile) {
            profiler.stop();
            CloseHandle(self);
            std::fprintf(profileOut, "\n== profile: %s\n", r.name.c_str());
            profiler.report(profileOut, 30, 40);
        }
#endif
        double sum = 0.0;
        for (const double t : times) {
            sum += t;
        }
        // Not paced: the whole thread is the audio work. Paced: sum of the tick times (the thread also sleeps).
        // Sum of the tick times on a time-critical thread (GetThreadTimes only counts in 15.6 ms steps)
        r.cpu = 100.0 * (sum / 1000.0) / r.audioSeconds;
        (void)cpuUsed;
        r.p50 = percentile(times, 0.5);
        r.p99 = percentile(times, 0.99);
        r.p999 = percentile(times, 0.999);
        r.max = *std::max_element(times.begin(), times.end());
        r.playbackShare = sum > 0.0 ? 100.0 * playback * 1000.0 / sum : 0.0;
        r.captureUs = sc.transmitting ? 1e6 * captureTotal / blocks : 0.0;
        if (paced && !rpcTimes.empty()) {
            m_lastRpc = {percentile(rpcTimes, 0.5) * 1000.0, percentile(rpcTimes, 0.99) * 1000.0,
                *std::max_element(rpcTimes.begin(), rpcTimes.end()) * 1000.0};
        } else {
            m_lastRpc = {0.0, 0.0, 0.0};
        }

        // Stop everyone (as their TeamSpeak stop events would)
        if (sc.transmitting) {
            sound->setBackgroundBand(false);
        }
        for (const Talker &t : talkers) {
            engine->remoteStopSpeaking(t.id);
        }
        for (int j = 0; j < sc.jammedRadios; ++j) {
            sendRpc(m_setRadioNoise, "setRadioNoise:jam" + std::to_string(j) + ",-1,1,0,0,0,0,0,0,");
        }
        // a few ticks so released channels are cleaned up
        for (int i = 0; i < 5; ++i) {
            tick(nullptr);
        }
        return r;
    }

    struct RpcStats {
        double p50, p99, max;
    };
    RpcStats lastRpc() const { return m_lastRpc; }

private:
    updateSpeakingData m_updateSpeakingData;
    updateSelf m_updateSelf;
    setRadioNoise m_setRadioNoise;
    RpcStats m_lastRpc{0.0, 0.0, 0.0};
};

void reportAllocationTraces(FILE *out) {
    const int count = std::min(g_traceCount.load(), kMaxTraces);
    if (count == 0) {
        return;
    }
    HANDLE process = GetCurrentProcess();
    SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
    SymInitialize(process, nullptr, TRUE);
    std::map<std::string, int> unique;
    for (int t = 0; t < count; ++t) {
        std::string stack = "      " + std::to_string(g_traces[t].size) + " bytes\n";
        for (int d = 0; d < g_traces[t].depth; ++d) {
            const DWORD64 pc = reinterpret_cast<DWORD64>(g_traces[t].frames[d]) - 1;
            alignas(SYMBOL_INFO) char buffer[sizeof(SYMBOL_INFO) + 256] = {};
            auto *symbol = reinterpret_cast<SYMBOL_INFO *>(buffer);
            symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
            symbol->MaxNameLen = 255;
            DWORD64 displacement = 0;
            IMAGEHLP_LINE64 line = {};
            line.SizeOfStruct = sizeof(line);
            DWORD lineDisplacement = 0;
            std::string text = SymFromAddr(process, pc, &displacement, symbol) ? symbol->Name : "?";
            if (SymGetLineFromAddr64(process, pc, &lineDisplacement, &line)) {
                const char *slash = std::strrchr(line.FileName, '\\');
                text += std::string("  ") + (slash ? slash + 1 : line.FileName) + ":" + std::to_string(line.LineNumber);
            }
            stack += "        " + text + "\n";
            if (text.find("Bench::run") != std::string::npos) {
                break;
            }
        }
        unique[stack]++;
    }
    SymCleanup(process);
    std::fprintf(out, "\nWhere the audio thread allocates (first %d allocations of the worst case):\n", count);
    for (const auto &entry : unique) {
        std::fprintf(out, "   %dx\n%s", entry.second, entry.first.c_str());
    }
}

} // namespace

int main(int argc, char **argv) {
    bool quick = false;
    bool profile = false;
    std::string jsonPath;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--quick") {
            quick = true;
        } else if (arg == "--profile") {
            profile = true;
        } else if (arg == "--json" && i + 1 < argc) {
            jsonPath = argv[++i];
        }
    }
    char logPath[MAX_PATH];
    GetTempPathA(MAX_PATH, logPath);
    std::strcat(logPath, "tre_perf.log");
    g_Log = new Log(logPath);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);

    {
        int brand[12] = {};
        __cpuid(brand, static_cast<int>(0x80000000u));
        if (static_cast<unsigned>(brand[0]) >= 0x80000004u) {
            __cpuid(brand, static_cast<int>(0x80000002u));
            __cpuid(brand + 4, static_cast<int>(0x80000003u));
            __cpuid(brand + 8, static_cast<int>(0x80000004u));
        }
        char name[49] = {};
        std::memcpy(name, brand, 48);
        std::printf("TRE plugin performance (%s build)\nCPU: %s, HRTF instruction set: %s\n",
            sizeof(void *) == 8 ? "64-bit" : "32-bit", name, tre::dsp::simdLevelName(tre::dsp::activeSimdLevel()));
        std::printf("One tick = what TeamSpeak's playback thread does every 10 ms (480 samples, 48 kHz): one playback callback\n"
                    "per talker + the mixdown. Budget: 10 ms. %%core = CPU time / audio time.\n\n");
    }

    using tre::dsp::RadioModel;
    using tre::dsp::RadioProfile;
    const RadioLink fm{RadioProfile::analog, RadioModel::prc148, false, 0.7f};
    const RadioLink fm152{RadioProfile::analog, RadioModel::prc152, false, 0.7f};
    const RadioLink cvsd{RadioProfile::digital, RadioModel::prc148, false, 0.7f};
    const RadioLink lpc{RadioProfile::digital, RadioModel::prc152, false, 0.7f};
    const RadioLink rack{RadioProfile::analog, RadioModel::prc117f, true, 0.7f};
    const RadioLink pr343{RadioProfile::analog, RadioModel::prc343, false, 0.9f};

    std::vector<Scenario> scenarios;
    auto add = [&](Scenario s) { scenarios.push_back(std::move(s)); };
    add({"idle (in game, nobody talking)", 0});
    for (int n : {1, 4, 8, 16, 32}) {
        add({"direct speech, " + std::to_string(n) + " talkers (3D audio)", n});
    }
    {
        Scenario s{"direct speech, 8 talkers, 3D headphone audio OFF", 8};
        s.hrtf = false;
        add(s);
        s = {"direct speech, 8 talkers, 3D + enhanced audio OFF (ACRE2-like)", 8};
        s.hrtf = false;
        s.enhanced = false;
        add(s);
        s = {"direct speech, 8 talkers standing still", 8};
        s.moving = false;
        add(s);
        s = {"intercom, 4 talkers", 4, Kind::intercom};
        add(s);
    }
    for (const auto &radio : std::vector<std::pair<std::string, RadioLink>>{{"FM (PRC-148)", fm}, {"FM (PRC-152)", fm152},
             {"CVSD (PRC-148 encrypted)", cvsd}, {"LPC vocoder (PRC-152 encrypted)", lpc}, {"PRC-343", pr343},
             {"FM on a vehicle loudspeaker (PRC-117F rack)", rack}}) {
        Scenario s{"radio, 4 talkers, 1 radio: " + radio.first, 4, Kind::radio};
        s.radios = {radio.second};
        add(s);
    }
    {
        Scenario s{"radio, 8 talkers on 2 radios (FM + LPC)", 8, Kind::radio};
        s.radios = {fm, lpc};
        add(s);
        s = {"radio background band, 4 talkers, 1 radio (FM)", 4, Kind::radio};
        s.radios = {fm};
        s.backgroundBand = true;
        add(s);
        s = {"jamming: 4 jammed radios, nobody talking", 0};
        s.jammedRadios = 4;
        add(s);
        s = {"transmitting with radio background (capture callback)", 0};
        s.transmitting = true;
        add(s);
        s = {"heavy: 16 talkers direct + 2 radios each (FM + loudspeaker)", 16, Kind::radio};
        s.radios = {fm, rack};
        s.alsoDirect = true;
        add(s);
        s = {"worst case: 32 talkers direct + 3 radios each, band, 4 jammed", 32, Kind::radio};
        s.radios = {fm, lpc, rack};
        s.alsoDirect = true;
        s.backgroundBand = true;
        s.jammedRadios = 4;
        add(s);
    }

    Bench bench;
    const double seconds = quick ? 2.0 : 8.0;
    std::vector<Result> results;
    std::printf("%-66s %7s %7s %7s %7s %7s %6s %9s %9s\n", "scenario", "%core", "p50 ms", "p99 ms", "p99.9", "max ms", "play%", "allocs/s",
        "KB/talker");
    for (const Scenario &sc : scenarios) {
        Result r = bench.run(sc, seconds, false, false, stdout);
        std::printf("%-66s %7.2f %7.3f %7.3f %7.3f %7.3f %6.1f %9.1f %9.1f\n", r.name.substr(0, 66).c_str(), r.cpu, r.p50, r.p99, r.p999,
            r.max, r.playbackShare, static_cast<double>(r.allocations) / r.audioSeconds, r.bytesPerTalker / 1024.0);
        if (r.captureUs > 0.0) {
            std::printf("%-66s capture callback %.1f us per 10 ms block (%.3f %% of one core)\n", "", r.captureUs, r.captureUs / 100.0);
        }
        std::fflush(stdout);
        results.push_back(r);
    }

    // Paced: real-time ticks while a second thread sends the game's updates at 60 fps (as the RPC worker does)
    std::printf("\nPaced (real time, 10 ms ticks, game updates at 60 fps on another thread):\n");
    std::printf("%-66s %7s %7s %7s %7s %9s %9s %9s\n", "scenario", "p50 ms", "p99 ms", "p99.9", "max ms", "upd p50", "upd p99",
        "upd max");
    for (const int index : {5, static_cast<int>(scenarios.size()) - 2, static_cast<int>(scenarios.size()) - 1}) {
        Result r = bench.run(scenarios[static_cast<size_t>(index)], quick ? 3.0 : 10.0, true, false, stdout);
        const auto rpc = bench.lastRpc();
        std::printf("%-66s %7.3f %7.3f %7.3f %7.3f %9.3f %9.3f %9.3f\n", scenarios[static_cast<size_t>(index)].name.substr(0, 66).c_str(),
            r.p50, r.p99, r.p999, r.max, rpc.p50, rpc.p99, rpc.max);
        std::fflush(stdout);
    }

    // Where the audio-thread allocations come from (worst case, a short run)
    g_traceAllocations = true;
    bench.run(scenarios.back(), 0.5, false, false, stdout);
    g_traceAllocations = false;
    reportAllocationTraces(stdout);

#if defined(_M_X64)
    if (profile) {
        for (const int index : {5, 15, static_cast<int>(scenarios.size()) - 1}) {
            // long enough in audio time for some 20k samples at 4 kHz
            bench.run(scenarios[static_cast<size_t>(index)], quick ? 60.0 : 300.0, false, true, stdout);
        }
    }
#endif

    if (!jsonPath.empty()) {
        FILE *f = std::fopen(jsonPath.c_str(), "w");
        if (f != nullptr) {
            std::fprintf(f, "[\n");
            for (size_t i = 0; i < results.size(); ++i) {
                const Result &r = results[i];
                std::fprintf(f,
                    "  {\"name\": \"%s\", \"cpu\": %.4f, \"p50\": %.4f, \"p99\": %.4f, \"p999\": %.4f, \"max\": %.4f, \"playback\": %.2f, "
                    "\"allocsPerSecond\": %.2f, \"bytesPerTalker\": %.0f, \"captureUs\": %.2f}%s\n",
                    r.name.c_str(), r.cpu, r.p50, r.p99, r.p999, r.max, r.playbackShare, static_cast<double>(r.allocations) / r.audioSeconds,
                    r.bytesPerTalker, r.captureUs, i + 1 < results.size() ? "," : "");
            }
            std::fprintf(f, "]\n");
            std::fclose(f);
        }
    }
    return 0;
}
