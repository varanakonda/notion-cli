#include "commands.hpp"
#include "../format.hpp"
#include "../print.hpp"
#include "../progress.hpp"
#include "../color.hpp"
#include "../output_mode.hpp"
#include <map>

namespace cmd {

static std::string get_prop_value(const json& prop) {
    auto type = prop.value("type", "");
    if (type == "select" || type == "status") {
        auto obj = prop.value(type, json(nullptr));
        return obj.is_null() ? "(empty)" : obj.value("name", "(empty)");
    } else if (type == "multi_select") {
        auto arr = prop.value("multi_select", json::array());
        if (arr.empty()) return "(empty)";
        std::string result;
        for (const auto& item : arr) {
            if (!result.empty()) result += ", ";
            result += item.value("name", "");
        }
        return result;
    } else if (type == "checkbox") {
        return prop.value("checkbox", false) ? "true" : "false";
    } else if (type == "people") {
        auto arr = prop.value("people", json::array());
        if (arr.empty()) return "(empty)";
        std::string result;
        for (const auto& p : arr) {
            if (!result.empty()) result += ", ";
            result += p.value("name", "?");
        }
        return result;
    }
    return "(unsupported)";
}

void register_stats(CLI::App& app, const INotionClient& client) {
    struct Args { std::string id, group_by; };
    auto args = std::make_shared<Args>();

    auto* sub = app.add_subcommand("stats", "Database statistics and breakdown");
    sub->add_option("id", args->id)->required();
    sub->add_option("-g,--group-by", args->group_by, "Property to group by (e.g. Status, Priority, Type)");

    sub->callback([&client, args] {
        progress::spinner(0, "Loading database...");
        auto pages = client.query_database_all(args->id);
        progress::clear_line();
        if (!pages) { io::eprintln("Error: {}", pages.error()); return; }

        io::println("Database: {} pages total", pages->size());

        if (args->group_by.empty()) {
            // Default: show breakdown by Status
            args->group_by = "Status";
        }

        std::map<std::string, int> counts;
        for (const auto& p : *pages) {
            if (!p.properties.contains(args->group_by)) continue;
            auto val = get_prop_value(p.properties[args->group_by]);
            counts[val]++;
        }

        if (counts.empty()) {
            if (is_json_mode()) io::println("{{}}");
            else io::println("  No data for property '{}'", args->group_by);
            return;
        }

        // JSON mode: output raw data
        if (is_json_mode()) {
            json out = {{"total", pages->size()}, {"group_by", args->group_by}, {"breakdown", json::object()}};
            for (const auto& [k, v] : counts) out["breakdown"][k] = v;
            io::println("{}", out.dump());
            return;
        }

        // LLM mode: compact one-line-per-item
        if (is_llm_mode()) {
            io::println("stats total={} group={}", pages->size(), args->group_by);
            for (const auto& [k, v] : counts) io::println("{}={} {:.0f}%", k, v, 100.0 * v / pages->size());
            return;
        }

        io::println("\nBreakdown by {}:", args->group_by);

        // Sort by count desc
        std::vector<std::pair<std::string, int>> sorted(counts.begin(), counts.end());
        std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return b.second < a.second; });

        int max_label = 0;
        for (const auto& [k, _] : sorted) max_label = std::max(max_label, static_cast<int>(k.size()));

        for (const auto& [label, count] : sorted) {
            auto bar_len = static_cast<int>(40.0 * count / pages->size());
            char bar_char = color::enabled() ? '#' : '-';
            std::string bar(bar_len, bar_char);
            auto pct = 100.0 * count / pages->size();
            // Color based on property type
            std::string c;
            if (args->group_by == "Status") c = color::status_color(label);
            else if (args->group_by == "Priority") c = color::priority_color(label);
            else if (args->group_by == "Type") c = color::type_color(label);
            else c = color::cyan();
            io::println("  {}{:>{}}{} {:>3}  {:5.1f}%  {}{}{}", color::bold(), label, max_label, color::reset(), count, pct, c, bar, color::reset());
        }
    });
}

} // namespace cmd
