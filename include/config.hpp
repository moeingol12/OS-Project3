#pragma once

#include "job.hpp"

#include <cstdint>
#include <filesystem>
#include <iosfwd>
#include <stdexcept>

namespace minijudge {

enum class JudgeMode {
    Slots,
    Multi
};

enum class BoardMode {
    Global,
    ReaderWriter
};

struct Config {
    std::filesystem::path input_path{"workloads/mixed.csv"};
    std::filesystem::path output_dir{"runs/demo"};

    JudgeMode mode{JudgeMode::Multi};
    BoardMode board{BoardMode::ReaderWriter};

    std::int64_t producers{4};
    std::int64_t workers{8};
    std::int64_t queue_capacity{4};
    std::int64_t slots{3};
    std::int64_t readers{3};
    std::int64_t read_ms{3};

    ResourceVector total_resources{8, 16, 2};
};

struct CommandLineResult {
    bool help_requested{false};
    Config config{};
};

class ConfigError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

[[nodiscard]] CommandLineResult parse_command_line(
    int argc,
    char* argv[]
);

void print_usage(std::ostream& output);

void print_config(
    const Config& config,
    std::ostream& output
);

[[nodiscard]] const char* to_string(JudgeMode mode) noexcept;

[[nodiscard]] const char* to_string(BoardMode mode) noexcept;

} // namespace minijudge
