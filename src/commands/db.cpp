#include "commands.hpp"
#include "../format.hpp"
#include "../print.hpp"

namespace cmd {

void register_db(CLI::App& app, const INotionClient& client) {
    auto* sub = app.add_subcommand("db", "Database operations");
    sub->require_subcommand(1);

    // get
    auto id_get = std::make_shared<std::string>();
    auto* get = sub->add_subcommand("get", "Get database schema");
    get->add_option("id", *id_get)->required();
    get->callback([&client, id_get] {
        auto res = client.get_database(*id_get);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("{}", res->dump(2));
    });

    // create
    struct CreateArgs { std::string parent_id, title, properties; };
    auto ca = std::make_shared<CreateArgs>();
    auto* create = sub->add_subcommand("create", "Create database");
    create->add_option("parent_id", ca->parent_id)->required();
    create->add_option("title", ca->title)->required();
    create->add_option("properties", ca->properties)->required();
    create->callback([&client, ca] {
        auto props = json::parse(ca->properties, nullptr, false);
        if (props.is_discarded()) { io::eprintln("Invalid JSON"); return; }
        auto res = client.create_database(ca->parent_id, ca->title, props);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("created db: {}", res->value("id", "?"));
    });

    // update
    struct UpdateArgs { std::string id, updates; };
    auto ua = std::make_shared<UpdateArgs>();
    auto* update = sub->add_subcommand("update", "Update database schema");
    update->add_option("id", ua->id)->required();
    update->add_option("updates", ua->updates)->required();
    update->callback([&client, ua] {
        auto upd = json::parse(ua->updates, nullptr, false);
        if (upd.is_discarded()) { io::eprintln("Invalid JSON"); return; }
        auto res = client.update_database(ua->id, upd);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("updated db: {}", ua->id);
    });

    // query
    struct QueryArgs { std::string id, filter, sort; int limit = 10; };
    auto qa = std::make_shared<QueryArgs>();
    auto* query = sub->add_subcommand("query", "Query database");
    query->add_option("id", qa->id)->required();
    query->add_option("-l,--limit", qa->limit);
    query->add_option("-F,--filter", qa->filter);
    query->add_option("-s,--sort", qa->sort);
    query->callback([&client, qa] {
        auto f = qa->filter.empty() ? json(nullptr) : json::parse(qa->filter, nullptr, false);
        auto s = qa->sort.empty() ? json(nullptr) : json::parse(qa->sort, nullptr, false);
        auto res = client.query_database(qa->id, f, s, qa->limit);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("{} pages (has_more: {})", res->results.size(), res->has_more);
        for (const auto& p : res->results)
            io::println("  {} {}", p.id, fmt::extract_title_from_props(p.properties));
    });

    // list
    auto id_list = std::make_shared<std::string>();
    auto* list = sub->add_subcommand("list", "List ALL pages (auto-paginate)");
    list->add_option("id", *id_list)->required();
    list->callback([&client, id_list] {
        auto res = client.query_database_all(*id_list);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("{} pages total", res->size());
        for (const auto& p : *res)
            io::println("  {} {}", p.id, fmt::extract_title_from_props(p.properties));
    });

    // add
    struct AddArgs { std::string id, properties, content; };
    auto aa = std::make_shared<AddArgs>();
    auto* add = sub->add_subcommand("add", "Add page to database");
    add->add_option("id", aa->id)->required();
    add->add_option("properties", aa->properties)->required();
    add->add_option("-c,--content", aa->content);
    add->callback([&client, aa] {
        auto props = json::parse(aa->properties, nullptr, false);
        if (props.is_discarded()) { io::eprintln("Invalid JSON"); return; }
        auto children = aa->content.empty() ? json(nullptr) : json(fmt::text_to_blocks(aa->content));
        auto res = client.create_db_page(aa->id, props, children);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("created: {} {}", res->id, res->url);
    });
}

} // namespace cmd
