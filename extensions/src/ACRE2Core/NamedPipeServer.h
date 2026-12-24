#pragma once

#include "compat.h"
#include "Macros.h"
#include "Lockable.h"
#include "Types.h"
#include "IMessage.h"
#include "IServer.h"

#include <deque>
#include <mutex>
#include <memory>
#include <atomic>
#include <thread>
#include <algorithm>
#include <set>
#include <string>

/*
 * TeamSpeak side of the Arma <-> TeamSpeak named pipe bridge.
 *
 * Both pipes use overlapped I/O: the threads sleep on events (data, new outgoing message or shutdown)
 * instead of polling, so every queued message is handled as soon as it arrives.
 */
class CNamedPipeServer : public IServer, public CLockable {
public:
    CNamedPipeServer(std::string fromPipeName, std::string toPipeName);
    ~CNamedPipeServer(void);

    acre::Result readLoop();
    acre::Result sendLoop();

    acre::Result initialize( void );
    acre::Result shutdown( void );

    acre::Result handleMessage(unsigned char *data) { (void) data; return acre::Result::notImplemented; }

    acre::Result sendMessage( IMessage *message );

    acre::Result release( void ) { return acre::Result::ok; };

    // Name of the mutex that exists while TRE in Manpack serves this game pipe, so that TRE in TeamSpeak can tell
    static std::string manpackMark(const std::string &fromPipeName);

    DECLARE_MEMBER(HANDLE, PipeHandleRead);
    DECLARE_MEMBER(HANDLE, PipeHandleWrite);
    DECLARE_MEMBER(std::string, FromPipeName);
    DECLARE_MEMBER(std::string, ToPipeName);

    inline void setConnectedWrite(const bool value) { m_connectedWrite = value; }
    inline bool getConnectedWrite() const { return m_connectedWrite; }

    inline void setConnectedRead(const bool value) { m_connectedRead = value; }
    inline bool getConnectedRead() const { return m_connectedRead; }

    inline void setShuttingDown(const bool value) { m_shuttingDown = value; }
    inline bool getShuttingDown() const { return m_shuttingDown; }

    inline void setId(const acre::id_t value) final { m_id = value; }
    inline acre::id_t getId() const final { return m_id; }

    bool getConnected() const final { return (getConnectedRead() && getConnectedWrite()); };
    void setConnected(bool value) final { setConnectedRead(value); setConnectedWrite(value); };

protected:
    acre::id_t        m_id;
    std::atomic<bool> m_connectedWrite;
    std::atomic<bool> m_connectedRead;
    std::atomic<bool> m_shuttingDown;

private:
    enum class IoResult { ok, moreData, timeout, stopped, failed };

    static PSECURITY_DESCRIPTOR createPipeSecurity();
    HANDLE createPipe(const std::string &name, const char *label);
    bool waitForClient(HANDLE pipe, OVERLAPPED &overlapped);
    IoResult waitIo(HANDLE pipe, OVERLAPPED &overlapped, DWORD &bytes, DWORD timeoutMs);
    void dispatchMessage(std::string &message);
    void clearSendQueue();

    // A stalled game must not retain an unlimited history of voice events.
    static constexpr size_t maxPendingMessages = 8192;
    std::mutex m_sendMutex;
    std::deque<std::unique_ptr<IMessage>> m_sendQueue;
    std::thread m_readThread;
    std::thread m_sendThread;
    HANDLE m_shutdownEvent;  // manual reset, wakes both threads on shutdown
    HANDLE m_sendEvent;      // auto reset, set when a message is queued
};
