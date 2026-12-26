#include "pipeline.hpp"

#include "bounded_queue.hpp"
#include "resource_manager.hpp"
#include "slot_limiter.hpp"

#include <chrono>
#include <cstddef>
#include <thread>
#include <vector>

namespace minijudge {
namespace {

void produce(
    const std::size_t producer_id,
    const std::size_t producer_count,
    const CsvParseResult& input,
    BoundedQueue& queue,
    EventLogger& logger) {

    const auto thread_id = static_cast<std::int64_t>(producer_id);

    // Impossible requests are logged and never reach the queue.
    const auto& rejected = input.capacity_rejected_jobs;
    for (std::size_t i = producer_id; i < rejected.size(); i += producer_count) {
        logger.log("reject", rejected[i].id, thread_id);
    }

    // Each producer takes every producer_count-th job.
    for (std::size_t i = producer_id; i < input.jobs.size(); i += producer_count) {
        const Job& job = input.jobs[i];
        const QueueItem item{job, Clock::now()};
        logger.log("submit", job.id, thread_id);
        queue.push(item, thread_id);
    }
}

void work(
    const std::int64_t worker_id,
    const JudgeMode mode,
    BoundedQueue& queue,
    SlotLimiter& slots,
    ResourceManager& resources,
    Scoreboard& board,
    EventLogger& logger) {

    while (true) {
        const QueueItem item = queue.pop(worker_id);
        const Job& job = item.job;
        const auto dequeued_at = Clock::now();

        if (job.id == kStopId) {
            break;
        }

        const ResourceVector& need = job.required_resources;
        logger.log("Request", job.id, worker_id, need.cpu, need.mem, need.gpu);

        if (mode == JudgeMode::Slots) {
            slots.acquire(job.id, worker_id);
        } else {
            resources.acquire(need, job.id, worker_id);
        }

        const auto run_started_at = Clock::now();
        logger.log("run_start", job.id, worker_id);
        std::this_thread::sleep_for(std::chrono::milliseconds(job.duration_ms));
        logger.log("run_end", job.id, worker_id);
        const auto run_ended_at = Clock::now();

        if (mode == JudgeMode::Slots) {
            slots.release(job.id, worker_id);
        } else {
            resources.release(need, job.id, worker_id);
        }

        // Commit only after the slot or resources are free again.
        board.commit(ResultRow{
            .job = job,
            .worker = worker_id,
            .queue_ms = millis_between(item.submitted_at, dequeued_at),
            .resource_ms = millis_between(dequeued_at, run_started_at),
            .run_ms = millis_between(run_started_at, run_ended_at),
            .total_ms = millis_between(item.submitted_at, run_ended_at)});
    }
}

void read_board(
    const std::stop_token stop,
    const std::int64_t reader_id,
    const std::int64_t read_ms,
    Scoreboard& board) {

    while (!stop.stop_requested()) {
        board.read(reader_id, read_ms);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}

} // namespace

RunStats run_pipeline(
    const Config& config,
    const CsvParseResult& input,
    EventLogger& logger) {

    BoundedQueue queue(config.queue_capacity, logger);
    SlotLimiter slots(config.slots, logger);
    ResourceManager resources(config.total_resources, logger);
    Scoreboard board(config.board, logger);

    const auto producer_count = static_cast<std::size_t>(config.producers);
    const auto worker_count = static_cast<std::size_t>(config.workers);

    const auto started_at = Clock::now();

    std::vector<std::jthread> readers;
    for (std::int64_t i = 0; i < config.readers; ++i) {
        readers.emplace_back([i, &config, &board](std::stop_token stop) {
            read_board(stop, i, config.read_ms, board);
        });
    }

    std::vector<std::jthread> workers;
    for (std::size_t i = 0; i < worker_count; ++i) {
        workers.emplace_back(
            work, static_cast<std::int64_t>(i), config.mode,
            std::ref(queue), std::ref(slots),
            std::ref(resources),
            std::ref(board), std::ref(logger));
    }

    std::vector<std::jthread> producers;
    for (std::size_t i = 0; i < producer_count; ++i) {
        producers.emplace_back(
            produce, i, producer_count,
            std::cref(input), std::ref(queue), std::ref(logger));
    }

    producers.clear();   // join all producers first

    // One stop message per worker, through the same FIFO.
    for (std::size_t i = 0; i < worker_count; ++i) {
        queue.push(QueueItem{Job{.id = kStopId}, Clock::now()}, -1);
    }

    workers.clear();     // join all workers
    const auto workers_done_at = Clock::now();

    for (auto& reader : readers) {
        reader.request_stop();   // ask all first, then join
    }
    readers.clear();
    const auto all_done_at = Clock::now();

    return RunStats{
        .rows = board.rows(),
        .accepted = board.accepted(),
        .reads = board.reads(),
        .bad_reads = board.bad_reads(),
        .elapsed_ms = millis_between(started_at, workers_done_at),
        .full_elapsed_ms = millis_between(started_at, all_done_at)};
}

} // namespace minijudge