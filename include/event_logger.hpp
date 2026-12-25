#pragma once

#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>
#include "clock.hpp"


namespace minijudge {

struct Event {
    double time_ms{0.0};
    std::string name;
    std::int64_t id{-1};
    std::int64_t thread_id{-1};
    std::int64_t a{0};
    std::int64_t b{0};
    std::int64_t c{0};
};

class EventLogger {
public:
    explicit EventLogger(Clock::TimePoint start_time = Clock::now());

    void log(
        const std::string& event_name,
        std::int64_t id = -1,
        std::int64_t thread_id = -1,
        std::int64_t a = 0,
        std::int64_t b = 0,
        std::int64_t c = 0
    );

    void write_csv(const std::filesystem::path& output_path) const;

    [[nodiscard]] std::vector<Event> snapshot() const;

private:
    Clock::TimePoint start_time_;

    mutable std::mutex mutex_;
    std::vector<Event> events_;
};

} // namespace minijudge
#pragma once
