#pragma once

#include "clock.hpp"
#include "config.hpp"
#include "event_logger.hpp"
#include "job.hpp"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <vector>

namespace minijudge {

struct ResultRow {
    Job job{};
    std::int64_t worker{0};
    double queue_ms{0.0};
    double resource_ms{0.0};
    double run_ms{0.0};
    double total_ms{0.0};
    double commit_wait_ms{0.0};
};

[[nodiscard]] inline double millis_between(
    Clock::TimePoint start, Clock::TimePoint end) {
    return static_cast<double>(Clock::elapsed_us(start, end)) / 1000.0;
}

// Result table with two access policies: one global lock, or
// readers-writer with writer priority.
// Invariants: completed_ == rows_.size(), accepted_ == accepted rows,
// and a writer is never active together with readers or another writer.
class Scoreboard {
public:
    Scoreboard(BoardMode mode, EventLogger& logger);

    // Writer: adds the row and updates both counters in one access.
    void commit(ResultRow row);

    // Reader: takes one snapshot and stays inside for read_ms.
    void read(std::int64_t reader_id, std::int64_t read_ms);

    // Call these only after all threads have been joined.
    [[nodiscard]] const std::vector<ResultRow>& rows() const { return rows_; }
    [[nodiscard]] std::int64_t accepted() const { return accepted_; }
    [[nodiscard]] std::int64_t reads() const { return reads_.load(); }
    [[nodiscard]] std::int64_t bad_reads() const { return bad_reads_.load(); }

private:
    void append(const ResultRow& row);
    void check_snapshot(std::int64_t read_ms);
    void log_state(const char* event, std::int64_t job_id, std::int64_t thread_id);

    const BoardMode mode_;
    EventLogger& logger_;

    // global mode: held for the whole access.
    // rw mode: protects only the three state variables below.
    std::mutex mutex_;
    std::condition_variable can_read_;
    std::condition_variable can_write_;
    std::int64_t active_readers_{0};
    bool writer_active_{false};
    std::int64_t waiting_writers_{0};

    std::vector<ResultRow> rows_;
    std::int64_t completed_{0};
    std::int64_t accepted_{0};

    std::atomic<std::int64_t> reads_{0};
    std::atomic<std::int64_t> bad_reads_{0};
};

} // namespace minijudge