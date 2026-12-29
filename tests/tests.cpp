// A few small tests without a framework. The program returns 1 if any check fails,
// and that is how CTest knows about it.
#include <atomic>
#include <iostream>
#include <stdexcept>
#include <string>

#include "analyzer.h"
#include "log_line.h"
#include "thread_pool.h"

namespace {

int failures = 0;

#define CHECK(condition)                                                              \
    do {                                                                              \
        if (!(condition)) {                                                           \
            std::cerr << "FAILED line " << __LINE__ << ": " << #condition << '\n';    \
            ++failures;                                                               \
        }                                                                             \
    } while (false)

void a_correct_line_is_parsed() {
    const auto line = parse_line("2026-12-20 14:03:11 ERROR payment Timeout after 3000 ms\r");
    CHECK(line.has_value());
    if (!line) return;
    CHECK(line->hour == "2026-12-20 14");
    CHECK(line->level == Level::Error);
    CHECK(line->service == "payment");
    CHECK(line->message == "Timeout after 3000 ms");
}

void a_broken_line_is_refused() {
    CHECK(!parse_line(""));
    CHECK(!parse_line("hello"));
    CHECK(!parse_line("2026-12-20 14:03:11"));
    CHECK(!parse_line("2026-12-20 14:03:11 ERROR payment"));
    CHECK(!parse_line("2026-12-20 14:03:11 DEBUG payment Hello"));
    CHECK(!parse_line("20-12-2026 14:03:11 ERROR payment Timeout"));
}

void the_report_counts_levels_services_and_hours() {
    const Report report = analyze_text(
        "2026-12-20 14:00:00 INFO web Started\n"
        "2026-12-20 14:10:00 ERROR payment Timeout\n"
        "\n"
        "not a log line\n"
        "2026-12-20 15:00:00 WARN web Slow answer\n"
        "2026-12-20 15:20:00 ERROR payment Timeout\n"
        "2026-12-20 15:30:00 ERROR login Wrong password");  // no newline at the end

    CHECK(report.info == 1);
    CHECK(report.warnings == 1);
    CHECK(report.errors == 3);
    CHECK(report.skipped == 1);
    CHECK(top(report.errors_by_service, 1).front() == std::pair(std::string("payment"), std::size_t{2}));
    CHECK(report.errors_by_hour.at("2026-12-20 15") == 2);
}

// However the text is split, the pieces together must give the same report.
void splitting_the_text_never_changes_the_result() {
    std::string text;
    for (int i = 0; i < 500; ++i) {
        text += "2026-12-20 " + std::to_string(10 + i % 10) + ":00:00 ";
        text += i % 3 == 0 ? "ERROR payment Timeout\n" : "INFO web A line with a different length\n";
    }
    const Report expected = analyze_text(text);

    for (std::size_t parts = 1; parts <= 50; ++parts) {
        Report total;
        std::string joined;
        for (const auto piece : split_at_lines(text, parts)) {
            joined += piece;
            total.merge(analyze_text(piece));
        }
        CHECK(joined == text);
        CHECK(total == expected);
    }
}

void the_pool_runs_every_task_before_it_stops() {
    std::atomic<int> finished = 0;
    {
        ThreadPool pool(4);
        for (int i = 0; i < 1000; ++i) pool.submit([&finished] { ++finished; });
    }
    CHECK(finished == 1000);
}

void an_exception_in_a_task_reaches_the_caller() {
    ThreadPool pool(1);
    auto result = pool.submit([]() -> int { throw std::runtime_error("broken"); });
    bool caught = false;
    try {
        result.get();
    } catch (const std::runtime_error&) {
        caught = true;
    }
    CHECK(caught);
    CHECK(pool.submit([] { return 7; }).get() == 7);  // the thread is still alive
}

}  // namespace

int main() {
    a_correct_line_is_parsed();
    a_broken_line_is_refused();
    the_report_counts_levels_services_and_hours();
    splitting_the_text_never_changes_the_result();
    the_pool_runs_every_task_before_it_stops();
    an_exception_in_a_task_reaches_the_caller();

    if (failures == 0) std::cout << "All tests passed\n";
    return failures == 0 ? 0 : 1;
}
