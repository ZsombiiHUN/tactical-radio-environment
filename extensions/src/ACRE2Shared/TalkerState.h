#pragma once
// Numbered talker state between TRE plugins, so that a message that got lost cannot silence a talker.
//
// "Started speaking" used to be sent once. A listener who missed it (their game connected later, they changed channel)
// did not hear the talker until the next start. Now the start and stop of speaking carry two more values, which older
// plugins ignore:
//   session  a random number for as long as the talker's plugin stays connected
//   number   goes up with every change; a repeat of the same state keeps its number
// The talker repeats their state while they speak, and once more after they stopped. The listener takes a newer or
// repeated state and ignores an older one. Repeats that stay away end the transmission, in case every stop got lost.
//
// Standard library only, so the tests can use it without TeamSpeak. C++14, like the plugin core.
// Times are milliseconds of a steady clock.

#include <cstdint>
#include <map>
#include <mutex>

namespace tre { namespace talker {

    // Every repeat is a plugin command to the whole channel, and TeamSpeak servers limit how many a client may send
    constexpr std::int64_t kRepeatMs = 2000;
    // Three repeats may go missing
    constexpr std::int64_t kExpireMs = 4 * kRepeatMs;

    // Own state: numbers its changes and says when to repeat it. The caller locks.
    class Sender {
    public:
        // A new connection. Session 0 means "no session" to listeners, so it is never used.
        void begin(const std::uint32_t random) {
            m_session = static_cast<std::int32_t>(random & 0x7FFFFFFFU);
            if (m_session == 0) {
                m_session = 1;
            }
            m_number = 0;
            m_speaking = false;
            m_repeat = false;
        }

        // The state changed and is sent now
        void change(const bool speaking, const std::int64_t now) {
            ++m_number;
            m_speaking = speaking;
            m_repeat = true;
            m_sent = now;
        }

        // True when the state has to be repeated now: again and again while speaking, once after a stop
        bool repeat(const std::int64_t now) {
            if (!m_repeat || now - m_sent < kRepeatMs) {
                return false;
            }
            m_repeat = m_speaking;
            m_sent = now;
            return true;
        }

        bool speaking() const { return m_speaking; }

        std::int32_t session() const { return m_session; }
        std::int32_t number() const { return m_number; }

    private:
        std::int32_t m_session = 1;
        std::int32_t m_number = 0;
        bool m_speaking = false;
        bool m_repeat = false;
        std::int64_t m_sent = 0;
    };

    // What is known about the other talkers, by voice client ID
    class Table {
    public:
        // True when this state is new or a repeat and has to be applied, false when a newer one is already known.
        // Session 0: an older plugin that does not number its messages. Those are always applied and never expire.
        bool accept(const std::uint32_t id, const std::int32_t session, const std::int32_t number, const bool speaking, const std::int64_t now) {
            const std::lock_guard<std::mutex> lock(m_mutex);
            if (session == 0) {
                m_talkers.erase(id);
                return true;
            }
            const auto it = m_talkers.find(id);
            if (it != m_talkers.end() && it->second.session == session && number < it->second.number) {
                return false;
            }
            m_talkers[id] = {session, number, speaking, now};
            return true;
        }

        // A talker whose repeats stay away: true and their ID, once per silence. A later repeat brings them back.
        bool takeExpired(const std::int64_t now, std::uint32_t &id) {
            const std::lock_guard<std::mutex> lock(m_mutex);
            for (auto &talker : m_talkers) {
                if (talker.second.speaking && now - talker.second.heard > kExpireMs) {
                    talker.second.speaking = false;
                    id = talker.first;
                    return true;
                }
            }
            return false;
        }

        // Another voice server gives the same IDs to other people
        void clear() {
            const std::lock_guard<std::mutex> lock(m_mutex);
            m_talkers.clear();
        }

    private:
        struct Talker {
            std::int32_t session = 0;
            std::int32_t number = 0;
            bool speaking = false;
            std::int64_t heard = 0;
        };

        std::mutex m_mutex;
        std::map<std::uint32_t, Talker> m_talkers;
    };
} }
