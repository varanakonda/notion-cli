#pragma once
#include "types.hpp"
#include <string>
#include <vector>

namespace fmt {

[[nodiscard]] std::string extract_title(const json& val);
[[nodiscard]] std::string extract_title_from_props(const json& props);
[[nodiscard]] std::string rich_text_join(const json& field);

void print_block(const json& block, int indent = 0);
[[nodiscard]] std::vector<json> text_to_blocks(const std::string& text);
[[nodiscard]] std::string sanitize_utf8(const std::string& input);

} // namespace fmt
