#include "commands.hpp"
#include "../format.hpp"
#include "../print.hpp"
#include "../progress.hpp"
#include "../color.hpp"
#include "../output_mode.hpp"
#include <map>
#include <set>

namespace cmd {

static bool is_empty(const json& prop) {
    auto type = prop.value("type", "");
    auto val = prop.value(type, json(nullptr));
    if (val.is_null()) return true;
    if (type == "title" || type == "rich_text") return val.empty();
    if (type == "multi_select" || type == "people" || type == "files") return val.empty();
    if (type == "number") return val.is_null();
    if (type == "url" || type == "email" || type == "phone_number")
        return val.is_null() || (val.is_string() && val.get<std::string>().empty());
    return false;
}

void register_validate(CLI::App& app, const INotionClient& client) {
    struct Args { std::string id; bool fix = false; };
    auto args = std::make_shared<Args>();

    auto* sub = app.add_subcommand("validate", "Validate database integrity");
    sub->add_option("id", args->id)->required();
    sub->add_flag("--fix", args->fix, "Attempt to auto-fix issues");

    sub->callback([&client, args] {
        auto pages = client.query_database_all(args->id);
        if (!pages) { io::eprintln("Error: {}", pages.error()); return; }

        int total = pages->size();
        int warnings = 0, errors = 0;

        // Check for empty titles
        std::vector<std::string> no_title;
        for (const auto& p : *pages) {
            auto title = fmt::extract_title_from_props(p.properties);
            if (title.empty()) {
                no_title.push_back(p.id);
                errors++;
            }
        }

        // Check for empty required fields
        std::map<std::string, int> empty_counts;
        for (const auto& p : *pages) {
            for (const auto& [key, val] : p.properties.items()) {
                if (is_empty(val)) empty_counts[key]++;
            }
        }

        // Check for duplicates (by title)
        std::map<std::string, std::vector<std::string>> title_map;
        for (const auto& p : *pages) {
            auto title = fmt::extract_title_from_props(p.properties);
            if (!title.empty()) title_map[title].push_back(p.id);
        }

        // Report
        io::println("Validation report for {} pages:\n", total);

        if (!no_title.empty()) {
            io::println("{}[ERROR]{} {} pages with empty title:", color::error(), color::reset(), no_title.size());
            for (const auto& id : no_title) io::println("  - {}{}{}", color::muted(), id, color::reset());
        }

        io::println("\nEmpty fields breakdown:");
        for (const auto& [prop, count] : empty_counts) {
            auto pct = 100.0 * count / total;
            if (pct > 50) {
                warnings++;
                io::println("  {}[WARN]{} {}: {} empty ({:.0f}%)", color::warn(), color::reset(), prop, count, pct);
            } else {
                io::println("  {}[INFO]{} {}: {} empty ({:.0f}%)", color::info(), color::reset(), prop, count, pct);
            }
        }

        int duplicates = 0;
        for (const auto& [title, ids] : title_map) {
            if (ids.size() > 1) {
                if (duplicates == 0) io::println("\n[WARN] Duplicate titles:");
                io::println("  \"{}\" × {} pages", title, ids.size());
                duplicates++;
                warnings++;
            }
        }

        io::println("\n{}--- Summary ---{}", color::bold(), color::reset());
        io::println("Total:    {}", total);
        io::println("Errors:   {}{}{}{}", errors > 0 ? color::error() : color::success(), errors, color::reset(), errors == 0 ? " ✓" : " ✗");
        io::println("Warnings: {}{}{}", warnings > 0 ? color::warn() : color::muted(), warnings, color::reset());
        auto score = total > 0 ? static_cast<int>(100.0 * (total - errors) / total) : 0;
        auto score_color = score >= 90 ? color::success() : score >= 70 ? color::warn() : color::error();
        io::println("Score:    {}{}%{}", score_color, score, color::reset());
    });
}

} // namespace cmd
