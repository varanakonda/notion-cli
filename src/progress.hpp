#pragma once
#include <cstdio>
#include <format>
#include <string>

namespace progress {

inline void bar(int current, int total, const std::string& label = "") {
    if (total <= 0) return;
    constexpr int width = 30;
    int filled = (current * width) / total;
    int pct = (current * 100) / total;

    std::string bar_str(filled, '=');
    if (filled < width) bar_str += '>';
    bar_str.resize(width, ' ');

    auto line = std::format("\r  [{}] {}/{} {}% {}", bar_str, current, total, pct, label);
    std::fputs(line.c_str(), stderr);
    std::fflush(stderr);

    if (current >= total) std::fputc('\n', stderr);
}

inline void spinner(int tick, const std::string& label = "") {
    constexpr const char* frames[] = {"⠋", "⠙", "⠹", "⠸", "⠼", "⠴", "⠦", "⠧", "⠇", "⠏"};
    auto line = std::format("\r  {} {}", frames[tick % 10], label);
    std::fputs(line.c_str(), stderr);
    std::fflush(stderr);
}

inline void done(const std::string& msg = "") {
    auto line = std::format("\r  ✓ {}\n", msg);
    std::fputs(line.c_str(), stderr);
}

inline void clear_line() {
    std::fputs("\r\033[K", stderr);
}

} // namespace progress
