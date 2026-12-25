#include "event_logger.hpp"

#include "clock.hpp"

#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <utility>

namespace minijudge {

EventLogger::EventLogger(Clock::TimePoint start_time)
    : start_time_(start_time) {
}


void EventLogger::log(
    const std::string& event_name,
    std::int64_t id,
    std::int64_t thread_id,
    std::int64_t a,
    std::int64_t b,
    std::int64_t c) {

    std::lock_guard<std::mutex> lock(mutex_);

    const auto now = Clock::now();
    const double elapsed =
        static_cast<double>(Clock::elapsed_us(start_time_, now)) / 1000.0;

    events_.push_back(Event{
        elapsed,
        event_name,
        id,
        thread_id,
        a,
        b,
        c
    });
}

std::vector<Event> EventLogger::snapshot() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return events_;
}

void EventLogger::write_csv(
    const std::filesystem::path& output_path) const {

    const auto events = snapshot();

    if (output_path.has_parent_path()) {
        std::filesystem::create_directories(output_path.parent_path());
    }

    std::ofstream output(output_path);

    if (!output.is_open()) {
        throw std::runtime_error(
            "Cannot open events CSV file: " + output_path.string());
    }

    output << "time_ms,event,id,thread,a,b,c\n";
    output << std::fixed << std::setprecision(3);

    for (const auto& event : events) {
        output << event.time_ms << ','
               << event.name << ','
               << event.id << ','
               << event.thread_id << ','
               << event.a << ','
               << event.b << ','
               << event.c << '\n';
    }

    output.flush();

    if (!output.good()) {
        throw std::runtime_error(
            "Failed while writing events CSV file: " +
            output_path.string());
    }
}

} // namespace minijudge
