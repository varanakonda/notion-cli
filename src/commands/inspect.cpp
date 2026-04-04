#include "commands.hpp"
#include "../format.hpp"
#include "../print.hpp"

namespace cmd {

void register_inspect(CLI::App& app, const INotionClient& client) {
    auto* sub = app.add_subcommand("inspect", "Inspect workspace structure");
    sub->require_subcommand(1);

    // inspect db — show schema
    auto id_db = std::make_shared<std::string>();
    auto* idb = sub->add_subcommand("db", "Show database schema and properties");
    idb->add_option("id", *id_db)->required();
    idb->callback([&client, id_db] {
        auto res = client.get_database(*id_db);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }

        auto title_arr = res->value("title", json::array());
        std::string title;
        for (const auto& t : title_arr) {
            if (t.contains("plain_text")) title += t["plain_text"].get<std::string>();
        }
        io::println("Database: {}", title);
        io::println("ID: {}", res->value("id", "?"));

        auto props = res->value("properties", json::object());
        io::println("\nProperties ({}):", props.size());
        for (const auto& [key, val] : props.items()) {
            auto type = val.value("type", "?");
            io::print("  {} ({})", key, type);

            if (type == "select" || type == "multi_select") {
                auto options = val.value(type, json::object()).value("options", json::array());
                if (!options.empty()) {
                    io::print(" → [");
                    for (size_t i = 0; i < options.size() && i < 10; i++) {
                        if (i > 0) io::print(", ");
                        io::print("{}", options[i].value("name", "?"));
                    }
                    if (options.size() > 10) io::print(", ...+{}", options.size() - 10);
                    io::print("]");
                }
            } else if (type == "status") {
                auto groups = val.value("status", json::object()).value("groups", json::object());
                for (const auto& [group_name, group_opts] : groups.items()) {
                    if (group_opts.is_array() && !group_opts.empty()) {
                        io::print(" {}:[", group_name);
                        for (size_t i = 0; i < group_opts.size(); i++) {
                            if (i > 0) io::print(",");
                            io::print("{}", group_opts[i].value("name", "?"));
                        }
                        io::print("]");
                    }
                }
            } else if (type == "relation") {
                auto rel_db = val.value("relation", json::object()).value("database_id", "");
                if (!rel_db.empty()) io::print(" → db:{}", rel_db);
            }
            io::println("");
        }
    });

    // inspect page — show page structure
    auto id_page = std::make_shared<std::string>();
    auto* ipg = sub->add_subcommand("page", "Show page structure and content summary");
    ipg->add_option("id", *id_page)->required();
    ipg->callback([&client, id_page] {
        auto page = client.get_page(*id_page);
        if (!page) { io::eprintln("Error: {}", page.error()); return; }

        auto title = fmt::extract_title_from_props(page->properties);
        io::println("Page: {}", title);
        io::println("ID: {}", page->id);
        io::println("URL: {}", page->url);
        io::println("Archived: {}", page->archived);

        io::println("\nProperties:");
        for (const auto& [key, val] : page->properties.items()) {
            auto type = val.value("type", "?");
            io::println("  {}: {} = {}", key, type, fmt::rich_text_join(val.value(type, json::array())).substr(0, 80));
        }

        auto blocks = client.get_all_children(*id_page);
        if (blocks) {
            int pages = 0, dbs = 0, headings = 0, paragraphs = 0, lists = 0, todos = 0, other = 0;
            for (const auto& b : *blocks) {
                auto t = b.value("type", "");
                if (t == "child_page") pages++;
                else if (t == "child_database") dbs++;
                else if (t.starts_with("heading")) headings++;
                else if (t == "paragraph") paragraphs++;
                else if (t.ends_with("list_item")) lists++;
                else if (t == "to_do") todos++;
                else other++;
            }
            io::println("\nContent ({} blocks):", blocks->size());
            if (pages) io::println("  child pages: {}", pages);
            if (dbs) io::println("  databases: {}", dbs);
            if (headings) io::println("  headings: {}", headings);
            if (paragraphs) io::println("  paragraphs: {}", paragraphs);
            if (lists) io::println("  list items: {}", lists);
            if (todos) io::println("  to-dos: {}", todos);
            if (other) io::println("  other: {}", other);
        }
    });
}

} // namespace cmd
