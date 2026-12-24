
#include "config.hpp"

#include <charconv>
#include <cstdint>
#include <ostream>
#include <set>
#include <string>
#include <string_view>
#include <system_error>

namespace minijudge {
namespace {

std::int64_t parse_integer_option(
    const std::string_view text,
    const std::string_view option_name) {

    if (text.empty()) {
        throw ConfigError(
            "Missing integer value for " + std::string(option_name)
        );
    }

    std::int64_t value = 0;

    const char* begin = text.data();
    const char* end = begin + text.size();

    const auto [ptr, error] = std::from_chars(begin, end, value);

    if (error == std::errc::result_out_of_range) {
        throw ConfigError(
            "Integer value is out of range for " +
            std::string(option_name)
        );
    }

    if (error != std::errc{} || ptr != end) {
        throw ConfigError(
            "Invalid integer value for " +
            std::string(option_name) + ": " + std::string(text)
        );
    }

    return value;
}

void require_positive(
    const std::int64_t value,
    const char* option_name) {

    if (value <= 0) {
        throw ConfigError(
            std::string(option_name) +
            " must be a positive integer"
        );
    }
}

void require_non_negative(
    const std::int64_t value,
    const char* option_name) {

    if (value < 0) {
        throw ConfigError(
            std::string(option_name) +
            " must be a non-negative integer"
        );
    }
}

void validate_config(const Config& config) {

    require_positive(config.producers, "--producers");
    require_positive(config.workers, "--workers");
    require_positive(config.queue_capacity, "--queue");
    require_positive(config.slots, "--slots");

    require_non_negative(config.readers, "--readers");
    require_non_negative(config.read_ms, "--read-ms");

    require_positive(config.total_resources.cpu, "--cpu");
    require_positive(config.total_resources.mem, "--mem");
    require_non_negative(config.total_resources.gpu, "--gpu");
}

} // namespace

CommandLineResult parse_command_line(
    const int argc,
    char* argv[]) {

    CommandLineResult result;
    Config& config = result.config;

    std::set<std::string> seen_options;

    for (int index = 1; index < argc; ++index) {

        const std::string option = argv[index];

        if (option == "--help" || option == "-h") {
            result.help_requested = true;
            return result;
        }

        if (option.empty() || option.rfind("--", 0) != 0) {
            throw ConfigError("Unexpected argument: " + option);
        }

        if (!seen_options.insert(option).second) {
            throw ConfigError(
                "Option specified more than once: " + option
            );
        }

        if (index + 1 >= argc) {
            throw ConfigError("Missing value for option: " + option);
        }

        const std::string value = argv[++index];

        if (value.rfind("--", 0) == 0) {
            throw ConfigError("Missing value for option: " + option);
        }

        if (option == "--input") {
            config.input_path = value;

        } else if (option == "--out") {
            config.output_dir = value;

        } else if (option == "--mode") {

            if (value == "slots") {
                config.mode = JudgeMode::Slots;
            } else if (value == "multi") {
                config.mode = JudgeMode::Multi;
            } else {
                throw ConfigError(
                    "Invalid value for --mode: " + value
                );
            }

        } else if (option == "--board") {

            if (value == "global") {
                config.board = BoardMode::Global;
            } else if (value == "rw") {
                config.board = BoardMode::ReaderWriter;
            } else {
                throw ConfigError(
                    "Invalid value for --board: " + value
                );
            }

        } else if (option == "--producers") {
            config.producers = parse_integer_option(value, option);

        } else if (option == "--workers") {
            config.workers = parse_integer_option(value, option);

        } else if (option == "--queue") {
            config.queue_capacity = parse_integer_option(value, option);

        } else if (option == "--slots") {
            config.slots = parse_integer_option(value, option);

        } else if (option == "--readers") {
            config.readers = parse_integer_option(value, option);

        } else if (option == "--read-ms") {
            config.read_ms = parse_integer_option(value, option);

        } else if (option == "--cpu") {
            config.total_resources.cpu =
                parse_integer_option(value, option);

        } else if (option == "--mem") {
            config.total_resources.mem =
                parse_integer_option(value, option);

        } else if (option == "--gpu") {
            config.total_resources.gpu =
                parse_integer_option(value, option);

        } else {
            throw ConfigError("Unknown option: " + option);
        }
    }

    validate_config(config);

    return result;
}

void print_usage(std::ostream& output) {

    output <<
        "MiniJudge - concurrent judging system\n\n"
        "Usage:\n"
        "  ./minijudge --input <file.csv> --out <directory> [options]\n"
        "  ./minijudge --help\n\n"

        "Options:\n"
        "  --input <path>       Input CSV file\n"
        "  --out <path>         Output directory\n"
        "  --mode <slots|multi> Judge capacity mode\n"
        "  --board <global|rw>  Scoreboard access mode\n"
        "  --producers <n>      Number of producers\n"
        "  --workers <n>        Number of workers\n"
        "  --queue <n>          Bounded queue capacity\n"
        "  --slots <n>          Concurrent judging slots\n"
        "  --readers <n>        Number of readers\n"
        "  --read-ms <n>        Read duration in milliseconds\n"
        "  --cpu <n>            Total CPU capacity\n"
        "  --mem <n>            Total memory capacity\n"
        "  --gpu <n>            Total GPU capacity\n";
}

void print_config(
    const Config& config,
    std::ostream& output) {

    output << "Configuration\n"
           << "  input:      " << config.input_path.string() << '\n'
           << "  out:        " << config.output_dir.string() << '\n'
           << "  mode:       " << to_string(config.mode) << '\n'
           << "  board:      " << to_string(config.board) << '\n'
           << "  producers:  " << config.producers << '\n'
           << "  workers:    " << config.workers << '\n'
           << "  queue:      " << config.queue_capacity << '\n'
           << "  slots:      " << config.slots << '\n'
           << "  readers:    " << config.readers << '\n'
           << "  read-ms:    " << config.read_ms << '\n'
           << "  cpu:        " << config.total_resources.cpu << '\n'
           << "  mem:        " << config.total_resources.mem << '\n'
           << "  gpu:        " << config.total_resources.gpu << '\n';
}

const char* to_string(const JudgeMode mode) noexcept {
    return mode == JudgeMode::Slots ? "slots" : "multi";
}

const char* to_string(const BoardMode mode) noexcept {
    return mode == BoardMode::Global ? "global" : "rw";
}

} // namespace minijudge
