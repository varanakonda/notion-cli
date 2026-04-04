#include "commands.hpp"
#include "../format.hpp"
#include "../print.hpp"
#include "../progress.hpp"
#include <filesystem>
#include <fstream>
#include <format>
#include <algorithm>

namespace fs = std::filesystem;

namespace cmd {

static std::string sanitize_filename(const std::string& name) {
    std::string result;
    result.reserve(name.size());
    for (char c : name) {
        if (c == '<' || c == '>' || c == ':' || c == '"' || c == '/' ||
            c == '\\' || c == '|' || c == '?' || c == '*')
            result += '-';
        else
            result += c;
    }
    if (result.size() > 100) result.resize(100);
    return result;
}

static std::string property_to_yaml(const json& prop) {
    auto type = prop.value("type", "");
    if (type == "title" || type == "rich_text") {
        return fmt::rich_text_join(prop.value(type, json::array()));
    } else if (type == "number") {
        auto val = prop.value("number", json(nullptr));
        return val.is_null() ? "" : std::to_string(val.get<double>());
    } else if (type == "select" || type == "status") {
        auto obj = prop.value(type, json::object());
        return obj.is_null() ? "" : obj.value("name", "");
    } else if (type == "multi_select") {
        auto arr = prop.value("multi_select", json::array());
        std::string result;
        for (const auto& item : arr) {
            if (!result.empty()) result += ", ";
            result += item.value("name", "");
        }
        return result;
    } else if (type == "date") {
        auto obj = prop.value("date", json(nullptr));
        return obj.is_null() ? "" : obj.value("start", "");
    } else if (type == "checkbox") {
        return prop.value("checkbox", false) ? "true" : "false";
    } else if (type == "url") {
        auto val = prop.value("url", json(nullptr));
        return val.is_null() ? "" : val.get<std::string>();
    } else if (type == "email") {
        auto val = prop.value("email", json(nullptr));
        return val.is_null() ? "" : val.get<std::string>();
    } else if (type == "phone_number") {
        auto val = prop.value("phone_number", json(nullptr));
        return val.is_null() ? "" : val.get<std::string>();
    }
    return "";
}

static std::string blocks_to_markdown(const std::vector<json>& blocks) {
    std::string md;
    for (const auto& b : blocks) {
        auto type = b.value("type", "");
        auto text = [&](const std::string& t) {
            return fmt::rich_text_join(b.value(t, json::object()).value("rich_text", json::array()));
        };

        if (type == "heading_1") md += std::format("# {}\n\n", text(type));
        else if (type == "heading_2") md += std::format("## {}\n\n", text(type));
        else if (type == "heading_3") md += std::format("### {}\n\n", text(type));
        else if (type == "paragraph") {
            auto t = text(type);
            if (!t.empty()) md += t + "\n\n";
        }
        else if (type == "bulleted_list_item") md += std::format("- {}\n", text(type));
        else if (type == "numbered_list_item") md += std::format("1. {}\n", text(type));
        else if (type == "to_do") {
            auto td = b.value("to_do", json::object());
            auto checked = td.value("checked", false);
            md += std::format("- [{}] {}\n", checked ? 'x' : ' ',
                fmt::rich_text_join(td.value("rich_text", json::array())));
        }
        else if (type == "callout" || type == "quote")
            md += std::format("> {}\n\n", text(type));
        else if (type == "code") {
            auto code = b.value("code", json::object());
            auto lang = code.value("language", "");
            md += std::format("```{}\n{}\n```\n\n", lang,
                fmt::rich_text_join(code.value("rich_text", json::array())));
        }
        else if (type == "divider") md += "---\n\n";
    }
    return md;
}

static void export_page(const INotionClient& client, const std::string& page_id, const fs::path& output_dir) {
    auto page_res = client.get_page(page_id);
    if (!page_res) { io::eprintln("Error getting page {}: {}", page_id, page_res.error()); return; }

    auto title = fmt::extract_title_from_props(page_res->properties);
    if (title.empty()) title = page_id;

    // Build YAML frontmatter
    std::string frontmatter = "---\n";
    frontmatter += std::format("notion_id: {}\n", page_res->id);
    frontmatter += std::format("notion_url: {}\n", page_res->url);

    for (const auto& [key, val] : page_res->properties.items()) {
        auto yaml_val = property_to_yaml(val);
        if (!yaml_val.empty()) {
            // Escape YAML strings
            if (yaml_val.find(':') != std::string::npos || yaml_val.find('#') != std::string::npos)
                frontmatter += std::format("{}: \"{}\"\n", key, yaml_val);
            else
                frontmatter += std::format("{}: {}\n", key, yaml_val);
        }
    }
    frontmatter += "---\n\n";

    // Get blocks content
    auto blocks_res = client.get_all_children(page_id);
    std::string content;
    if (blocks_res) {
        content = blocks_to_markdown(*blocks_res);
    }

    // Write file
    auto filename = sanitize_filename(title) + ".md";
    auto filepath = output_dir / filename;
    std::ofstream out(filepath);
    out << frontmatter << "# " << title << "\n\n" << content;
    out.close();
    io::println("  exported: {}", filepath.string());
}

void register_export(CLI::App& app, const INotionClient& client) {
    auto* sub = app.add_subcommand("export", "Export to Markdown/Obsidian");
    sub->require_subcommand(1);

    // export page
    struct PageArgs { std::string id, output; };
    auto pa = std::make_shared<PageArgs>();
    auto* ep = sub->add_subcommand("page", "Export single page");
    ep->add_option("id", pa->id)->required();
    ep->add_option("-o,--output", pa->output, "Output directory")->default_val(".");
    ep->callback([&client, pa] {
        fs::create_directories(pa->output);
        export_page(client, pa->id, pa->output);
    });

    // export db
    struct DbArgs { std::string id, output; };
    auto da = std::make_shared<DbArgs>();
    auto* ed = sub->add_subcommand("db", "Export entire database");
    ed->add_option("id", da->id)->required();
    ed->add_option("-o,--output", da->output, "Output directory")->default_val(".");
    ed->callback([&client, da] {
        fs::create_directories(da->output);
        auto pages = client.query_database_all(da->id);
        if (!pages) { io::eprintln("Error: {}", pages.error()); return; }
        auto total = static_cast<int>(pages->size());
        io::println("Exporting {} pages...", total);
        int i = 0;
        for (const auto& p : *pages) {
            auto title = fmt::extract_title_from_props(p.properties);
            progress::bar(i, total, title.substr(0, 40));
            export_page(client, p.id, da->output);
            i++;
        }
        progress::bar(total, total);
        progress::done(std::format("{} pages exported to {}", total, da->output));
    });
}

} // namespace cmd
