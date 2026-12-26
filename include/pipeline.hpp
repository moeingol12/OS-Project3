#pragma once

#include "config.hpp"
#include "csv_parser.hpp"
#include "event_logger.hpp"
#include "scoreboard.hpp"

#include <cstdint>
#include <vector>

namespace minijudge {

struct RunStats {
    std::vector<ResultRow> rows;
    std::int64_t accepted{0};
    std::int64_t reads{0};
    std::int64_t bad_reads{0};
    double elapsed_ms{0.0};        // until the last worker finished
    double full_elapsed_ms{0.0};   // until the last thread finished
};

// Starts all threads and returns after all of them have exited.
[[nodiscard]] RunStats run_pipeline(
    const Config& config,
    const CsvParseResult& input,
    EventLogger& logger);

} // namespace minijudge