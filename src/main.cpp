#include "config.hpp"
#include "counter.hpp"
#include "csv_parser.hpp"
#include "event_logger.hpp"
#include "pipeline.hpp"

#include <exception>
#include <iostream>
#include <string_view>

int main(int argc, char* argv[]) {
    try {
        if (argc == 2 && std::string_view(argv[1]) == "counter") {
            minijudge::run_counter_demo();
            return 0;
        }

        const auto cli = minijudge::parse_command_line(argc, argv);

        if (cli.help_requested) {
            minijudge::print_usage(std::cout);
            return 0;
        }

        const auto input = minijudge::parse_jobs_csv(
            cli.config.input_path,
            cli.config.total_resources);

        // Time zero: after reading input, right before the threads start.
        minijudge::EventLogger logger;
        const auto stats = minijudge::run_pipeline(cli.config, input, logger);
        logger.write_csv(cli.config.output_dir / "events.csv");

        // Temporary line until results.csv and summary.csv are written.
        std::cout << "completed=" << stats.rows.size()
                  << " accepted=" << stats.accepted
                  << " reads=" << stats.reads
                  << " bad_reads=" << stats.bad_reads << '\n';
        return 0;

    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}