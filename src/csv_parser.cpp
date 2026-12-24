
#include "csv_parser.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <algorithm>

namespace minijudge {
namespace {

std::vector<std::string> split_csv_line(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;

    while (std::getline(stream, field, ',')) {
        fields.push_back(field);
    }

    if (!line.empty() && line.back() == ',') {
        fields.emplace_back();
    }

    return fields;
}

std::int64_t parse_integer(
    const std::string& value,
    const std::string& column,
    std::size_t line_number) {

    if (value.empty()) {
        throw std::runtime_error(
            "Empty value in column '" + column +
            "' at line " + std::to_string(line_number));
    }

    std::size_t parsed = 0;
    std::int64_t result = 0;

    try {
        result = std::stoll(value, &parsed);
    } catch (const std::exception&) {
        throw std::runtime_error(
            "Invalid integer in column '" + column +
            "' at line " + std::to_string(line_number));
    }

    if (parsed != value.size()) {
        throw std::runtime_error(
            "Invalid integer in column '" + column +
            "' at line " + std::to_string(line_number));
    }

    return result;
}

} // namespace

CsvParseResult parse_jobs_csv(
    const std::filesystem::path& input_path,
    const ResourceVector& total_capacity) {

    std::ifstream input(input_path);

    if (!input.is_open()) {
        throw std::runtime_error(
            "Cannot open input CSV file: " + input_path.string());
    }

    std::string line;
    std::size_t line_number = 0;

    if (!std::getline(input, line)) {
        throw std::runtime_error("Input CSV file is empty.");
    }

    ++line_number;

    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    const std::vector<std::string> expected_header = {
        "id", "user", "cpu", "mem",
        "gpu", "duration_ms", "accepted"
    };

    if (split_csv_line(line) != expected_header) {
        throw std::runtime_error(
            "Invalid CSV header. Expected: "
            "id,user,cpu,mem,gpu,duration_ms,accepted");
    }

    CsvParseResult result;
    std::vector<std::int64_t> seen_ids;

    while (std::getline(input, line)) {
        ++line_number;

        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty()) {
            continue;
        }

        const auto fields = split_csv_line(line);

        if (fields.size() != expected_header.size()) {
            throw std::runtime_error(
                "Invalid number of columns at line " +
                std::to_string(line_number));
        }

        Job job;

        job.id = parse_integer(fields[0], "id", line_number);
        job.user = parse_integer(fields[1], "user", line_number);
        job.required_resources.cpu =
            parse_integer(fields[2], "cpu", line_number);
        job.required_resources.mem =
            parse_integer(fields[3], "mem", line_number);
        job.required_resources.gpu =
            parse_integer(fields[4], "gpu", line_number);
        job.duration_ms =
            parse_integer(fields[5], "duration_ms", line_number);

        const std::int64_t accepted =
            parse_integer(fields[6], "accepted", line_number);

        if (job.id <= 0 || job.user <= 0 ||
            job.required_resources.cpu < 0 ||
            job.required_resources.mem < 0 ||
            job.required_resources.gpu < 0 ||
            job.duration_ms < 0) {
            throw std::runtime_error(
                "Invalid negative or zero identifier/resource value at line " +
                std::to_string(line_number));
        }

        if (accepted != 0 && accepted != 1) {
            throw std::runtime_error(
                "Column 'accepted' must be 0 or 1 at line " +
                std::to_string(line_number));
        }

        if (std::find(seen_ids.begin(), seen_ids.end(), job.id)
            != seen_ids.end()) {
            throw std::runtime_error(
                "Duplicate job id at line " +
                std::to_string(line_number));
        }

        seen_ids.push_back(job.id);
        job.accepted = (accepted == 1);

        if (!fits_total_capacity(job, total_capacity)) {
            result.capacity_rejected_jobs.push_back(job);
            continue;
        }

        result.jobs.push_back(job);
    }

    return result;
}

} // namespace minijudge
