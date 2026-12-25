#include "bounded_queue.hpp"

#include <cstddef>
#include <stdexcept>

namespace minijudge {
namespace {

std::ptrdiff_t checked_capacity(const std::int64_t capacity) {
    if (capacity <= 0 || capacity > std::counting_semaphore<>::max()) {
        throw std::invalid_argument("Queue capacity is out of range");
    }
    return static_cast<std::ptrdiff_t>(capacity);
}

} // namespace

BoundedQueue::BoundedQueue(const std::int64_t capacity, EventLogger& logger)
    : logger_(logger),
      empty_slots_(checked_capacity(capacity)) {
}

void BoundedQueue::push(const QueueItem& item, const std::int64_t thread_id) {
    empty_slots_.acquire();   // wait without holding the mutex
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        items_.push_back(item);
        logger_.log("enqueue", item.job.id, thread_id,
                    static_cast<std::int64_t>(items_.size()));
    }
    full_slots_.release();
}

QueueItem BoundedQueue::pop(const std::int64_t thread_id) {
    full_slots_.acquire();
    QueueItem item;
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        item = items_.front();
        items_.pop_front();
        logger_.log("dequeue", item.job.id, thread_id,
                    static_cast<std::int64_t>(items_.size()));
    }
    empty_slots_.release();
    return item;
}

} // namespace minijudge