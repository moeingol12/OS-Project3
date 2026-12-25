#include "config.hpp"
#include "csv_parser.hpp"

#include <exception>
#include <iostream>
#include "counter.hpp"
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

        // Temporary summary until the judging pipeline is implemented.
        std::cout << "jobs=" << input.jobs.size()
                  << " rejected=" << input.capacity_rejected_jobs.size()
                  << '\n';
        return 0;

    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
