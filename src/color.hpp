#pragma once
#include <string>
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace color {

// Auto-detect: disable colors if NO_COLOR env set or not a TTY
// FORCE_COLOR=1 overrides isatty check (for pipe to Freeze/screenshot tools)
inline bool enabled() {
    static const bool e = []() {
        if (std::getenv("NO_COLOR")) return false;
        if (std::getenv("FORCE_COLOR")) return true;
#ifdef _WIN32
        // Enable ANSI on Windows 10+
        HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        if (GetConsoleMode(h, &mode)) {
            SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
            return true;
        }
        return false;
#else
        return isatty(fileno(stdout)) != 0;
#endif
    }();
    return e;
}

// ANSI codes
inline std::string reset()   { return enabled() ? "\033[0m"  : ""; }
inline std::string bold()    { return enabled() ? "\033[1m"  : ""; }
inline std::string dim()     { return enabled() ? "\033[2m"  : ""; }

// Foreground
inline std::string red()     { return enabled() ? "\033[31m" : ""; }
inline std::string green()   { return enabled() ? "\033[32m" : ""; }
inline std::string yellow()  { return enabled() ? "\033[33m" : ""; }
inline std::string blue()    { return enabled() ? "\033[34m" : ""; }
inline std::string magenta() { return enabled() ? "\033[35m" : ""; }
inline std::string cyan()    { return enabled() ? "\033[36m" : ""; }
inline std::string white()   { return enabled() ? "\033[37m" : ""; }
inline std::string gray()    { return enabled() ? "\033[90m" : ""; }

// Bright foreground
inline std::string bright_red()     { return enabled() ? "\033[91m" : ""; }
inline std::string bright_green()   { return enabled() ? "\033[92m" : ""; }
inline std::string bright_yellow()  { return enabled() ? "\033[93m" : ""; }
inline std::string bright_blue()    { return enabled() ? "\033[94m" : ""; }
inline std::string bright_magenta() { return enabled() ? "\033[95m" : ""; }
inline std::string bright_cyan()    { return enabled() ? "\033[96m" : ""; }

// Semantic
inline std::string success() { return bright_green(); }
inline std::string error()   { return bright_red(); }
inline std::string warn()    { return bright_yellow(); }
inline std::string info()    { return bright_blue(); }
inline std::string muted()   { return gray(); }

// Notion status colors
inline std::string status_color(const std::string& status) {
    if (status == "Done") return green();
    if (status == "In progress") return yellow();
    if (status == "Not started") return gray();
    return reset();
}

// Priority colors
inline std::string priority_color(const std::string& priority) {
    if (priority == "Urgent") return bright_red();
    if (priority == "High") return red();
    if (priority == "Medium") return yellow();
    if (priority == "Low") return blue();
    return gray();
}

// Type colors
inline std::string type_color(const std::string& type) {
    if (type == "Bug") return red();
    if (type == "Feature") return green();
    if (type == "Improvement") return cyan();
    if (type == "Research") return magenta();
    if (type == "DevOps") return gray();
    return reset();
}

} // namespace color
