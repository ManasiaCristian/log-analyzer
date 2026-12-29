#include <charconv>
#include <chrono>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string_view>
#include <system_error>
#include <thread>
#include <vector>

#include "analyzer.h"

namespace {

constexpr std::string_view usage = "Usage: log-analyzer [--threads N] file.log [more.log ...]\n";

void print(const Report& report, double milliseconds) {
    std::cout << "Info:     " << report.info << '\n'
              << "Warnings: " << report.warnings << '\n'
              << "Errors:   " << report.errors << '\n'
              << "Skipped:  " << report.skipped << " lines that could not be read\n";

    std::cout << "\nServices with the most errors\n";
    for (const auto& [service, count] : top(report.errors_by_service, 5)) {
        std::cout << "  " << count << "  " << service << '\n';
    }
    std::cout << "\nHours with the most errors\n";
    for (const auto& [hour, count] : top(report.errors_by_hour, 3)) {
        std::cout << "  " << count << "  " << hour << ":00\n";
    }
    std::cout << "\nFinished in " << milliseconds << " ms\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    std::size_t thread_count = std::thread::hardware_concurrency();
    std::vector<std::filesystem::path> files;

    for (int i = 1; i < argc; ++i) {
        const std::string_view argument = argv[i];
        if (argument != "--threads") {
            files.emplace_back(argument);
            continue;
        }
        const std::string_view value = i + 1 < argc ? argv[++i] : "";
        const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), thread_count);
        if (error != std::errc{} || end != value.data() + value.size() || thread_count < 1 || thread_count > 64) {
            std::cerr << "--threads needs a number from 1 to 64\n" << usage;
            return 2;
        }
    }
    if (files.empty()) {
        std::cerr << usage;
        return 2;
    }

    try {
        const auto start = std::chrono::steady_clock::now();
        const Report report = analyze_files(files, thread_count);
        const std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - start;
        print(report, elapsed.count());
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
