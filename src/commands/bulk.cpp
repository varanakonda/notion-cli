#include "commands.hpp"
#include "../format.hpp"
#include "../print.hpp"
#include "../schema.hpp"

namespace cmd {

// Parse "property=value" where clause into Notion filter using DB schema
static json parse_where(const std::string& where, const std::string& db_id, const INotionClient& client) {
    auto eq = where.find('=');
    if (eq == std::string::npos) return nullptr;
    auto key = where.substr(0, eq);
    auto val = where.substr(eq + 1);
    for (auto& c : val) if (c == '_') c = ' ';

    auto prop_types = schema::get_property_types(client, db_id);
    auto resolved = schema::resolve_property_name(key, prop_types);
    auto type = prop_types.contains(resolved) ? prop_types[resolved] : "rich_text";
    return schema::build_filter(resolved, type, val);
}

void register_bulk(CLI::App& app, const INotionClient& client) {
    auto* sub = app.add_subcommand("bulk", "Mass operations on database pages");
    sub->require_subcommand(1);

    // bulk update
    struct UpdateArgs { std::string db_id, where, set_props; };
    auto ua = std::make_shared<UpdateArgs>();
    auto* upd = sub->add_subcommand("update", "Update pages matching filter");
    upd->add_option("db_id", ua->db_id)->required();
    upd->add_option("--where,-w", ua->where, "Filter: property=value (e.g. Status=Backlog)")->required();
    upd->add_option("--set,-s", ua->set_props, "Properties JSON to set")->required();
    upd->callback([&client, ua] {
        auto filter = parse_where(ua->where, ua->db_id, client);
        if (filter.is_null()) { io::eprintln("Invalid where: use property=value"); return; }

        auto pages = client.query_database_all(ua->db_id, filter);
        if (!pages) { io::eprintln("Error: {}", pages.error()); return; }

        auto props = json::parse(ua->set_props, nullptr, false);
        if (props.is_discarded()) { io::eprintln("Invalid JSON for --set"); return; }

        io::println("Updating {} pages...", pages->size());
        int ok = 0, fail = 0;
        for (const auto& p : *pages) {
            auto res = client.update_page(p.id, props);
            if (res) { ok++; } else { fail++; io::eprintln("  {} FAILED: {}", p.id, res.error()); }
        }
        io::println("Done: {} updated, {} failed", ok, fail);
    });

    // bulk archive
    struct ArchiveArgs { std::string db_id, where; };
    auto aa = std::make_shared<ArchiveArgs>();
    auto* arch = sub->add_subcommand("archive", "Archive pages matching filter");
    arch->add_option("db_id", aa->db_id)->required();
    arch->add_option("--where,-w", aa->where, "Filter: property=value")->required();
    arch->callback([&client, aa] {
        auto filter = parse_where(aa->where, aa->db_id, client);
        if (filter.is_null()) { io::eprintln("Invalid where: use property=value"); return; }

        auto pages = client.query_database_all(aa->db_id, filter);
        if (!pages) { io::eprintln("Error: {}", pages.error()); return; }

        io::println("Archiving {} pages...", pages->size());
        int ok = 0, fail = 0;
        for (const auto& p : *pages) {
            auto res = client.archive_page(p.id);
            if (res) { ok++; } else { fail++; }
        }
        io::println("Done: {} archived, {} failed", ok, fail);
    });
}

} // namespace cmd
