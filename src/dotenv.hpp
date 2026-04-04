#pragma once
#include <string>
#include <optional>

namespace dotenv {

void init(const std::string& filename = ".env");
[[nodiscard]] std::optional<std::string> get(const std::string& key);

} // namespace dotenv
