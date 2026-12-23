#include "logging.hpp"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <thread>
#include <vector>

// The log of the Arma extensions: many threads at once, the size limit, and logging while the log is closed.
// Writes its log files into the working directory; run it in an empty one.
namespace {
    int failures = 0;

    void check(const bool ok_, const std::string &name_) {
        std::cout << (ok_ ? "PASS " : "FAIL ") << name_ << '\n';
        failures += ok_ ? 0 : 1;
    }

    std::vector<std::string> read_lines(const std::string &path_) {
        std::ifstream in(path_);
        std::vector<std::string> lines;
        std::string text;
        while (std::getline(in, text)) {
            lines.push_back(text);
        }
        return lines;
    }

    bool ends_with(const std::string &text_, const std::string &end_) {
        return text_.size() >= end_.size() && text_.compare(text_.size() - end_.size(), end_.size(), end_) == 0;
    }

    // Counts how often the text is evaluated
    int evaluations = 0;
    const char *evaluated() {
        ++evaluations;
        return "evaluated";
    }

    void test_threads() {
        static constexpr int threads = 8;
        static constexpr int lines_each = 500;
        acre::logging::open_file("logs/threads.log");
        std::vector<std::thread> pool;
        for (int t = 0; t < threads; ++t) {
            pool.emplace_back([t] {
                for (int i = 0; i < lines_each; ++i) {
                    LOG(INFO) << "thread " << t << " line " << i << " end";
                }
            });
        }
        for (auto &thread : pool) {
            thread.join();
        }
        acre::logging::close();

        const std::vector<std::string> lines = read_lines("logs/threads.log");
        std::set<std::string> messages;
        for (const std::string &text : lines) {
            const std::size_t start = text.find("INFO thread ");
            // "2026-12-22 15:00:00,000 " comes before the level
            if (start == 24u && text.find("thread ", start + 12u) == std::string::npos) {
                messages.insert(text.substr(start + 5u));
            }
        }
        bool complete = messages.size() == static_cast<std::size_t>(threads * lines_each);
        for (int t = 0; t < threads; ++t) {
            for (int i = 0; i < lines_each; ++i) {
                complete = complete && messages.count("thread " + std::to_string(t) + " line " + std::to_string(i) + " end") == 1u;
            }
        }
        check(lines.size() == static_cast<std::size_t>(threads * lines_each) && complete, "every line of 8 threads arrives whole");
    }

    void test_text() {
        acre::logging::open_file("logs/text.log");
        LOG(ERROR) << "braces {} {0} {:d} and %s %v";
        if (failures >= 0) LOG(WARNING) << "without braces";
        else LOG(ERROR) << "wrong branch";
#if defined(NDEBUG) && !defined(_DEBUG)
        LOG(DEBUG) << evaluated();
        check(evaluations == 0, "debug lines cost nothing in release builds");
#endif
        // Read it while it is open: a crash report needs the last lines
        const std::vector<std::string> lines = read_lines("logs/text.log");
        check(lines.size() == 2u && ends_with(lines[0], " ERROR braces {} {0} {:d} and %s %v") && ends_with(lines[1], " WARNING without braces"),
            "text is written at once and as it is");
        acre::logging::close();
        LOG(INFO) << "dropped";
        check(read_lines("logs/text.log").size() == 2u, "a closed log drops lines");
    }

    void test_size() {
        acre::logging::open_file("logs/size.log");
        const std::string text(1000u, 'x');
        for (int i = 0; i < 2500; ++i) {
            LOG(INFO) << text;
        }
        acre::logging::close();
        const auto size = [](const std::string &path_) {
            std::ifstream in(path_, std::ios::binary | std::ios::ate);
            return in.good() ? static_cast<long long>(in.tellg()) : -1ll;
        };
        constexpr long long limit = 1024 * 1024;
        check(size("logs/size.log") > 0 && size("logs/size.log") <= limit && size("logs/size.1.log") > 0 && size("logs/size.1.log") <= limit
            && size("logs/size.2.log") == -1, "the log stays below 1 MiB and keeps one old file");
    }

    void test_no_access() {
        std::ofstream("occupied") << "a file, not a folder";
        acre::logging::open_file("occupied/test.log");
        LOG(INFO) << "nowhere to go";
        acre::logging::close();
        check(true, "a log that cannot be opened is ignored");
    }
}

int main() {
    LOG(INFO) << "before the log is opened";
    test_threads();
    test_text();
    test_size();
    test_no_access();
    std::cout << (failures == 0 ? "All log checks passed" : "Log checks FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
