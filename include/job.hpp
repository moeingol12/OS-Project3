#pragma once

#include <cstdint>

namespace minijudge {

struct ResourceVector {
    std::int64_t cpu{0};
    std::int64_t mem{0};
    std::int64_t gpu{0};
};

struct Job {
    std::int64_t id{0};
    std::int64_t user{0};
    ResourceVector required_resources{};
    std::int64_t duration_ms{0};
    bool accepted{false};
};

[[nodiscard]] inline bool fits_total_capacity(
    const Job& job,
    const ResourceVector& total_capacity) noexcept {

    return job.required_resources.cpu <= total_capacity.cpu &&
           job.required_resources.mem <= total_capacity.mem &&
           job.required_resources.gpu <= total_capacity.gpu;
}

} // namespace minijudge
