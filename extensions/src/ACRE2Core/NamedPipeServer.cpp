#include "NamedPipeServer.h"
#include "TextMessage.h"
#include <sddl.h>
#include "Log.h"
#include "Engine.h"

#include <chrono>
#include <vector>

namespace {
    // Slice length for waits, so connection state and channel switches are checked regularly.
    constexpr DWORD WAIT_SLICE_MS = 100U;
    // Messages larger than this are discarded (normal messages are well below 1 KiB).
    constexpr size_t MAX_MESSAGE_SIZE = 1024U * 1024U;
    // Pipe buffer sizes (advisory), large enough to absorb bursts of speaking updates.
    constexpr DWORD PIPE_BUFFER_SIZE = 65536U;
    // Creating a pipe whose name is still held is retried for this long (attempts x delay) before asking the user.
    constexpr int PIPE_CREATE_ATTEMPTS = 30;
    constexpr DWORD PIPE_CREATE_RETRY_MS = 100U;

    using clock_type = std::chrono::steady_clock;

    // Radio background: the game's process ID from its pipe connection (0 when Windows cannot tell)
    constexpr std::chrono::seconds kProcessLookupRetry{2};
    uint32_t gameProcessId(const HANDLE pipe) {
        ULONG processId = 0;
        if (!GetNamedPipeClientProcessId(pipe, &processId)) {
            return 0;
        }
        return static_cast<uint32_t>(processId);
    }

    bool timedOut(const clock_type::time_point &since) {
        return (clock_type::now() - since) > std::chrono::milliseconds(PIPE_TIMEOUT);
    }

    bool servedByManpack(const std::string &fromPipeName) {
        const HANDLE mark = OpenMutexA(SYNCHRONIZE, FALSE, CNamedPipeServer::manpackMark(fromPipeName).c_str());
        if (mark == nullptr) {
            return GetLastError() == ERROR_ACCESS_DENIED; // Manpack runs as administrator, TeamSpeak does not
        }
        CloseHandle(mark);
        return true;
    }
}

std::string CNamedPipeServer::manpackMark(const std::string &fromPipeName) {
    return "Local\\" + fromPipeName.substr(fromPipeName.rfind('\\') + 1) + "_manpack";
}

CNamedPipeServer::CNamedPipeServer(std::string fromPipeName, std::string toPipeName) {
    this->setConnectedWrite(false);
    this->setConnectedRead(false);
    this->setPipeHandleWrite(INVALID_HANDLE_VALUE);
    this->setPipeHandleRead(INVALID_HANDLE_VALUE);
    this->setShuttingDown(false);

    this->setFromPipeName(fromPipeName);
    this->setToPipeName(toPipeName);

    this->m_shutdownEvent = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    this->m_sendEvent = CreateEventA(nullptr, FALSE, FALSE, nullptr);
}

CNamedPipeServer::~CNamedPipeServer( void ) {
    this->shutdown();
    this->clearSendQueue();
    if (this->m_shutdownEvent != nullptr) {
        CloseHandle(this->m_shutdownEvent);
    }
    if (this->m_sendEvent != nullptr) {
        CloseHandle(this->m_sendEvent);
    }
}

// Security descriptor of the game pipes: only the current Windows user (elevated or not), SYSTEM and elevated
// administrators may open them. The default integrity label (medium) keeps sandboxed low integrity processes out.
// Returns null when it cannot be built. The caller must then not create the pipe: the default security of a named pipe
// lets Everyone read it. Free with LocalFree.
PSECURITY_DESCRIPTOR CNamedPipeServer::createPipeSecurity() {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        LOG("OpenProcessToken failed: %u", GetLastError());
        return nullptr;
    }
    DWORD size = 0;
    GetTokenInformation(token, TokenUser, nullptr, 0, &size);
    std::vector<unsigned char> userBuffer(size);
    const bool gotUser = (size != 0) && GetTokenInformation(token, TokenUser, userBuffer.data(), size, &size);
    CloseHandle(token);
    if (!gotUser) {
        LOG("GetTokenInformation failed: %u", GetLastError());
        return nullptr;
    }

    LPSTR userSid = nullptr;
    if (!ConvertSidToStringSidA(reinterpret_cast<TOKEN_USER *>(userBuffer.data())->User.Sid, &userSid)) {
        LOG("ConvertSidToStringSid failed: %u", GetLastError());
        return nullptr;
    }
    // D:P protected DACL, GA generic all for the user, SY local system, BA administrators
    const std::string sddl = std::string("D:P(A;;GA;;;") + userSid + ")(A;;GA;;;SY)(A;;GA;;;BA)";
    LocalFree(userSid);

    PSECURITY_DESCRIPTOR descriptor = nullptr;
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorA(sddl.c_str(), SDDL_REVISION_1, &descriptor, nullptr)) {
        LOG("ConvertStringSecurityDescriptorToSecurityDescriptor failed: %u", GetLastError());
        return nullptr;
    }
    return descriptor;
}

HANDLE CNamedPipeServer::createPipe(const std::string &name, const char *label) {
    const PSECURITY_DESCRIPTOR descriptor = createPipeSecurity();
    if (descriptor == nullptr) {
        // Never fall back to the default security: it grants Everyone read access to the game's traffic
        char errstr[512];
        _snprintf_s(errstr, sizeof(errstr), "Could not set up the access rights of the game %s pipe, so it was not "
            "created and TRE cannot talk to Arma 3.\nRestart TeamSpeak. See the TeamSpeak client log for the cause.", label);
        LOG("Game %s pipe not created: no security descriptor", label);
        MessageBoxA(NULL, errstr, "TRE Error", MB_OK | MB_ICONEXCLAMATION);
        return INVALID_HANDLE_VALUE;
    }
    SECURITY_ATTRIBUTES sa = { sizeof(SECURITY_ATTRIBUTES), descriptor, FALSE };

    while (true) {
        // One instance, created by us before anyone else (FILE_FLAG_FIRST_PIPE_INSTANCE fails if another process
        // already holds the name), and only for clients on this computer. When the plugin is restarted while the game
        // is running, the game's old connection keeps the name for a moment until it notices: retry quietly first.
        HANDLE handle = INVALID_HANDLE_VALUE;
        DWORD error = ERROR_SUCCESS;
        for (int attempt = 0; attempt < PIPE_CREATE_ATTEMPTS; ++attempt) {
            handle = CreateNamedPipeA(
                name.c_str(),
                PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
                PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
                1,
                PIPE_BUFFER_SIZE,
                PIPE_BUFFER_SIZE,
                0,
                &sa
            );
            if (handle != INVALID_HANDLE_VALUE) {
                break;
            }
            error = GetLastError();
            if ((error != ERROR_ACCESS_DENIED) && (error != ERROR_PIPE_BUSY)) {
                break;
            }
            Sleep(PIPE_CREATE_RETRY_MS);
        }
        if (handle != INVALID_HANDLE_VALUE) {
            LocalFree(descriptor);
            return handle;
        }

        if (servedByManpack(this->getFromPipeName())) {
            // Both voice apps are open, which is fine: TeamSpeak stays usable, only without TRE
            if (MessageBoxA(NULL, "TRE is already running in Manpack, and only one voice app can be connected to Arma 3.\n\n"
                    "To play with TeamSpeak, disconnect or close Manpack and click Retry.\n"
                    "To play with Manpack, click Cancel. TeamSpeak keeps working, just without TRE. Reconnect to a server to bring TRE back.",
                    "TRE", MB_RETRYCANCEL | MB_ICONINFORMATION) == IDRETRY) {
                continue;
            }
            LOG("Game %s pipe not created: TRE in Manpack has it", label);
            LocalFree(descriptor);
            return INVALID_HANDLE_VALUE;
        }

        char errstr[1024];
        _snprintf_s(errstr, sizeof(errstr), "Conflicting game %s pipe detected, could not create pipe!\n"
            "Another program (or a second TeamSpeak) is using it. Close it and click Retry.\nERROR CODE: %d", label, error);
        const int ret = MessageBoxA(NULL, errstr, "TRE Error", MB_RETRYCANCEL | MB_ICONEXCLAMATION);
        if (ret != IDRETRY) {
            LocalFree(descriptor);
            TerminateProcess(GetCurrentProcess(), 0);
            return INVALID_HANDLE_VALUE;
        }
    }
}

acre::Result CNamedPipeServer::initialize() {
    // this end LISTENS and CREATES the pipes, then two threads serve them
    LOG("Opening game pipe...");
    if (this->m_shutdownEvent == nullptr || this->m_sendEvent == nullptr) {
        LOG("Pipe events could not be created");
        return acre::Result::error;
    }
    ResetEvent(this->m_shutdownEvent);

    const HANDLE writeHandle = this->createPipe(this->getFromPipeName(), "write");
    const HANDLE readHandle = (writeHandle != INVALID_HANDLE_VALUE)
        ? this->createPipe(this->getToPipeName(), "read") : INVALID_HANDLE_VALUE;
    if ((writeHandle == INVALID_HANDLE_VALUE) || (readHandle == INVALID_HANDLE_VALUE)) {
        if (writeHandle != INVALID_HANDLE_VALUE) {
            CloseHandle(writeHandle);
        }
        LOG("Game pipe opening failed");
        return acre::Result::error;
    }

    this->setPipeHandleRead(readHandle);
    this->setPipeHandleWrite(writeHandle);

    LOG("Game pipe opening successful. [%d & %d]", this->getPipeHandleRead(), this->getPipeHandleWrite());

    this->m_sendThread = std::thread(&CNamedPipeServer::sendLoop, this);
    this->m_readThread = std::thread(&CNamedPipeServer::readLoop, this);
    return acre::Result::ok;
}

acre::Result CNamedPipeServer::shutdown(void) {
    this->setShuttingDown(true);

    this->setConnectedWrite(false);
    this->setConnectedRead(false);

    // Wakes both threads from any wait (connect, read, write or idle)
    SetEvent(this->m_shutdownEvent);

    // Read initiates the full shutdown, so we wait for it first.
    if (this->m_readThread.joinable()) {
        this->m_readThread.join();
    }
    if (this->m_sendThread.joinable()) {
        this->m_sendThread.join();
    }

    if (this->getPipeHandleRead() != INVALID_HANDLE_VALUE) {
        CloseHandle(this->getPipeHandleRead());
        this->setPipeHandleRead(INVALID_HANDLE_VALUE);
    }
    if (this->getPipeHandleWrite() != INVALID_HANDLE_VALUE) {
        CloseHandle(this->getPipeHandleWrite());
        this->setPipeHandleWrite(INVALID_HANDLE_VALUE);
    }

    this->setShuttingDown(false);

    return acre::Result::ok;
}

// Waits until the game connects to the pipe. Returns false on shutdown or error.
bool CNamedPipeServer::waitForClient(HANDLE pipe, OVERLAPPED &overlapped) {
    ResetEvent(overlapped.hEvent);
    if (ConnectNamedPipe(pipe, &overlapped)) {
        return true;
    }

    const DWORD error = GetLastError();
    if (error == ERROR_PIPE_CONNECTED) {
        return true;
    }
    if (error != ERROR_IO_PENDING) {
        // ERROR_NO_DATA: the client already closed its end. Reset the instance and listen again.
        DisconnectNamedPipe(pipe);
        WaitForSingleObject(this->m_shutdownEvent, WAIT_SLICE_MS);
        return false;
    }

    HANDLE events[2] = { overlapped.hEvent, this->m_shutdownEvent };
    if (WaitForMultipleObjects(2, events, FALSE, INFINITE) != WAIT_OBJECT_0) {
        DWORD ignored = 0;
        CancelIoEx(pipe, &overlapped);
        GetOverlappedResult(pipe, &overlapped, &ignored, TRUE);
        return false;
    }

    DWORD ignored = 0;
    if (!GetOverlappedResult(pipe, &overlapped, &ignored, FALSE)) {
        DisconnectNamedPipe(pipe);
        return false;
    }
    return true;
}

// Waits up to timeoutMs for an overlapped operation. On timeout the operation stays pending.
// On shutdown the operation is cancelled before returning.
CNamedPipeServer::IoResult CNamedPipeServer::waitIo(HANDLE pipe, OVERLAPPED &overlapped, DWORD &bytes, const DWORD timeoutMs) {
    HANDLE events[2] = { overlapped.hEvent, this->m_shutdownEvent };
    const DWORD waited = WaitForMultipleObjects(2, events, FALSE, timeoutMs);
    if (waited == WAIT_TIMEOUT) {
        return IoResult::timeout;
    }
    if (waited != WAIT_OBJECT_0) {
        CancelIoEx(pipe, &overlapped);
        GetOverlappedResult(pipe, &overlapped, &bytes, TRUE);
        return IoResult::stopped;
    }
    if (!GetOverlappedResult(pipe, &overlapped, &bytes, FALSE)) {
        const DWORD error = GetLastError();
        if (error == ERROR_MORE_DATA) {
            return IoResult::moreData;
        }
        if ((error != ERROR_BROKEN_PIPE) && (error != ERROR_PIPE_NOT_CONNECTED)) {
            LOG("Pipe I/O failed, [%d]", error);
        }
        return IoResult::failed;
    }
    return IoResult::ok;
}

void CNamedPipeServer::dispatchMessage(std::string &message) {
    // The game does not send a terminating NUL, but tolerate one.
    while (!message.empty() && message.back() == '\0') {
        message.pop_back();
    }
    if (message.empty()) {
        return;
    }

    IMessage *const msg = new CTextMessage(&message[0], message.size());
    if (msg->getProcedureName()) {
        // Do not free msg, this is deleted inside runProcedure()
        CEngine::getInstance()->getRpcEngine()->runProcedure(this, msg);
    } else {
        delete msg;
    }
}

void CNamedPipeServer::clearSendQueue() {
    std::lock_guard<std::mutex> lock(m_sendMutex);
    m_sendQueue.clear();
}

acre::Result CNamedPipeServer::sendLoop() {
    OVERLAPPED overlapped = {};
    overlapped.hEvent = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    if (overlapped.hEvent == nullptr) {
        LOG("sendLoop: CreateEvent failed: %d", GetLastError());
        return acre::Result::error;
    }
    const HANDLE pipe = this->getPipeHandleWrite();

    while (!this->getShuttingDown()) {
        if (!this->waitForClient(pipe, overlapped)) {
            continue;
        }
        LOG("Client write connected");
        CEngine::getInstance()->getSoundEngine()->onClientGameConnected();
        this->setConnectedWrite(true);

        clock_type::time_point lastSend = clock_type::now();
        while (this->getConnectedWrite() && !this->getShuttingDown()) {
            if (timedOut(lastSend)) {
                LOG("No send message for %d seconds, disconnecting", (PIPE_TIMEOUT / 1000));
                this->setConnectedWrite(false);
                break;
            }

            std::unique_ptr<IMessage> msg;
            {
                std::lock_guard<std::mutex> lock(m_sendMutex);
                if (!m_sendQueue.empty()) {
                    msg = std::move(m_sendQueue.front());
                    m_sendQueue.pop_front();
                }
            }
            if (!msg) {
                HANDLE events[2] = { this->m_sendEvent, this->m_shutdownEvent };
                WaitForMultipleObjects(2, events, FALSE, WAIT_SLICE_MS);
                continue;
            }
            lastSend = clock_type::now();

            const DWORD size = (DWORD)strlen((char *)msg->getData()) + 1;
            if (size > 3) {
                ResetEvent(overlapped.hEvent);
                bool pending = true;
                if (!WriteFile(pipe, msg->getData(), size, nullptr, &overlapped)) {
                    const DWORD error = GetLastError();
                    if (error != ERROR_IO_PENDING) {
                        LOG("WriteFile failed, [%d]", error);
                        this->setConnectedWrite(false);
                        pending = false;
                    }
                }
                // The game reads continuously; wait in slices so a disconnect or shutdown is noticed.
                while (pending) {
                    DWORD written = 0;
                    const IoResult result = this->waitIo(pipe, overlapped, written, WAIT_SLICE_MS);
                    if (result == IoResult::timeout) {
                        if (this->getConnectedWrite() && !this->getShuttingDown()) {
                            continue;
                        }
                        CancelIoEx(pipe, &overlapped);
                        GetOverlappedResult(pipe, &overlapped, &written, TRUE);
                    } else if (result != IoResult::ok) {
                        this->setConnectedWrite(false);
                    }
                    pending = false;
                }
            }
        }
        clearSendQueue();
        LOG("Write loop disconnected");
        DisconnectNamedPipe(pipe);
    }
    CloseHandle(overlapped.hEvent);
    TRACE("Sending thread terminating");

    return acre::Result::ok;
}

acre::Result CNamedPipeServer::readLoop() {
    OVERLAPPED overlapped = {};
    overlapped.hEvent = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    if (overlapped.hEvent == nullptr) {
        LOG("readLoop: CreateEvent failed: %d", GetLastError());
        return acre::Result::error;
    }
    const HANDLE pipe = this->getPipeHandleRead();
    std::vector<char> buffer(BUFSIZE);
    std::string message;

    while (!this->getShuttingDown()) {
        if (!this->waitForClient(pipe, overlapped)) {
            continue;
        }
        LOG("Client read connected");
        CEngine::getInstance()->getClient()->updateShouldSwitchTS3Channel(false);
        CEngine::getInstance()->getClient()->unMuteAll();
        CEngine::getInstance()->getSoundEngine()->onClientGameConnected();
        // The game's process: the radio background captures its sound. Voice works without it; when Windows cannot
        // tell the process yet, the lookup is tried again every kProcessLookupRetry while the game stays connected.
        uint32_t processId = gameProcessId(pipe);
        if (processId == 0) {
            LOG("Radio background: cannot get the game's process ID (%d), trying again", GetLastError());
        }
        CEngine::getInstance()->getSoundEngine()->setGameProcess(processId);
        clock_type::time_point nextProcessLookup = clock_type::now() + kProcessLookupRetry;
        // A peer command that slipped past the disconnect may have left a speaker behind; none can be current yet
        CEngine::getInstance()->clearRemoteSpeakers();
        this->setConnectedRead(true);

        clock_type::time_point lastMessage = clock_type::now();
        bool readPending = false;
        bool discarding = false;
        message.clear();

        while (this->getConnectedRead() && !this->getShuttingDown()) {
            //Run channel switch to server channel
            if (CEngine::getInstance()->getClient()->shouldSwitchTS3Channel()) {
                CEngine::getInstance()->getClient()->moveToServerTS3Channel();
            }

            if (processId == 0 && clock_type::now() >= nextProcessLookup) {
                nextProcessLookup = clock_type::now() + kProcessLookupRetry;
                processId = gameProcessId(pipe);
                if (processId != 0) {
                    LOG("Radio background: game process ID found (%u)", processId);
                    CEngine::getInstance()->getSoundEngine()->setGameProcess(processId);
                }
            }

            if (!readPending) {
                ResetEvent(overlapped.hEvent);
                if (!ReadFile(pipe, buffer.data(), (DWORD)buffer.size(), nullptr, &overlapped)) {
                    const DWORD error = GetLastError();
                    if ((error != ERROR_IO_PENDING) && (error != ERROR_MORE_DATA)) {
                        if ((error != ERROR_BROKEN_PIPE) && (error != ERROR_PIPE_NOT_CONNECTED)) {
                            LOG("ReadFile failed, [%d]", error);
                        }
                        break;
                    }
                }
                readPending = true;
            }

            DWORD bytes = 0;
            const IoResult result = this->waitIo(pipe, overlapped, bytes, WAIT_SLICE_MS);
            if (result == IoResult::timeout) {
                if (timedOut(lastMessage)) {
                    LOG("No read message for %d seconds, disconnecting", (PIPE_TIMEOUT / 1000));
                    break;
                }
                continue;
            }
            readPending = false;
            if ((result == IoResult::stopped) || (result == IoResult::failed)) {
                break;
            }

            if (!discarding) {
                message.append(buffer.data(), bytes);
                if (message.size() > MAX_MESSAGE_SIZE) {
                    LOG("Discarding oversized message (%d bytes)", (int32_t)message.size());
                    message.clear();
                    discarding = true;
                }
            }
            if (result == IoResult::moreData) {
                continue; // rest of the same pipe message follows
            }

            if (!discarding) {
                this->dispatchMessage(message);
            }
            message.clear();
            discarding = false;
            lastMessage = clock_type::now();
        }

        if (readPending) {
            DWORD ignored = 0;
            CancelIoEx(pipe, &overlapped);
            GetOverlappedResult(pipe, &overlapped, &ignored, TRUE);
        }

        // Kill the write pipe along with ourselves, because we master shutdown/startup
        this->setConnectedWrite(false);
        this->setConnectedRead(false);
        DisconnectNamedPipe(pipe);

        CEngine::getInstance()->getClient()->releaseGameInput();
        // Peer stops are not accepted while the game is away: forget their transmissions now
        CEngine::getInstance()->clearRemoteSpeakers();
        //Run channel switch to original channel
        CEngine::getInstance()->getClient()->moveToPreviousTS3Channel();
        CEngine::getInstance()->getSoundEngine()->onClientGameDisconnected();
        LOG("Client disconnected");
        CEngine::getInstance()->getClient()->unMuteAll();

        // Clear the send queue since client disconnected
        this->clearSendQueue();

        // send an event that we have disconnected
        if (CEngine::getInstance()->getExternalServer()->getConnected()) {
            CEngine::getInstance()->getExternalServer()->sendMessage(
                CTextMessage::formatNewMessage("ext_reset",
                    "%d,",
                    CEngine::getInstance()->getSelf()->getId()
                )
            );
        }
    }

    CloseHandle(overlapped.hEvent);
    TRACE("Receiving thread terminating");

    return acre::Result::ok;
}

acre::Result CNamedPipeServer::sendMessage( IMessage *message ) {
    std::unique_ptr<IMessage> pending(message);
    std::lock_guard<std::mutex> lock(m_sendMutex);
    // Check under the same lock as disconnect cleanup. The read pipe accepts the
    // first game RPCs before the write thread necessarily finishes connecting.
    if (!pending || !getConnectedRead() || getShuttingDown() || m_sendQueue.size() >= maxPendingMessages) {
        return acre::Result::error;
    }
    m_sendQueue.push_back(std::move(pending));
    SetEvent(m_sendEvent);
    return acre::Result::ok;
}
