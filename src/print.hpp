#pragma once
// Workaround: std::println not linkable on MinGW GCC 14.
// Uses std::format + fputs instead.
#include <format>
#include <cstdio>
#include <string_view>

namespace io {

template<typename... Args>
void println(std::format_string<Args...> fmt, Args&&... args) {
    auto s = std::format(fmt, std::forward<Args>(args)...);
    std::puts(s.c_str());
}

template<typename... Args>
void eprintln(std::format_string<Args...> fmt, Args&&... args) {
    auto s = std::format(fmt, std::forward<Args>(args)...);
    std::fputs(s.c_str(), stderr);
    std::fputc('\n', stderr);
}

template<typename... Args>
void print(std::format_string<Args...> fmt, Args&&... args) {
    auto s = std::format(fmt, std::forward<Args>(args)...);
    std::fputs(s.c_str(), stdout);
}

} // namespace io
