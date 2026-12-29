#pragma once

#include <optional>
#include <string_view>

enum class Level { Info, Warning, Error };

// One parsed line, for example:
//   2026-12-20 14:03:11 ERROR payment Timeout after 3000 ms
// The string_views point into the original text, so nothing is copied.
// They are only valid for as long as that text exists.
struct LogLine {
    std::string_view hour;  // "2026-12-20 14"
    Level level;
    std::string_view service;
    std::string_view message;
};

// Returns nothing when the line does not have the expected format.
std::optional<LogLine> parse_line(std::string_view line);
