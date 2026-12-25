#include "slot_limiter.hpp"

#include <cstddef>
#include <stdexcept>

namespace minijudge {
namespace {

std::ptrdiff_t checked_slots(const std::int64_t slots) {
    if (slots <= 0 || slots > std::counting_semaphore<>::max()) {
        throw std::invalid_argument("Slot count is out of range");
    }
    return static_cast<std::ptrdiff_t>(slots);
}

} // namespace

SlotLimiter::SlotLimiter(const std::int64_t slots, EventLogger& logger)
    : logger_(logger),
      free_slots_(checked_slots(slots)) {
}

void SlotLimiter::acquire(
    const std::int64_t job_id, const std::int64_t worker_id) {

    free_slots_.acquire();   // wait without holding the mutex

    const std::lock_guard<std::mutex> lock(mutex_);
    ++active_;
    logger_.log("slot_acquire", job_id, worker_id, active_);
}

void SlotLimiter::release(
    const std::int64_t job_id, const std::int64_t worker_id) {

    {
        const std::lock_guard<std::mutex> lock(mutex_);
        --active_;
        logger_.log("slot_release", job_id, worker_id, active_);
    }

    free_slots_.release();   // after active_ is already decreased
}

} // namespace minijudge