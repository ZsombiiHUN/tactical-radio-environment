/*
 * ACRE2Arma - game side of the Arma <-> TeamSpeak named pipe bridge.
 *
 * All pipe I/O runs on two background threads, so the game thread never blocks on the pipe:
 *  - the writer thread drains a queue that "send" fills,
 *  - the reader thread reads whole pipe messages (any length) and hands them to the game.
 *
 * Interfaces:
 *  - RVExtensionArgs (current): "connect", "send", "close", "reset", "status", "version".
 *    Incoming messages are delivered through the extension callback as
 *    ("tre_arma", "msg", <message>); a lost connection is reported as ("tre_arma", "disconnected", <reason>).
 *  - RVExtension (legacy): "0" connect, "1" close, "2<msg>" send, "3" read, "4" reset.
 *    Kept so older script versions keep working; incoming messages are queued and polled with "3".
 *
 * The wire format to the TeamSpeak plugin is unchanged: one "procedure:param,param," text per pipe message.
 */
#include "compat.h"
#include "Macros.h"

#include <atomic>
#include <cctype>
#include <condition_variable>
#include <chrono>
#include <cstdint>
#include <deque>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

// Test builds can set ACRE_PIPE_SUFFIX to talk to a test server instead of the real TeamSpeak plugin.
#ifdef ACRE_PIPE_SUFFIX
#define TRE_TEST_PIPES
#else
#define ACRE_PIPE_SUFFIX ""
#endif

#define FROM_PIPENAME_TS "\\\\.\\pipe\\tre_comm_pipe_fromTS" ACRE_PIPE_SUFFIX
#define TO_PIPENAME_TS   "\\\\.\\pipe\\tre_comm_pipe_toTS" ACRE_PIPE_SUFFIX

#define PIPE_COMMAND_OPEN  0
#define PIPE_COMMAND_CLOSE 1
#define PIPE_COMMAND_WRITE 2
#define PIPE_COMMAND_READ  3
#define PIPE_COMMAND_RESET 4

extern "C" {
    __declspec(dllexport) void __stdcall RVExtensionVersion(char *output, int outputSize);
    __declspec(dllexport) void __stdcall RVExtension(char *output, int outputSize, const char *function);
    __declspec(dllexport) int __stdcall RVExtensionArgs(char *output, int outputSize, const char *function, const char **argv, int argc);
    __declspec(dllexport) void __stdcall RVExtensionRegisterCallback(int (*callbackProc)(char const *name, char const *function, char const *data));
};

namespace {
    using callback_t = int (*)(char const *name, char const *function, char const *data);

    constexpr char CALLBACK_NAME[] = "tre_arma";
    constexpr DWORD READ_CHUNK = 4096U;
    constexpr size_t MAX_QUEUED_MESSAGES = 4096U;

    std::atomic<callback_t> g_callback{nullptr};

    enum class Delivery { poll, callback };
    enum class IoResult { ok, moreData, stopped, failed };

    void writeOutput(char *output, const int outputSize, const std::string &text) {
        if (output == nullptr || outputSize <= 0) {
            return;
        }
        strncpy_s(output, static_cast<size_t>(outputSize), text.c_str(), _TRUNCATE);
    }

    // callExtension with an argument array passes strings quoted, with inner quotes doubled.
    std::string unquote(const char *arg) {
        std::string value(arg != nullptr ? arg : "");
        if (value.size() >= 2U && value.front() == '"' && value.back() == '"') {
            value = value.substr(1U, value.size() - 2U);
            std::string::size_type pos = 0U;
            while ((pos = value.find("\"\"", pos)) != std::string::npos) {
                value.erase(pos, 1U);
                ++pos;
            }
        }
        return value;
    }

    std::string pipeName(const char *const name) {
#ifdef TRE_TEST_PIPES
        // Two games on one computer (tests/shakedown): the second one talks to the plugin built with TRE_SECOND_CLIENT
        char machine[8] = {};
        GetEnvironmentVariableA("SHAKEDOWN_MACHINE", machine, sizeof(machine));
        if (std::string(machine) == "p2") {
            return std::string(name) + "B";
        }
#endif
        return name;
    }

    std::string winError(const char *what, const DWORD code) {
        std::ostringstream text;
        text << what << " WinErrCode: " << code;
        return text.str();
    }

    class PipeClient {
    public:
        PipeClient() {
            m_stopEvent = CreateEventA(nullptr, TRUE, FALSE, nullptr);
        }

        // Opens both pipes and starts the I/O threads. Returns "1" on success, otherwise an error text.
        std::string connect(const Delivery delivery) {
            std::lock_guard<std::mutex> control(m_controlMutex);
            if (m_connected && !m_failed) {
                m_delivery = delivery;
                return "1";
            }
            closeLocked();
            if (m_stopEvent == nullptr) {
                m_stopEvent = CreateEventA(nullptr, TRUE, FALSE, nullptr);
                if (m_stopEvent == nullptr) {
                    return winError("CreateEvent", GetLastError());
                }
            }

            HANDLE readHandle = INVALID_HANDLE_VALUE;
            HANDLE writeHandle = INVALID_HANDLE_VALUE;
            std::string error = openPipe(pipeName(FROM_PIPENAME_TS).c_str(), "Read", readHandle);
            if (!error.empty()) {
                return error;
            }
            error = openPipe(pipeName(TO_PIPENAME_TS).c_str(), "Write", writeHandle);
            if (!error.empty()) {
                CloseHandle(readHandle);
                return error;
            }

            m_readHandle = readHandle;
            m_writeHandle = writeHandle;
            m_delivery = delivery;
            m_failReported = false;
            m_connected = true;
            m_readThread = std::thread(&PipeClient::readLoop, this);
            m_writeThread = std::thread(&PipeClient::writeLoop, this);
            return "1";
        }

        void close() {
            std::lock_guard<std::mutex> control(m_controlMutex);
            closeLocked();
        }

        // Queues a message for the writer thread. Never blocks on the pipe.
        // Returns 0 when queued, -1 when not connected, -2 when the queue is full (message dropped).
        int send(std::string message) {
            if (message.empty()) {
                return 0;
            }
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                if (!m_connected || m_failed || m_stopping) {
                    return -1;
                }
                if (m_outbox.size() >= MAX_QUEUED_MESSAGES) {
                    ++m_dropped;
                    return -2;
                }
                m_outbox.push_back(std::move(message));
            }
            m_outCondition.notify_one();
            return 0;
        }

        // Legacy polling read, same return values as the original implementation.
        std::string poll() {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (!m_inbox.empty()) {
                std::string message = std::move(m_inbox.front());
                m_inbox.pop_front();
                return message;
            }
            if (m_failed && !m_failReported) {
                m_failReported = true;
                return "_JERR_FALSE";
            }
            if (!m_connected || m_failed) {
                return "_JERR_NOCONNECT";
            }
            return "_JERR_NULL";
        }

        bool isConnected() const {
            return m_connected && !m_failed;
        }

        std::string status() {
            std::lock_guard<std::mutex> lock(m_mutex);
            std::ostringstream text;
            text << "[" << (isConnected() ? "true" : "false")
                 << "," << m_outbox.size()
                 << "," << m_sent.load()
                 << "," << m_received.load()
                 << "," << m_dropped.load()
                 << ",\"" << m_failReason << "\"]";
            return text.str();
        }

        // Called on DLL unload: no joining under the loader lock, only ask the threads to stop.
        void signalStop() {
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_stopping = true;
                m_closing = true;
            }
            SetEvent(m_stopEvent);
            m_outCondition.notify_all();
        }

    private:
        static std::string openPipe(const char *name, const char *label, HANDLE &handle) {
            // SECURITY_IDENTIFICATION: whoever serves the pipe may see who we are, but cannot act as us
            handle = CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
                FILE_FLAG_OVERLAPPED | SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION, nullptr);
            if (handle == INVALID_HANDLE_VALUE) {
                const std::string what = std::string(label) + " CreateFileA";
                return winError(what.c_str(), GetLastError());
            }
            DWORD mode = PIPE_READMODE_MESSAGE;
            if (!SetNamedPipeHandleState(handle, &mode, nullptr, nullptr)) {
                const DWORD code = GetLastError();
                CloseHandle(handle);
                handle = INVALID_HANDLE_VALUE;
                const std::string what = std::string(label) + " SetNamedPipeHandleState";
                return winError(what.c_str(), code);
            }
            return "";
        }

        // Caller holds m_controlMutex.
        void closeLocked() {
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_stopping = true;
                m_closing = true;
            }
            SetEvent(m_stopEvent);
            m_outCondition.notify_all();

            if (m_readThread.joinable()) {
                m_readThread.join();
            }
            if (m_writeThread.joinable()) {
                m_writeThread.join();
            }
            if (m_readHandle != INVALID_HANDLE_VALUE) {
                CloseHandle(m_readHandle);
                m_readHandle = INVALID_HANDLE_VALUE;
            }
            if (m_writeHandle != INVALID_HANDLE_VALUE) {
                CloseHandle(m_writeHandle);
                m_writeHandle = INVALID_HANDLE_VALUE;
            }

            std::lock_guard<std::mutex> lock(m_mutex);
            m_outbox.clear();
            m_inbox.clear();
            m_connected = false;
            m_failed = false;
            m_closing = false;
            m_stopping = false;
            ResetEvent(m_stopEvent);
        }

        // First failure wins: stops both threads and tells the game the connection is gone.
        void fail(const std::string &reason) {
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                if (m_failed || m_stopping) {
                    return;
                }
                m_failed = true;
                m_stopping = true;
                m_failReason = reason;
            }
            SetEvent(m_stopEvent);
            m_outCondition.notify_all();

            if (m_delivery == Delivery::callback) {
                const callback_t callback = g_callback.load();
                if (callback != nullptr) {
                    // The callback buffer can be full for a frame; retry briefly.
                    for (int tries = 0; tries < 200; ++tries) {
                        if (callback(CALLBACK_NAME, "disconnected", reason.c_str()) >= 0) {
                            break;
                        }
                        std::unique_lock<std::mutex> lock(m_mutex);
                        if (m_outCondition.wait_for(lock, std::chrono::milliseconds(5), [this] { return m_closing; })) {
                            break;
                        }
                    }
                }
            }
        }

        // Waits for an overlapped operation; cancels it when asked to stop.
        IoResult waitIo(HANDLE handle, OVERLAPPED &overlapped, DWORD &bytes, const char *what) {
            HANDLE events[2] = {overlapped.hEvent, m_stopEvent};
            const DWORD waited = WaitForMultipleObjects(2, events, FALSE, INFINITE);
            if (waited != WAIT_OBJECT_0) {
                CancelIoEx(handle, &overlapped);
                GetOverlappedResult(handle, &overlapped, &bytes, TRUE);
                return IoResult::stopped;
            }
            if (!GetOverlappedResult(handle, &overlapped, &bytes, FALSE)) {
                const DWORD code = GetLastError();
                if (code == ERROR_MORE_DATA) {
                    return IoResult::moreData;
                }
                fail(winError(what, code));
                return IoResult::failed;
            }
            return IoResult::ok;
        }

        void writeLoop() {
            OVERLAPPED overlapped = {};
            overlapped.hEvent = CreateEventA(nullptr, TRUE, FALSE, nullptr);
            if (overlapped.hEvent == nullptr) {
                fail(winError("CreateEvent", GetLastError()));
                return;
            }

            while (true) {
                std::string message;
                {
                    std::unique_lock<std::mutex> lock(m_mutex);
                    m_outCondition.wait(lock, [this] { return m_stopping || !m_outbox.empty(); });
                    if (m_stopping) {
                        break;
                    }
                    message = std::move(m_outbox.front());
                    m_outbox.pop_front();
                }

                ResetEvent(overlapped.hEvent);
                if (!WriteFile(m_writeHandle, message.data(), static_cast<DWORD>(message.size()), nullptr, &overlapped)) {
                    const DWORD code = GetLastError();
                    if (code != ERROR_IO_PENDING) {
                        fail(winError("WriteFile", code));
                        break;
                    }
                }
                DWORD written = 0;
                const IoResult result = waitIo(m_writeHandle, overlapped, written, "WriteFile");
                if (result != IoResult::ok) {
                    break;
                }
                ++m_sent;
            }

            CloseHandle(overlapped.hEvent);
        }

        void readLoop() {
            OVERLAPPED overlapped = {};
            overlapped.hEvent = CreateEventA(nullptr, TRUE, FALSE, nullptr);
            if (overlapped.hEvent == nullptr) {
                fail(winError("CreateEvent", GetLastError()));
                return;
            }
            std::vector<char> buffer(READ_CHUNK);
            std::string message;

            while (true) {
                ResetEvent(overlapped.hEvent);
                if (!ReadFile(m_readHandle, buffer.data(), READ_CHUNK, nullptr, &overlapped)) {
                    const DWORD code = GetLastError();
                    if (code != ERROR_IO_PENDING && code != ERROR_MORE_DATA) {
                        fail(winError("ReadFile", code));
                        break;
                    }
                }
                DWORD bytes = 0;
                const IoResult result = waitIo(m_readHandle, overlapped, bytes, "ReadFile");
                if (result == IoResult::stopped || result == IoResult::failed) {
                    break;
                }
                message.append(buffer.data(), bytes);
                if (result == IoResult::moreData) {
                    continue; // rest of the same pipe message follows
                }

                // The TeamSpeak plugin sends the terminating NUL as part of the message.
                while (!message.empty() && message.back() == '\0') {
                    message.pop_back();
                }
                if (!message.empty()) {
                    deliver(message);
                }
                message.clear();
            }

            CloseHandle(overlapped.hEvent);
        }

        void deliver(const std::string &message) {
            ++m_received;
            if (m_delivery == Delivery::callback) {
                const callback_t callback = g_callback.load();
                if (callback != nullptr) {
                    // Arma accepts a limited number of callbacks per frame and returns -1 when full.
                    while (callback(CALLBACK_NAME, "msg", message.c_str()) < 0) {
                        if (WaitForSingleObject(m_stopEvent, 1) == WAIT_OBJECT_0) {
                            return;
                        }
                    }
                    return;
                }
            }

            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_inbox.size() >= MAX_QUEUED_MESSAGES) {
                m_inbox.pop_front();
                ++m_dropped;
            }
            m_inbox.push_back(message);
        }

        std::mutex m_controlMutex; // serializes connect/close
        std::mutex m_mutex;        // guards queues and state below
        std::condition_variable m_outCondition;
        std::deque<std::string> m_outbox;
        std::deque<std::string> m_inbox;
        std::string m_failReason;
        bool m_closing = false; // explicit close cancels even a pending failure notification
        bool m_stopping = false;
        bool m_failReported = false;
        std::atomic<bool> m_failed{false};
        std::atomic<bool> m_connected{false};
        std::atomic<Delivery> m_delivery{Delivery::poll};

        std::atomic<std::uint64_t> m_sent{0};
        std::atomic<std::uint64_t> m_received{0};
        std::atomic<std::uint64_t> m_dropped{0};

        HANDLE m_stopEvent = nullptr;
        HANDLE m_readHandle = INVALID_HANDLE_VALUE;
        HANDLE m_writeHandle = INVALID_HANDLE_VALUE;
        std::thread m_readThread;
        std::thread m_writeThread;
    };

    // Never destroyed: running threads must not meet a destructor during process shutdown.
    PipeClient &pipe() {
        static PipeClient *const instance = new PipeClient();
        return *instance;
    }
}

void __stdcall RVExtensionVersion(char *output, int outputSize) {
    writeOutput(output, outputSize, ACRE_VERSION);
}

void __stdcall RVExtensionRegisterCallback(int (*callbackProc)(char const *name, char const *function, char const *data)) {
    g_callback = callbackProc;
}

int __stdcall RVExtensionArgs(char *output, int outputSize, const char *function, const char **argv, int argc) {
    writeOutput(output, outputSize, "");
    const std::string command(function != nullptr ? function : "");

    if (command == "connect") {
        const std::string result = pipe().connect(Delivery::callback);
        writeOutput(output, outputSize, result);
        return (result == "1") ? 0 : 1;
    }
    if (command == "send") {
        // Stops at the first message that cannot be queued, so the accepted messages are always
        // a prefix of the arguments and the caller can resend the rest without reordering.
        int result = 0;
        int queued = 0;
        for (int i = 0; i < argc; ++i) {
            result = pipe().send(unquote(argv[i]));
            if (result != 0) {
                break;
            }
            ++queued;
        }
        writeOutput(output, outputSize, std::to_string(queued));
        return result;
    }
    if (command == "close" || command == "reset") {
        pipe().close();
        writeOutput(output, outputSize, "1");
        return 0;
    }
    if (command == "status") {
        writeOutput(output, outputSize, pipe().status());
        return 0;
    }
    if (command == "version") {
        writeOutput(output, outputSize, ACRE_VERSION);
        return 0;
    }
    return -1;
}

void __stdcall RVExtension(char *output, int outputSize, const char *function) {
    writeOutput(output, outputSize, "");
    const std::string functionStr(function != nullptr ? function : "");
    if (functionStr.empty() || !isdigit(static_cast<unsigned char>(functionStr[0]))) {
        return;
    }

    size_t idLength = 1U;
    if (functionStr.length() > 1U && isdigit(static_cast<unsigned char>(functionStr[1]))) {
        idLength = 2U;
    }
    const int command = atoi(functionStr.substr(0U, idLength).c_str());
    const std::string params = functionStr.substr(idLength);

    switch (command) {
        case PIPE_COMMAND_OPEN: {
            writeOutput(output, outputSize, pipe().connect(Delivery::poll));
            return;
        }
        case PIPE_COMMAND_CLOSE:
        case PIPE_COMMAND_RESET: {
            pipe().close();
            return;
        }
        case PIPE_COMMAND_WRITE: {
            if (!pipe().isConnected()) {
                writeOutput(output, outputSize, "-1");
                return;
            }
            writeOutput(output, outputSize, (pipe().send(params) == 0) ? "1" : "0");
            return;
        }
        case PIPE_COMMAND_READ: {
            writeOutput(output, outputSize, pipe().poll());
            return;
        }
        default:
            return;
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    (void) hModule;
    if (ul_reason_for_call == DLL_PROCESS_DETACH && lpReserved == nullptr) {
        // FreeLibrary: ask the I/O threads to stop. On process exit (lpReserved != nullptr) they are already gone.
        pipe().signalStop();
    }
    return TRUE;
}
