#include "commands.hpp"
#include "../format.hpp"
#include "../print.hpp"
#include "../color.hpp"
#include "../output_mode.hpp"
#include "../schema.hpp"
#include <algorithm>
#include <format>

namespace cmd {

// Parse natural language query into Notion filter
// Supports: status:Done  priority:High  status:"In progress"  status:In_progress  free text
static json parse_query_to_filter(const std::string& query, const std::string& db_id, const INotionClient& client) {
    auto prop_types = schema::get_property_types(client, db_id);
    auto title_prop = schema::find_title_property(prop_types);

    json filters = json::array();
    std::string text_search;

    size_t i = 0;
    while (i < query.size()) {
        while (i < query.size() && query[i] == ' ') i++;
        if (i >= query.size()) break;

        auto colon = query.find(':', i);
        auto space = query.find(' ', i);

        if (colon != std::string::npos && (space == std::string::npos || colon < space)) {
            auto key = query.substr(i, colon - i);
            i = colon + 1;

            std::string val;
            if (i < query.size() && query[i] == '"') {
                i++;
                auto end_quote = query.find('"', i);
                if (end_quote != std::string::npos) {
                    val = query.substr(i, end_quote - i);
                    i = end_quote + 1;
                } else {
                    val = query.substr(i);
                    i = query.size();
                }
            } else {
                auto end = query.find(' ', i);
                val = query.substr(i, end - i);
                i = (end == std::string::npos) ? query.size() : end;
            }

            for (auto& c : val) if (c == '_') c = ' ';

            auto resolved = schema::resolve_property_name(key, prop_types);
            auto type = prop_types.contains(resolved) ? prop_types[resolved] : "rich_text";
            filters.push_back(schema::build_filter(resolved, type, val));
        } else {
            auto end = query.find(' ', i);
            auto word = query.substr(i, end - i);
            if (!text_search.empty()) text_search += ' ';
            text_search += word;
            i = (end == std::string::npos) ? query.size() : end;
        }
    }

    if (!text_search.empty()) {
        filters.push_back(schema::build_filter(title_prop, "title", text_search));
    }

    if (filters.empty()) return nullptr;
    if (filters.size() == 1) return filters[0];
    return {{"and", filters}};
}

void register_find(CLI::App& app, const INotionClient& client) {
    struct Args { std::string db_id, query; int limit = 20; };
    auto args = std::make_shared<Args>();

    auto* sub = app.add_subcommand("find", "Smart query with natural language filters");
    sub->add_option("db_id", args->db_id)->required();
    sub->add_option("query", args->query)->required();
    sub->add_option("-l,--limit", args->limit);

    sub->callback([&client, args] {
        auto filter = parse_query_to_filter(args->query, args->db_id, client);
        auto res = client.query_database(args->db_id, filter, nullptr, args->limit);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }

        if (is_json_mode()) {
            json out = json::array();
            for (const auto& p : res->results) out.push_back(json(p));
            io::println("{}", out.dump());
            return;
        }

        // Auto-detect display properties from schema
        auto prop_types = schema::get_property_types(client, args->db_id);
        std::string status_prop, priority_prop;
        for (const auto& [name, type] : prop_types) {
            if (type == "status" && status_prop.empty()) status_prop = name;
            if (type == "select") {
                auto lower = name;
                std::ranges::transform(lower, lower.begin(), ::tolower);
                if (lower == "priority" && priority_prop.empty()) priority_prop = name;
            }
        }

        io::println("{} results", res->results.size());
        for (const auto& p : res->results) {
            auto title = fmt::extract_title_from_props(p.properties);
            auto get_nested = [](const json& props, const std::string& prop, const std::string& type) -> std::string {
                if (prop.empty() || !props.contains(prop)) return "";
                const auto& v = props[prop];
                if (!v.contains(type) || v[type].is_null()) return "";
                return v[type].value("name", "");
            };
            auto status = get_nested(p.properties, status_prop, "status");
            auto priority = get_nested(p.properties, priority_prop, "select");

            if (is_llm_mode()) {
                io::println("{} status={} priority={} {}", p.id, status, priority, title);
            } else {
                io::println("  {}{}{} [{}{}{}] [{}{}{}] {}", color::muted(), p.id, color::reset(),
                    color::status_color(status), status, color::reset(),
                    color::priority_color(priority), priority, color::reset(), title);
            }
        }
    });
}

} // namespace cmd
