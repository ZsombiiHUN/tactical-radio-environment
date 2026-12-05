
#include "Log.h"

#include <chrono>
#include <ctime>

Log *g_Log = nullptr;

Log::Log(const char * const logFile) {
   
    if (logFile == nullptr) {
        return;
    }

    this->logOutput.open(logFile, std::ios_base::out | std::ios_base::app);
}

Log::~Log(void) {
    std::unique_lock<std::mutex> lock(m_criticalMutex, std::defer_lock);
    lock.lock();
    lock.unlock();
    if (logOutput.is_open()) {
        logOutput.close();
    }
}
size_t Log::Write(const acre::LogLevel msgType, char *function, const uint32_t line, const char *format, ...) {
    char buffer[4097], tbuffer[1024];
    va_list va;

    if (this == NULL) {
        return static_cast<size_t>(acre::LogLevel::Error);
    }

    if (!this->logOutput.is_open()) {
        return static_cast<size_t>(acre::LogLevel::Error);
    }

    buffer[0] = 0x00;

    const std::chrono::system_clock::time_point systemClock = std::chrono::system_clock::now();
    const std::time_t logTime = std::chrono::system_clock::to_time_t(systemClock);
    struct tm *localTime = localtime(&logTime);

    // Get the milliseconds
    const std::chrono::duration<double> timeSinceEpoch = systemClock.time_since_epoch();
    std::chrono::seconds::rep milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(timeSinceEpoch).count() % 1000;

    // Every append below is bounded by the space left in buffer; output that does not fit is truncated.
    snprintf(buffer, sizeof(buffer), "[%d:%d:%d.%lld] ", localTime->tm_hour, localTime->tm_min, localTime->tm_sec, static_cast<long long>(milliseconds));

#ifdef _TRACE
    tbuffer[0] = 0x00;
    snprintf(tbuffer, sizeof(tbuffer), "(%s():%u) - ", function, line);
    strncat_s(buffer, sizeof(buffer), tbuffer, _TRUNCATE);
    tbuffer[0] = 0x00;
#endif

    va_start(va, format);
    vsnprintf(tbuffer, sizeof(tbuffer), format, va);
    va_end(va);

    // Keep room for the line ending
    strncat_s(buffer, sizeof(buffer) - 2, tbuffer, _TRUNCATE);
    strncat_s(buffer, sizeof(buffer), "\r\n", _TRUNCATE);
    const size_t ret = strlen(buffer);

    std::unique_lock<std::mutex> lock(m_criticalMutex, std::defer_lock);
    lock.lock();
    this->logOutput.write(buffer, ret);
    this->logOutput.flush();
    lock.unlock();
   
    // test debug, print it too
    printf("%s", buffer);

    if (msgType == acre::LogLevel::Error) {
        MessageBoxA(NULL, buffer, "CRITICAL ERROR", MB_OK);
    }

    return(ret);
}
size_t Log::PopMessage(const acre::LogLevel msgType, const char *format, ...) {
    char buffer[4097];
    va_list va;
        
    memset(buffer, 0x00, sizeof(buffer));
    va_start(va, format);
    int32_t ret = vsnprintf(buffer, 4096, format, va);
    va_end(va);

    ret = MessageBoxA(NULL, buffer, "Log Message", MB_ICONINFORMATION | MB_OK);

    return(ret);
}
