#include "counter.hpp"

#include <atomic>
#include <barrier>
#include <iostream>
#include <mutex>
#include <thread>

namespace minijudge {
namespace {

constexpr int kThreads = 2;
constexpr int kIterations = 1000;

// Lost update: each load and store is atomic, but the pair is not.
int run_broken() {
    std::atomic<int> counter{0};
    std::barrier sync_point(kThreads);

    auto increment = [&] {
        for (int i = 0; i < kIterations; ++i) {
            const int old_value = counter.load();
            sync_point.arrive_and_wait();   // both threads have read

            counter.store(old_value + 1);
            sync_point.arrive_and_wait();   // both threads have written
        }
    };

    {
        std::jthread first(increment);
        std::jthread second(increment);
    }   // jthread joins here

    return counter.load();
}

int run_fixed() {
    int counter = 0;
    std::mutex mutex;

    auto increment = [&] {
        for (int i = 0; i < kIterations; ++i) {
            const std::lock_guard<std::mutex> lock(mutex);
            ++counter;
        }
    };

    {
        std::jthread first(increment);
        std::jthread second(increment);
    }

    return counter;
}

int run_fetch_add() {
    std::atomic<int> counter{0};

    auto increment = [&] {
        for (int i = 0; i < kIterations; ++i) {
            counter.fetch_add(1);
        }
    };

    {
        std::jthread first(increment);
        std::jthread second(increment);
    }

    return counter.load();
}

} // namespace

void run_counter_demo() {
    const int broken = run_broken();
    const int fixed = run_fixed();
    const int fetch_add = run_fetch_add();

    std::cout << "Expected=" << kThreads * kIterations
              << " Broken=" << broken
              << " Fixed=" << fixed
              << " FetchAdd=" << fetch_add << '\n';
}

} // namespace minijudge