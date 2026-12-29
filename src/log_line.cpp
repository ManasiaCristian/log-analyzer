#include "log_line.h"

namespace {

// Cuts the first word off the text and returns it.
std::string_view take_word(std::string_view& text) {
    const auto end = text.find(' ');
    const auto word = text.substr(0, end);
    text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
    return word;
}

// '0' in the pattern stands for any digit. Everything else must match exactly.
bool matches(std::string_view text, std::string_view pattern) {
    if (text.size() != pattern.size()) return false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const bool is_digit = text[i] >= '0' && text[i] <= '9';
        if (pattern[i] == '0' ? !is_digit : text[i] != pattern[i]) return false;
    }
    return true;
}

std::optional<Level> parse_level(std::string_view word) {
    if (word == "INFO") return Level::Info;
    if (word == "WARN") return Level::Warning;
    if (word == "ERROR") return Level::Error;
    return std::nullopt;
}

}  // namespace

std::optional<LogLine> parse_line(std::string_view line) {
    // Files written on Windows end their lines with \r\n.
    if (line.ends_with('\r')) line.remove_suffix(1);

    constexpr std::string_view time_pattern = "0000-00-00 00:00:00";
    constexpr std::size_t hour_length = 13;  // "2026-12-20 14"

    if (line.size() <= time_pattern.size() || line[time_pattern.size()] != ' ') return std::nullopt;
    if (!matches(line.substr(0, time_pattern.size()), time_pattern)) return std::nullopt;

    auto rest = line.substr(time_pattern.size() + 1);
    const auto level = parse_level(take_word(rest));
    const auto service = take_word(rest);
    if (!level || service.empty() || rest.empty()) return std::nullopt;

    return LogLine{line.substr(0, hour_length), *level, service, rest};
}
