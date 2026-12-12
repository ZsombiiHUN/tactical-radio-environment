#pragma once
/*
 * Captures what one process (Arma) plays, and nothing else: no TeamSpeak, no Discord, no music player. Windows
 * application loopback (AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK, Windows 10 build 20348 / Windows 11 and newer);
 * on older Windows starting fails and the radio background is simply not sent.
 *
 * The sound is mixed to mono at 48 kHz and pushed into a BackgroundRing for TeamSpeak's capture thread.
 */

#include <atomic>
#include <cstdint>
#include <mutex>
#include <thread>

namespace tre {
namespace dsp {
class BackgroundRing;
}

class GameAudioCapture {
public:
    explicit GameAudioCapture(dsp::BackgroundRing &ring);
    ~GameAudioCapture();
    GameAudioCapture(const GameAudioCapture &) = delete;
    GameAudioCapture &operator=(const GameAudioCapture &) = delete;

    // Captures this process and its child processes; a different ID restarts the capture. 0 stops it.
    void setProcess(uint32_t processId);
    void stop();
    // True while sound of the process is being captured.
    bool isCapturing() const { return m_capturing.load(std::memory_order_acquire); }
private:
    // How one capture session ended
    enum class Session { ran, failed, cancelled };
    void run(uint32_t processId);
    Session captureOnce(uint32_t processId);

    dsp::BackgroundRing &m_ring;
    std::mutex m_control;
    std::thread m_thread;
    void *m_stopEvent = nullptr; // HANDLE, exists only while a worker runs (closed when it is joined)
    uint32_t m_processId = 0;
    std::atomic<bool> m_capturing{false};
    bool m_reportedFailure = false;
};

} // namespace tre
