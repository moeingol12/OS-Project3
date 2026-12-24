
#pragma once

#include "job.hpp"

#include <filesystem>
#include <vector>

namespace minijudge {

struct CsvParseResult {
    std::vector<Job> jobs;
    std::vector<Job> capacity_rejected_jobs;
};

[[nodiscard]] CsvParseResult parse_jobs_csv(
    const std::filesystem::path& input_path,
    const ResourceVector& total_capacity
);

} // namespace minijudge
