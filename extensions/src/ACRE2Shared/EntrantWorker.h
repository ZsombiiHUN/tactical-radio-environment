#pragma once

#include "Types.h"
#include "Lockable.h"
#include "Macros.h"

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <queue>
#include <thread>

/*
 * Runs queued items on a worker thread, in order.
 *
 * The worker sleeps until an item is queued and then processes everything that is waiting.
 * (It used to take one item per Sleep(1), about 15.6 ms with the default Windows timer resolution,
 * which capped all game -> TeamSpeak messages at roughly 64 per second.)
 * Each item is processed while holding the CLockable lock, as before, so non-entrant callers that
 * take the same lock stay mutually exclusive with the worker.
 */
template<typename T> class TEntrantWorker : public CLockable {
public:
    TEntrantWorker() {
        this->setRunning(false);
        this->setShuttingDown(false);
    }
    ~TEntrantWorker() {

    }

    acre::Result startWorker(void) {
        {
            std::lock_guard<std::mutex> lock(m_queueMutex);
            setShuttingDown(false);
            std::queue<T>().swap(m_processQueue); // Clear the queue
        }
        m_workerThread = std::thread(&TEntrantWorker::exWorkerThread, this);
        setRunning(true);
        return acre::Result::ok;
    }

    acre::Result stopWorker(void) {
        {
            std::lock_guard<std::mutex> lock(m_queueMutex);
            setShuttingDown(true);
        }
        m_queueCondition.notify_all();
        setRunning(false);
        if (m_workerThread.joinable()) {
            m_workerThread.join();
        }
        {
            std::lock_guard<std::mutex> lock(m_queueMutex);
            std::queue<T>().swap(m_processQueue); // Clear the queue
            setShuttingDown(false);
        }

        return acre::Result::ok;
    }

    // Queues an item and wakes the worker.
    void enqueue(T item) {
        {
            std::lock_guard<std::mutex> lock(m_queueMutex);
            m_processQueue.push(item);
        }
        m_queueCondition.notify_one();
    }

    acre::Result exWorkerThread() {
        while (true) {
            std::queue<T> batch;
            {
                std::unique_lock<std::mutex> lock(m_queueMutex);
                m_queueCondition.wait(lock, [this] { return getShuttingDown() || !m_processQueue.empty(); });
                if (getShuttingDown()) {
                    break;
                }
                batch.swap(m_processQueue);
            }
            while (!batch.empty()) {
                const T item = batch.front();
                batch.pop();
                LOCK(this);
                exProcessItem(item);
                UNLOCK(this);
            }
        }
        return acre::Result::ok;
    }

    virtual acre::Result exProcessItem(T) = 0;

    virtual inline void setShuttingDown(const bool value) { m_shuttingDown = value; }
    virtual inline bool getShuttingDown() const { return m_shuttingDown; }
    virtual inline void setRunning(const bool value) { m_running = value; }
    virtual inline bool getRunning() const { return m_running; }

protected:
    std::thread m_workerThread;
    std::queue<T> m_processQueue;
    std::mutex m_queueMutex;
    std::condition_variable m_queueCondition;

    std::atomic<bool> m_shuttingDown;
    std::atomic<bool> m_running;
};
