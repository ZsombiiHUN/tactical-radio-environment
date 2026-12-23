#pragma once

#include <sstream>
#include <string>

// Log file of the Arma extensions. Any thread may log. Usage: LOG(INFO) << "Loaded " << count << " antennas";
// Levels: TRACE, DEBUG (both only in debug builds), INFO, WARNING, ERROR.
// spdlog does the work, in logging.cpp only, so its headers stay out of the rest of the code.
namespace acre {
    namespace logging {
        enum class level {
            trace,
            debug,
            info,
            warning,
            error
        };

        // Write to a file from now on. Creates the folder if needed. At 1 MiB the file is renamed to <name>.1.<extension>,
        // replacing the previous one, and a new one is started. Without write access nothing is logged; never throws.
        void open_file(const std::string &path_) noexcept;

        // Write to the standard output from now on, for the command line tools. Never throws.
        void open_console() noexcept;

        // Close the log. Lines logged after this, or before the log was opened, are dropped.
        void close() noexcept;

        constexpr bool enabled(const level level_) {
#if defined(_DEBUG) || !defined(NDEBUG)
            return level_ >= level::trace;
#else
            return level_ >= level::info;
#endif
        }

        // One line of the log, written when it goes out of scope
        class line {
        public:
            explicit line(const level level_) : _level(level_) {}
            ~line();
            line(const line &) = delete;
            line &operator=(const line &) = delete;

            std::ostream &stream() { return _stream; }

        private:
            level _level;
            std::ostringstream _stream;
        };

        // Gives both sides of the ?: in LOG the type void. & binds weaker than << and stronger than ?:
        struct voidify {
            void operator&(std::ostream &) const {}
        };
    }
}

#define ACRE_LOG_LEVEL_TRACE   ::acre::logging::level::trace
#define ACRE_LOG_LEVEL_DEBUG   ::acre::logging::level::debug
#define ACRE_LOG_LEVEL_INFO    ::acre::logging::level::info
#define ACRE_LOG_LEVEL_WARNING ::acre::logging::level::warning
#define ACRE_LOG_LEVEL_ERROR   ::acre::logging::level::error

// LEVEL is pasted, not expanded: windows.h defines ERROR as a macro
#define LOG(LEVEL) !::acre::logging::enabled(ACRE_LOG_LEVEL_##LEVEL) ? (void) 0 \
    : ::acre::logging::voidify() & ::acre::logging::line(ACRE_LOG_LEVEL_##LEVEL).stream()
