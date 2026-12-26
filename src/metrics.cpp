#include "metrics.hpp"

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace minijudge {
namespace {

std::ofstream open_report(const std::filesystem::path& path) {
    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("Cannot create " + path.string());
    }
    output << std::fixed << std::setprecision(3);
    return output;
}

void finish_report(std::ofstream& output, const std::filesystem::path& path) {
    output.flush();
    if (!output) {
        throw std::runtime_error("Cannot write " + path.string());
    }
}

void write_results(const std::filesystem::path& path, const RunStats& stats) {
    std::ofstream output = open_report(path);

    output << "id,user,accepted,cpu,mem,gpu,worker,queue_ms,"
              "resource_ms,run_ms,total_ms,commit_wait_ms\n";

    for (const ResultRow& row : stats.rows) {
        const ResourceVector& need = row.job.required_resources;

        output << row.job.id << ',' << row.job.user << ','
               << (row.job.accepted ? 1 : 0) << ','
               << need.cpu << ',' << need.mem << ',' << need.gpu << ','
               << row.worker << ','
               << row.queue_ms << ',' << row.resource_ms << ','
               << row.run_ms << ',' << row.total_ms << ','
               << row.commit_wait_ms << '\n';
    }

    finish_report(output, path);
}

void write_summary(
    const std::filesystem::path& path,
    const Config& config,
    const CsvParseResult& input,
    const RunStats& stats) {

    const std::size_t rejected = input.capacity_rejected_jobs.size();
    const std::size_t completed = stats.rows.size();

    double queue_sum = 0.0;
    double resource_sum = 0.0;
    double commit_wait_sum = 0.0;
    for (const ResultRow& row : stats.rows) {
        queue_sum += row.queue_ms;
        resource_sum += row.resource_ms;
        commit_wait_sum += row.commit_wait_ms;
    }

    // With no judged submission, throughput and means are zero.
    const auto mean = [completed](double sum) {
        return completed == 0 ? 0.0 : sum / static_cast<double>(completed);
    };
    const double throughput =
        completed == 0 || stats.elapsed_ms <= 0.0
            ? 0.0
            : 1000.0 * static_cast<double>(completed) / stats.elapsed_ms;

    std::ofstream output = open_report(path);

    output << "input,rejected,completed,accepted,bad_reads,reads,"
              "elapsed_ms,full_elapsed_ms,throughput,mean_queue_ms,"
              "mean_resource_ms,mean_commit_wait_ms,workers,queue,"
              "slots,cpu,mem,gpu,mode,board\n";

    output << input.jobs.size() + rejected << ',' << rejected << ','
           << completed << ',' << stats.accepted << ','
           << stats.bad_reads << ',' << stats.reads << ','
           << stats.elapsed_ms << ',' << stats.full_elapsed_ms << ','
           << throughput << ','
           << mean(queue_sum) << ',' << mean(resource_sum) << ','
           << mean(commit_wait_sum) << ','
           << config.workers << ',' << config.queue_capacity << ','
           << config.slots << ','
           << config.total_resources.cpu << ','
           << config.total_resources.mem << ','
           << config.total_resources.gpu << ','
           << to_string(config.mode) << ',' << to_string(config.board) << '\n';

    finish_report(output, path);
}

} // namespace

void write_reports(
    const Config& config,
    const CsvParseResult& input,
    const RunStats& stats) {

    std::filesystem::create_directories(config.output_dir);

    write_results(config.output_dir / "results.csv", stats);
    write_summary(config.output_dir / "summary.csv", config, input, stats);
}

} // namespace minijudge