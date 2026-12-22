#include "logging.hpp"

#include <cstddef>
#include <memory>
#include <utility>

// The build does not use /utf-8, which fmt otherwise insists on. Log lines are passed through as they are.
#define FMT_UNICODE 0
#define SPDLOG_LEVEL_NAMES { "TRACE", "DEBUG", "INFO", "WARNING", "ERROR", "CRITICAL", "OFF" }
#include <spdlog/logger.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_sinks.h>

namespace {
    constexpr std::size_t max_file_size = 1024u * 1024u;
    constexpr std::size_t old_files = 1u;

    using logger_p = std::shared_ptr<spdlog::logger>;

    // Never destroyed: worker threads and the destructors of other globals may still log while the DLL unloads.
    // Only accessed through std::atomic_load and std::atomic_store.
    logger_p &current_logger() {
        static logger_p *const logger = new logger_p();
        return *logger;
    }

    void use_sink(spdlog::sink_ptr sink_) {
        const logger_p logger = std::make_shared<spdlog::logger>("tre", std::move(sink_));
        logger->set_pattern("%Y-%m-%d %H:%M:%S,%e %l %v");
        logger->set_level(spdlog::level::trace); // acre::logging::enabled decides
        logger->flush_on(spdlog::level::trace);  // the last lines matter most after a crash
        std::atomic_store(&current_logger(), logger);
    }

    spdlog::level::level_enum to_spdlog(const acre::logging::level level_) {
        switch (level_) {
            case acre::logging::level::trace: return spdlog::level::trace;
            case acre::logging::level::debug: return spdlog::level::debug;
            case acre::logging::level::info: return spdlog::level::info;
            case acre::logging::level::warning: return spdlog::level::warn;
            case acre::logging::level::error: break;
        }
        return spdlog::level::err;
    }
}

void acre::logging::open_file(const std::string &path_) noexcept {
    try {
        use_sink(std::make_shared<spdlog::sinks::rotating_file_sink_mt>(path_, max_file_size, old_files));
    } catch (...) {
        close(); // a log that cannot be written must not stop the game
    }
}

void acre::logging::open_console() noexcept {
    try {
        use_sink(std::make_shared<spdlog::sinks::stdout_sink_mt>());
    } catch (...) {
        close();
    }
}

void acre::logging::close() noexcept {
    try {
        std::atomic_store(&current_logger(), logger_p());
    } catch (...) {
    }
}

acre::logging::line::~line() {
    try {
        const logger_p logger = std::atomic_load(&current_logger());
        if (logger) {
            // As a plain string, so braces in the text are not taken for format fields
            const std::string text = _stream.str();
            logger->log(to_spdlog(_level), spdlog::string_view_t(text.data(), text.size()));
        }
    } catch (...) {
    }
}
