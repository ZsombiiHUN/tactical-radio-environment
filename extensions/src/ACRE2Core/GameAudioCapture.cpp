#include "GameAudioCapture.h"
#include "RadioBackground.h"
#include "Log.h"

#include <windows.h>
#include <audioclient.h>
#include <audioclientactivationparams.h>
#include <mmdeviceapi.h>
#include <objidl.h>

#include <vector>

#pragma comment(lib, "Mmdevapi.lib")
#pragma comment(lib, "Ole32.lib")

namespace tre {

namespace {
    constexpr DWORD kSampleRate = 48000;
    constexpr WORD kChannels = 2;
    constexpr REFERENCE_TIME kBufferDuration = 200000; // 20 ms in 100 ns units
    constexpr DWORD kActivationTimeoutMs = 5000;
    constexpr DWORD kRetryDelayMs = 3000;

    template <typename T>
    void release(T *&pointer) {
        if (pointer != nullptr) {
            pointer->Release();
            pointer = nullptr;
        }
    }

    // ActivateAudioInterfaceAsync reports back on a COM object; it must be agile (callable from any thread).
    class ActivationHandler final : public IActivateAudioInterfaceCompletionHandler, public IAgileObject {
    public:
        ActivationHandler() : m_done(CreateEventW(nullptr, TRUE, FALSE, nullptr)) {}

        ULONG STDMETHODCALLTYPE AddRef() override { return static_cast<ULONG>(InterlockedIncrement(&m_references)); }
        ULONG STDMETHODCALLTYPE Release() override {
            const LONG count = InterlockedDecrement(&m_references);
            if (count == 0) {
                delete this;
            }
            return static_cast<ULONG>(count);
        }
        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **object) override {
            if (object == nullptr) {
                return E_POINTER;
            }
            if (id == __uuidof(IUnknown) || id == __uuidof(IActivateAudioInterfaceCompletionHandler)) {
                *object = static_cast<IActivateAudioInterfaceCompletionHandler *>(this);
            } else if (id == __uuidof(IAgileObject)) {
                *object = static_cast<IAgileObject *>(this);
            } else {
                *object = nullptr;
                return E_NOINTERFACE;
            }
            AddRef();
            return S_OK;
        }
        HRESULT STDMETHODCALLTYPE ActivateCompleted(IActivateAudioInterfaceAsyncOperation *operation) override {
            HRESULT activateResult = E_FAIL;
            IUnknown *audioInterface = nullptr;
            HRESULT result = operation->GetActivateResult(&activateResult, &audioInterface);
            if (SUCCEEDED(result) && SUCCEEDED(activateResult) && audioInterface != nullptr) {
                result = audioInterface->QueryInterface(__uuidof(IAudioClient), reinterpret_cast<void **>(&m_client));
            } else {
                result = FAILED(result) ? result : activateResult;
            }
            release(audioInterface);
            m_result = result;
            SetEvent(m_done);
            return S_OK;
        }

        HANDLE done() const { return m_done; }
        HRESULT result() const { return m_result; }
        // Hands over the audio client (the caller releases it)
        IAudioClient *takeClient() {
            IAudioClient *client = m_client;
            m_client = nullptr;
            return client;
        }
    private:
        ~ActivationHandler() {
            release(m_client);
            if (m_done != nullptr) {
                CloseHandle(m_done);
            }
        }
        LONG m_references = 1;
        HANDLE m_done = nullptr;
        HRESULT m_result = E_PENDING;
        IAudioClient *m_client = nullptr;
    };
}

GameAudioCapture::GameAudioCapture(dsp::BackgroundRing &ring) : m_ring(ring) {}

GameAudioCapture::~GameAudioCapture() {
    stop();
}

void GameAudioCapture::setProcess(const uint32_t processId) {
    std::lock_guard<std::mutex> lock(m_control);
    if (processId == m_processId && (processId == 0 || m_thread.joinable())) {
        return;
    }
    if (m_thread.joinable()) {
        SetEvent(static_cast<HANDLE>(m_stopEvent));
        m_thread.join();
    }
    // The stop event lives only as long as its worker: nothing stays open after stop (plugin disabled or reloaded)
    if (m_stopEvent != nullptr) {
        CloseHandle(static_cast<HANDLE>(m_stopEvent));
        m_stopEvent = nullptr;
    }
    m_capturing.store(false, std::memory_order_release);
    m_processId = processId;
    if (processId != 0) {
        m_stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (m_stopEvent == nullptr) {
            LOG("Radio background: cannot create the capture stop event (%u)", static_cast<unsigned>(GetLastError()));
            m_processId = 0;
            return;
        }
        m_thread = std::thread(&GameAudioCapture::run, this, processId);
    }
}

void GameAudioCapture::stop() {
    setProcess(0);
}

void GameAudioCapture::run(const uint32_t processId) {
    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    LOG("Radio background: capturing the sound of process %u", processId);
    // Keeps trying while wanted: the game's audio device can change (headset plugged in) or go away for a moment
    while (WaitForSingleObject(static_cast<HANDLE>(m_stopEvent), 0) != WAIT_OBJECT_0) {
        const Session session = captureOnce(processId);
        m_capturing.store(false, std::memory_order_release);
        if (session == Session::cancelled) {
            // Stopped while starting (game gone, setting off): not a failure, nothing to report
            break;
        }
        if (session == Session::failed && !m_reportedFailure) {
            m_reportedFailure = true;
            LOG("Radio background: cannot capture the game's sound (needs Windows 11 or Windows 10 build 20348 and newer)");
        }
        if (WaitForSingleObject(static_cast<HANDLE>(m_stopEvent), kRetryDelayMs) == WAIT_OBJECT_0) {
            break;
        }
    }
    if (SUCCEEDED(comResult)) {
        CoUninitialize();
    }
    LOG("Radio background: capture stopped");
}

// One capture session: ran (then ended, device gone), failed (could not start at all) or cancelled (stop asked for).
GameAudioCapture::Session GameAudioCapture::captureOnce(const uint32_t processId) {
    const HANDLE stopEvent = static_cast<HANDLE>(m_stopEvent);
    AUDIOCLIENT_ACTIVATION_PARAMS parameters{};
    parameters.ActivationType = AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK;
    parameters.ProcessLoopbackParams.TargetProcessId = processId;
    parameters.ProcessLoopbackParams.ProcessLoopbackMode = PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE;

    PROPVARIANT activation{};
    activation.vt = VT_BLOB;
    activation.blob.cbSize = sizeof(parameters);
    activation.blob.pBlobData = reinterpret_cast<BYTE *>(&parameters);

    ActivationHandler *handler = new ActivationHandler();
    if (handler->done() == nullptr) {
        handler->Release();
        return Session::failed;
    }
    IActivateAudioInterfaceAsyncOperation *operation = nullptr;
    HRESULT result = ActivateAudioInterfaceAsync(VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK, __uuidof(IAudioClient), &activation, handler, &operation);
    IAudioClient *client = nullptr;
    bool cancelled = false;
    if (SUCCEEDED(result)) {
        // The stop event comes first: when both are signalled, stopping wins. The handler's result is only read
        // after its completion event (the COM thread writes it before signalling).
        HANDLE waits[2] = {stopEvent, handler->done()};
        const DWORD waited = WaitForMultipleObjects(2, waits, FALSE, kActivationTimeoutMs);
        if (waited == WAIT_OBJECT_0) {
            cancelled = true;
        } else if (waited == WAIT_OBJECT_0 + 1) {
            result = handler->result();
            if (SUCCEEDED(result)) {
                client = handler->takeClient();
            }
        } else if (waited == WAIT_TIMEOUT) {
            result = HRESULT_FROM_WIN32(ERROR_TIMEOUT);
        } else {
            result = HRESULT_FROM_WIN32(GetLastError());
        }
    }
    release(operation);
    handler->Release();
    if (cancelled) {
        release(client);
        return Session::cancelled;
    }
    if (client == nullptr) {
        if (!m_reportedFailure) {
            LOG("Radio background: activation failed (0x%08X)", static_cast<unsigned>(FAILED(result) ? result : E_FAIL));
        }
        return Session::failed;
    }
    if (WaitForSingleObject(stopEvent, 0) == WAIT_OBJECT_0) {
        // Stop came in right after the activation: do not start a stream
        release(client);
        return Session::cancelled;
    }

    // The loopback stream converts to whatever format is asked for: 48 kHz 16-bit stereo, mixed to mono below
    WAVEFORMATEX format{};
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = kChannels;
    format.nSamplesPerSec = kSampleRate;
    format.wBitsPerSample = 16;
    format.nBlockAlign = static_cast<WORD>(format.nChannels * format.wBitsPerSample / 8);
    format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;

    HANDLE ready = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (ready == nullptr) {
        release(client);
        return Session::failed;
    }
    IAudioCaptureClient *capture = nullptr;
    result = client->Initialize(AUDCLNT_SHAREMODE_SHARED,
        AUDCLNT_STREAMFLAGS_LOOPBACK | AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,
        kBufferDuration, 0, &format, nullptr);
    if (SUCCEEDED(result)) {
        result = client->SetEventHandle(ready);
    }
    if (SUCCEEDED(result)) {
        result = client->GetService(__uuidof(IAudioCaptureClient), reinterpret_cast<void **>(&capture));
    }
    if (SUCCEEDED(result)) {
        result = client->Start();
    }
    if (FAILED(result)) {
        if (!m_reportedFailure) {
            LOG("Radio background: starting the capture failed (0x%08X)", static_cast<unsigned>(result));
        }
        release(capture);
        release(client);
        CloseHandle(ready);
        return Session::failed;
    }

    m_reportedFailure = false;
    m_capturing.store(true, std::memory_order_release);
    std::vector<float> mono;
    HANDLE waits[2] = {stopEvent, ready};
    bool running = true;
    while (running) {
        const DWORD waited = WaitForMultipleObjects(2, waits, FALSE, 500);
        if (waited == WAIT_OBJECT_0) {
            break;
        }
        UINT32 packet = 0;
        while (SUCCEEDED(result = capture->GetNextPacketSize(&packet)) && packet > 0) {
            BYTE *data = nullptr;
            UINT32 frames = 0;
            DWORD flags = 0;
            result = capture->GetBuffer(&data, &frames, &flags, nullptr, nullptr);
            if (FAILED(result)) {
                break;
            }
            mono.resize(frames);
            if ((flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0 || data == nullptr) {
                std::fill(mono.begin(), mono.end(), 0.0f);
            } else {
                const int16_t *samples = reinterpret_cast<const int16_t *>(data);
                for (UINT32 i = 0; i < frames; ++i) {
                    mono[i] = (static_cast<float>(samples[2 * i]) + static_cast<float>(samples[2 * i + 1])) * (0.5f / 32768.0f);
                }
            }
            capture->ReleaseBuffer(frames);
            m_ring.push(mono.data(), static_cast<int>(frames));
        }
        if (FAILED(result)) {
            // Device gone or changed: start a new session
            LOG("Radio background: capture interrupted (0x%08X)", static_cast<unsigned>(result));
            running = false;
        }
    }

    client->Stop();
    release(capture);
    release(client);
    CloseHandle(ready);
    return Session::ran;
}

} // namespace tre
