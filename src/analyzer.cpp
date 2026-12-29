#include "analyzer.h"

#include <algorithm>
#include <fstream>
#include <future>
#include <stdexcept>

#include "log_line.h"
#include "thread_pool.h"

namespace {

using Counts = std::map<std::string, std::size_t, std::less<>>;

// std::less<> lets the map search with a string_view, so a new string
// is only created the first time a key appears.
void add_one(Counts& counts, std::string_view key) {
    if (const auto found = counts.find(key); found != counts.end()) {
        ++found->second;
    } else {
        counts.emplace(key, 1);
    }
}

void merge_counts(Counts& into, const Counts& from) {
    for (const auto& [key, count] : from) into[key] += count;
}

std::string read_file(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) throw std::runtime_error("Cannot open " + path.string());

    std::string text(static_cast<std::size_t>(file.tellg()), '\0');
    file.seekg(0);
    if (!file.read(text.data(), static_cast<std::streamsize>(text.size()))) {
        throw std::runtime_error("Cannot read " + path.string());
    }
    return text;
}

}  // namespace

void Report::merge(const Report& other) {
    info += other.info;
    warnings += other.warnings;
    errors += other.errors;
    skipped += other.skipped;
    merge_counts(errors_by_service, other.errors_by_service);
    merge_counts(errors_by_hour, other.errors_by_hour);
}

Report analyze_text(std::string_view text) {
    Report report;
    while (!text.empty()) {
        const auto end = text.find('\n');
        const auto line = text.substr(0, end);
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
        if (line.empty() || line == "\r") continue;

        const auto parsed = parse_line(line);
        if (!parsed) {
            ++report.skipped;
            continue;
        }
        switch (parsed->level) {
            case Level::Info: ++report.info; break;
            case Level::Warning: ++report.warnings; break;
            case Level::Error:
                ++report.errors;
                add_one(report.errors_by_service, parsed->service);
                add_one(report.errors_by_hour, parsed->hour);
                break;
        }
    }
    return report;
}

std::vector<std::string_view> split_at_lines(std::string_view text, std::size_t parts) {
    std::vector<std::string_view> pieces;
    const std::size_t target = text.size() / std::max<std::size_t>(1, parts) + 1;
    while (!text.empty()) {
        // Go to the target size, then on to the end of the line found there.
        const auto end = text.find('\n', std::min(target, text.size()) - 1);
        const auto length = end == std::string_view::npos ? text.size() : end + 1;
        pieces.push_back(text.substr(0, length));
        text.remove_prefix(length);
    }
    return pieces;
}

Report analyze_files(const std::vector<std::filesystem::path>& files, std::size_t thread_count) {
    Report total;
    for (const auto& path : files) {
        // `text` is declared before the pool, so it is destroyed after it.
        // Even if something throws, no thread can use text that is gone.
        const std::string text = read_file(path);
        ThreadPool pool(thread_count);

        // Each task fills its own report. The threads share nothing while they
        // count, so no lock is needed until the results are added up here.
        std::vector<std::future<Report>> results;
        for (const auto piece : split_at_lines(text, thread_count)) {
            results.push_back(pool.submit([piece] { return analyze_text(piece); }));
        }
        for (auto& result : results) total.merge(result.get());
    }
    return total;
}

std::vector<std::pair<std::string, std::size_t>> top(const Counts& counts, std::size_t how_many) {
    std::vector<std::pair<std::string, std::size_t>> entries(counts.begin(), counts.end());
    std::stable_sort(entries.begin(), entries.end(),
                     [](const auto& a, const auto& b) { return a.second > b.second; });
    if (entries.size() > how_many) entries.resize(how_many);
    return entries;
}
