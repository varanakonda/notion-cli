#include "dotenv.hpp"
#include <cstdlib>
#include <fstream>
#include <filesystem>

namespace dotenv {

void init(const std::string& filename) {
    namespace fs = std::filesystem;
    auto dir = fs::current_path();

    while (true) {
        if (auto candidate = dir / filename; fs::exists(candidate)) {
            std::ifstream f(candidate);
            std::string line;
            while (std::getline(f, line)) {
                if (line.empty() || line[0] == '#') continue;
                auto eq = line.find('=');
                if (eq == std::string::npos) continue;

                auto key = line.substr(0, eq);
                auto val = line.substr(eq + 1);

                // trim key and val
                while (!key.empty() && (key.back() == ' ' || key.back() == '\r' || key.back() == '\n')) key.pop_back();
                while (!val.empty() && (val.back() == ' ' || val.back() == '\r' || val.back() == '\n')) val.pop_back();
                while (!val.empty() && val.front() == ' ') val.erase(val.begin());

                // strip quotes
                if (val.size() >= 2) {
                    if ((val.front() == '"' && val.back() == '"') ||
                        (val.front() == '\'' && val.back() == '\''))
                        val = val.substr(1, val.size() - 2);
                }

                // only set if not already in env
                if (!std::getenv(key.c_str())) {
#ifdef _WIN32
                    _putenv_s(key.c_str(), val.c_str());
#else
                    setenv(key.c_str(), val.c_str(), 0);
#endif
                }
            }
            return;
        }

        auto parent = dir.parent_path();
        if (parent == dir) break;
        dir = parent;
    }
}

std::optional<std::string> get(const std::string& key) {
    if (auto* val = std::getenv(key.c_str()); val && val[0])
        return std::string(val);
    return std::nullopt;
}

} // namespace dotenv
