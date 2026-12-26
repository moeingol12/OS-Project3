#include "resource_manager.hpp"

namespace minijudge {

ResourceManager::ResourceManager(
    const ResourceVector& total, EventLogger& logger)
    : total_(total),
      available_(total),
      logger_(logger) {
}

bool ResourceManager::fits(const ResourceVector& need) const {
    return need.cpu <= available_.cpu &&
           need.mem <= available_.mem &&
           need.gpu <= available_.gpu;
}

// Caller must hold mutex_.
void ResourceManager::log_usage(
    const char* event,
    const std::int64_t job_id,
    const std::int64_t worker_id) {

    logger_.log(event, job_id, worker_id,
                total_.cpu - available_.cpu,
                total_.mem - available_.mem,
                total_.gpu - available_.gpu);
}

void ResourceManager::acquire(
    const ResourceVector& need,
    const std::int64_t job_id,
    const std::int64_t worker_id) {

    std::unique_lock<std::mutex> lock(mutex_);

    // The predicate is checked again after every wake-up.
    resources_freed_.wait(lock, [&] { return fits(need); });

    available_.cpu -= need.cpu;
    available_.mem -= need.mem;
    available_.gpu -= need.gpu;

    log_usage("resource_acquire", job_id, worker_id);
}

void ResourceManager::release(
    const ResourceVector& need,
    const std::int64_t job_id,
    const std::int64_t worker_id) {

    {
        const std::lock_guard<std::mutex> lock(mutex_);

        available_.cpu += need.cpu;
        available_.mem += need.mem;
        available_.gpu += need.gpu;

        log_usage("resource_release", job_id, worker_id);
    }

    // Waiters have different needs, so all of them must re-check.
    resources_freed_.notify_all();
}

} // namespace minijudge