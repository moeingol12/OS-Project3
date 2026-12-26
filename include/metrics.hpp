#pragma once

#include "config.hpp"
#include "csv_parser.hpp"
#include "pipeline.hpp"

namespace minijudge {

// Writes results.csv and summary.csv into config.output_dir.
void write_reports(
    const Config& config,
    const CsvParseResult& input,
    const RunStats& stats);

} // namespace minijudge