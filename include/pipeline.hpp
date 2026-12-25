#pragma once

#include "config.hpp"
#include "csv_parser.hpp"
#include "event_logger.hpp"

namespace minijudge {

// Starts producers and workers and returns after all of them have exited.
void run_pipeline(
    const Config& config,
    const CsvParseResult& input,
    EventLogger& logger);

} // namespace minijudge