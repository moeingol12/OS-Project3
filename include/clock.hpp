
#pragma once

#include <chrono>
#include <cstdint>

namespace minijudge {

class Clock {
public:
    using SteadyClock = std::chrono::steady_clock;
    using TimePoint = SteadyClock::time_point;

    [[nodiscard]] static TimePoint now() noexcept {
        return SteadyClock::now();
    }

    [[nodiscard]] static std::int64_t elapsed_ms(
        TimePoint start,
        TimePoint end) noexcept {

        return std::chrono::duration_cast<std::chrono::milliseconds>(
            end - start
        ).count();
    }

    [[nodiscard]] static std::int64_t elapsed_us(
        TimePoint start,
        TimePoint end) noexcept {

        return std::chrono::duration_cast<std::chrono::microseconds>(
            end - start
        ).count();
    }
};

} // namespace minijudge

