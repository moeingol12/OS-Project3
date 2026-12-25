#pragma once

#include "clock.hpp"
#include "event_logger.hpp"
#include "job.hpp"

#include <cstdint>
#include <deque>
#include <mutex>
#include <semaphore>

namespace minijudge {

// Job id used by the end-of-input message.
inline constexpr std::int64_t kStopId = -1;

struct QueueItem {
    Job job{};
    Clock::TimePoint submitted_at{};
};

// Bounded FIFO shared by many producers and consumers.
// Invariant: 0 <= items_.size() <= capacity.
class BoundedQueue {
public:
    BoundedQueue(std::int64_t capacity, EventLogger& logger);

    // Blocks while the queue is full.
    void push(const QueueItem& item, std::int64_t thread_id);

    // Blocks while the queue is empty.
    [[nodiscard]] QueueItem pop(std::int64_t thread_id);

private:
    EventLogger& logger_;
    std::counting_semaphore<> empty_slots_;
    std::counting_semaphore<> full_slots_{0};
    std::mutex mutex_;
    std::deque<QueueItem> items_;
};

} // namespace minijudge