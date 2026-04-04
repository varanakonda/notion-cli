#include "format.hpp"
#include "print.hpp"
#include <sstream>
#include <format>

namespace fmt {

std::string rich_text_join(const json& field) {
    if (!field.is_array()) return {};
    std::string out;
    for (const auto& t : field) {
        if (t.contains("plain_text"))
            out += t["plain_text"].get<std::string>();
    }
    return out;
}

std::string extract_title_from_props(const json& props) {
    if (!props.is_object()) return {};
    for (const auto& [_, val] : props.items()) {
        if (val.value("type", "") == "title" && val.contains("title"))
            return rich_text_join(val["title"]);
    }
    return {};
}

std::string extract_title(const json& val) {
    if (val.contains("properties"))
        return extract_title_from_props(val["properties"]);
    if (val.contains("title"))
        return rich_text_join(val["title"]);
    return {};
}

static std::string block_text(const json& block, const std::string& btype) {
    if (block.contains(btype) && block[btype].contains("rich_text"))
        return rich_text_join(block[btype]["rich_text"]);
    return {};
}

void print_block(const json& block, int indent) {
    const auto btype = block.value("type", "?");
    const std::string pad(indent * 2, ' ');

    if (btype == "child_page") {
        io::println("{}{}{}", pad, "[page] ", block.value("child_page", json::object()).value("title", "?"));
    } else if (btype == "child_database") {
        io::println("{}{}{}", pad, "[db] ", block.value("child_database", json::object()).value("title", "?"));
    } else if (btype == "heading_1") {
        io::println("{}# {}", pad, block_text(block, btype));
    } else if (btype == "heading_2") {
        io::println("{}## {}", pad, block_text(block, btype));
    } else if (btype == "heading_3") {
        io::println("{}### {}", pad, block_text(block, btype));
    } else if (btype == "paragraph") {
        if (auto t = block_text(block, btype); !t.empty())
            io::println("{}{}", pad, t);
    } else if (btype == "bulleted_list_item") {
        io::println("{}- {}", pad, block_text(block, btype));
    } else if (btype == "numbered_list_item") {
        io::println("{}1. {}", pad, block_text(block, btype));
    } else if (btype == "to_do") {
        const auto& td = block.value("to_do", json::object());
        const auto checked = td.value("checked", false);
        io::println("{}- [{}] {}", pad, checked ? 'x' : ' ', rich_text_join(td.value("rich_text", json::array())));
    } else if (btype == "callout" || btype == "quote") {
        io::println("{}> {}", pad, block_text(block, btype));
    } else if (btype == "code") {
        const auto lang = block.value("code", json::object()).value("language", "");
        io::println("{}```{}", pad, lang);
        io::println("{}{}", pad, block_text(block, btype));
        io::println("{}```", pad);
    } else if (btype == "divider") {
        io::println("{}---", pad);
    } else if (btype == "image") {
        auto url = block.value("image", json::object()).value("external", json::object()).value("url", "");
        if (url.empty()) url = block.value("image", json::object()).value("file", json::object()).value("url", "");
        auto caption = rich_text_join(block.value("image", json::object()).value("caption", json::array()));
        io::println("{}![{}]({})", pad, caption, url);
    } else if (btype == "bookmark") {
        auto url = block.value("bookmark", json::object()).value("url", "");
        auto caption = rich_text_join(block.value("bookmark", json::object()).value("caption", json::array()));
        io::println("{}[{}]({})", pad, caption.empty() ? url : caption, url);
    } else if (btype == "embed") {
        auto url = block.value("embed", json::object()).value("url", "");
        io::println("{}[embed]({})", pad, url);
    } else if (btype == "file" || btype == "pdf" || btype == "video") {
        auto data = block.value(btype, json::object());
        auto url = data.value("external", json::object()).value("url", "");
        if (url.empty()) url = data.value("file", json::object()).value("url", "");
        io::println("{}[{}]({})", pad, btype, url);
    } else if (btype == "equation") {
        auto expr = block.value("equation", json::object()).value("expression", "");
        io::println("{}$${}$$", pad, expr);
    } else if (btype == "toggle") {
        io::println("{}<details><summary>{}</summary></details>", pad, block_text(block, btype));
    } else if (btype == "table_of_contents") {
        io::println("{}[Table of Contents]", pad);
    } else if (btype == "breadcrumb") {
        io::println("{}[Breadcrumb]", pad);
    } else if (btype == "link_preview") {
        auto url = block.value("link_preview", json::object()).value("url", "");
        io::println("{}[link]({})", pad, url);
    } else if (btype == "column_list" || btype == "column" || btype == "synced_block") {
        // Container blocks — children handled by recursive caller
    } else {
        io::println("{}<!-- unsupported: {} -->", pad, btype);
    }
}

std::string sanitize_utf8(const std::string& input) {
    std::string out;
    out.reserve(input.size());
    size_t i = 0;
    while (i < input.size()) {
        auto c = static_cast<unsigned char>(input[i]);
        size_t len = 0;
        if (c <= 0x7F) len = 1;
        else if ((c & 0xE0) == 0xC0) len = 2;
        else if ((c & 0xF0) == 0xE0) len = 3;
        else if ((c & 0xF8) == 0xF0) len = 4;

        if (len == 0 || i + len > input.size()) {
            out += '\xEF'; out += '\xBF'; out += '\xBD'; // U+FFFD replacement character
            ++i;
            continue;
        }

        bool valid = true;
        for (size_t j = 1; j < len; ++j) {
            if ((static_cast<unsigned char>(input[i + j]) & 0xC0) != 0x80) {
                valid = false;
                break;
            }
        }

        if (valid) {
            out.append(input, i, len);
            i += len;
        } else {
            out += '\xEF'; out += '\xBF'; out += '\xBD';
            ++i;
        }
    }
    return out;
}

std::vector<json> text_to_blocks(const std::string& text) {
    std::vector<json> blocks;
    auto safe_text = sanitize_utf8(text);
    std::istringstream ss(safe_text);
    std::string line;
    bool in_code = false;
    std::string code_lang, code_buf;

    while (std::getline(ss, line)) {
        auto start = line.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) continue;
        auto ls = line.substr(start);

        if (in_code) {
            if (ls.starts_with("```")) {
                auto content = code_buf.length() > 1900 ? code_buf.substr(0, 1900) : code_buf;
                blocks.push_back({{"object","block"},{"type","code"},{"code",{{"rich_text",{{{"type","text"},{"text",{{"content",content}}}}}},{"language",code_lang}}}});
                code_buf.clear();
                in_code = false;
            } else {
                if (!code_buf.empty()) code_buf += '\n';
                code_buf += line;
            }
            continue;
        }

        if (ls.starts_with("```")) {
            in_code = true;
            code_lang = ls.length() > 3 ? ls.substr(3) : "plain text";
            continue;
        }

        auto content = ls.length() > 1900 ? ls.substr(0, 1900) : ls;
        json block;

        if (ls.starts_with("# ") && !ls.starts_with("## ")) {
            block = {{"object","block"},{"type","heading_1"},{"heading_1",{{"rich_text",{{{"type","text"},{"text",{{"content",ls.substr(2)}}}}}}}}};
        } else if (ls.starts_with("## ") && !ls.starts_with("### ")) {
            block = {{"object","block"},{"type","heading_2"},{"heading_2",{{"rich_text",{{{"type","text"},{"text",{{"content",ls.substr(3)}}}}}}}}};
        } else if (ls.starts_with("### ") && !ls.starts_with("#### ")) {
            block = {{"object","block"},{"type","heading_3"},{"heading_3",{{"rich_text",{{{"type","text"},{"text",{{"content",ls.substr(4)}}}}}}}}};
        } else if (ls.starts_with("#### ")) {
            block = {{"object","block"},{"type","heading_3"},{"heading_3",{{"rich_text",{{{"type","text"},{"text",{{"content",ls.substr(5)}}}}}}}}};
        } else if (ls.starts_with("![")) {
            // ![alt](url) -> image block
            auto close_bracket = ls.find("](");
            auto close_paren = ls.find(')', close_bracket);
            if (close_bracket != std::string::npos && close_paren != std::string::npos) {
                auto url = ls.substr(close_bracket + 2, close_paren - close_bracket - 2);
                block = {{"object","block"},{"type","image"},{"image",{{"type","external"},{"external",{{"url",url}}}}}};
            } else {
                block = {{"object","block"},{"type","paragraph"},{"paragraph",{{"rich_text",{{{"type","text"},{"text",{{"content",content}}}}}}}}};
            }
        } else if (ls.starts_with("- [ ] ")) {
            block = {{"object","block"},{"type","to_do"},{"to_do",{{"rich_text",{{{"type","text"},{"text",{{"content",ls.substr(6)}}}}}},{"checked",false}}}};
        } else if (ls.starts_with("- [x] ") || ls.starts_with("- [X] ")) {
            block = {{"object","block"},{"type","to_do"},{"to_do",{{"rich_text",{{{"type","text"},{"text",{{"content",ls.substr(6)}}}}}},{"checked",true}}}};
        } else if (ls.starts_with("- ")) {
            block = {{"object","block"},{"type","bulleted_list_item"},{"bulleted_list_item",{{"rich_text",{{{"type","text"},{"text",{{"content",ls.substr(2)}}}}}}}}};
        } else if (ls.starts_with("> ")) {
            block = {{"object","block"},{"type","quote"},{"quote",{{"rich_text",{{{"type","text"},{"text",{{"content",ls.substr(2)}}}}}}}}};
        } else if (ls == "---") {
            block = {{"object","block"},{"type","divider"},{"divider",json::object()}};
        } else {
            block = {{"object","block"},{"type","paragraph"},{"paragraph",{{"rich_text",{{{"type","text"},{"text",{{"content",content}}}}}}}}};
        }

        blocks.push_back(std::move(block));
        if (blocks.size() >= 100) break;
    }
    return blocks;
}

} // namespace fmt
