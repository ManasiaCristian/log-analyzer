#pragma once

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct Report {
    std::size_t info = 0;
    std::size_t warnings = 0;
    std::size_t errors = 0;
    std::size_t skipped = 0;  // lines that could not be read

    std::map<std::string, std::size_t, std::less<>> errors_by_service;
    std::map<std::string, std::size_t, std::less<>> errors_by_hour;

    // Adds the numbers of another report to this one.
    void merge(const Report& other);

    bool operator==(const Report&) const = default;
};

// Counts everything in a piece of text.
Report analyze_text(std::string_view text);

// Splits the text into about `parts` pieces, and only ever at the end of a line.
std::vector<std::string_view> split_at_lines(std::string_view text, std::size_t parts);

// Reads the files one by one and analyzes the pieces of each on several threads.
// Throws std::runtime_error when a file cannot be read.
Report analyze_files(const std::vector<std::filesystem::path>& files, std::size_t thread_count);

// The entries with the highest counts, highest first.
std::vector<std::pair<std::string, std::size_t>> top(
    const std::map<std::string, std::size_t, std::less<>>& counts, std::size_t how_many);
