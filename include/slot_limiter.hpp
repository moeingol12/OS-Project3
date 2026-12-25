#pragma once

#include "event_logger.hpp"

#include <cstdint>
#include <mutex>
#include <semaphore>

namespace minijudge {

// Limits the number of judgings that run at the same time.
// Invariant: 0 <= active_ <= number of slots.
class SlotLimiter {
public:
    SlotLimiter(std::int64_t slots, EventLogger& logger);

    // Blocks while all slots are taken.
    void acquire(std::int64_t job_id, std::int64_t worker_id);

    void release(std::int64_t job_id, std::int64_t worker_id);

private:
    EventLogger& logger_;
    std::counting_semaphore<> free_slots_;
    std::mutex mutex_;          // protects active_ and keeps log order
    std::int64_t active_{0};
};

} // namespace minijudge