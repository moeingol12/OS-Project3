#pragma once

#include "event_logger.hpp"
#include "job.hpp"

#include <condition_variable>
#include <cstdint>
#include <mutex>

namespace minijudge {

// Monitor that hands out CPU, memory and GPU all at once (all or nothing).
// Invariant: 0 <= available_[i] <= total_[i].
class ResourceManager {
public:
    ResourceManager(const ResourceVector& total, EventLogger& logger);

    // Blocks until the whole request fits. need must not exceed total.
    void acquire(
        const ResourceVector& need,
        std::int64_t job_id,
        std::int64_t worker_id);

    void release(
        const ResourceVector& need,
        std::int64_t job_id,
        std::int64_t worker_id);

private:
    [[nodiscard]] bool fits(const ResourceVector& need) const;
    void log_usage(
        const char* event, std::int64_t job_id, std::int64_t worker_id);

    const ResourceVector total_;
    ResourceVector available_;      // protected by mutex_
    EventLogger& logger_;
    std::mutex mutex_;
    std::condition_variable resources_freed_;
};

} // namespace minijudge