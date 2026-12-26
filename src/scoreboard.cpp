#include "scoreboard.hpp"

#include <chrono>
#include <thread>

namespace minijudge {

Scoreboard::Scoreboard(const BoardMode mode, EventLogger& logger)
    : mode_(mode),
      logger_(logger) {
}

// Caller must hold mutex_.
void Scoreboard::log_state(
    const char* event,
    const std::int64_t job_id,
    const std::int64_t thread_id) {

    logger_.log(event, job_id, thread_id,
                active_readers_, writer_active_ ? 1 : 0, waiting_writers_);
}

// Caller must have exclusive (writer) access.
void Scoreboard::append(const ResultRow& row) {
    rows_.push_back(row);
    ++completed_;
    if (row.job.accepted) {
        ++accepted_;
    }
}

// Caller must have read access.
void Scoreboard::check_snapshot(const std::int64_t read_ms) {
    std::int64_t accepted_rows = 0;
    for (const ResultRow& row : rows_) {
        accepted_rows += row.job.accepted ? 1 : 0;
    }

    const bool consistent =
        static_cast<std::int64_t>(rows_.size()) == completed_ &&
        accepted_rows == accepted_;

    ++reads_;
    if (!consistent) {
        ++bad_reads_;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(read_ms));
}

void Scoreboard::commit(ResultRow row) {
    const auto requested_at = Clock::now();
    const std::int64_t worker = row.worker;
    const std::int64_t job_id = row.job.id;

    std::unique_lock<std::mutex> lock(mutex_);

    if (mode_ == BoardMode::ReaderWriter) {
        ++waiting_writers_;          // from now on new readers must wait
        log_state("write_wait", -1, worker);
        can_write_.wait(lock, [this] {
            return !writer_active_ && active_readers_ == 0;
        });
        --waiting_writers_;
    }

    writer_active_ = true;
    log_state("write_enter", -1, worker);
    row.commit_wait_ms = millis_between(requested_at, Clock::now());

    if (mode_ == BoardMode::ReaderWriter) {
        lock.unlock();               // writer_active_ keeps others out
    }

    append(row);
    logger_.log("Commit", job_id, worker, row.job.accepted ? 1 : 0);

    if (mode_ == BoardMode::ReaderWriter) {
        lock.lock();
    }

    writer_active_ = false;
    log_state("write_exit", -1, worker);

    if (mode_ == BoardMode::ReaderWriter) {
        if (waiting_writers_ > 0) {
            can_write_.notify_one();   // writers first
        } else {
            can_read_.notify_all();
        }
    }
}

void Scoreboard::read(
    const std::int64_t reader_id, const std::int64_t read_ms) {

    std::unique_lock<std::mutex> lock(mutex_);

    if (mode_ == BoardMode::ReaderWriter) {
        can_read_.wait(lock, [this] {
            return !writer_active_ && waiting_writers_ == 0;
        });
    }

    ++active_readers_;
    log_state("read_enter", -1, reader_id);

    if (mode_ == BoardMode::ReaderWriter) {
        lock.unlock();               // lets other readers enter
    }

    check_snapshot(read_ms);

    if (mode_ == BoardMode::ReaderWriter) {
        lock.lock();
    }

    --active_readers_;
    log_state("read_exit", -1, reader_id);

    // All waiting writers share one condition, so one wake-up is enough.
    if (mode_ == BoardMode::ReaderWriter && active_readers_ == 0) {
        can_write_.notify_one();
    }
}

} // namespace minijudge