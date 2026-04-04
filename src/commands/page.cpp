#include "commands.hpp"
#include "../format.hpp"
#include "../print.hpp"

namespace cmd {

void register_page(CLI::App& app, const INotionClient& client) {
    auto* sub = app.add_subcommand("page", "Page operations");
    sub->require_subcommand(1);

    // get
    auto id_get = std::make_shared<std::string>();
    auto* get = sub->add_subcommand("get", "Get page properties");
    get->add_option("id", *id_get)->required();
    get->callback([&client, id_get] {
        auto res = client.get_page(*id_get);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("{}", json(*res).dump(2));
    });

    // create
    struct CreateArgs { std::string parent_id, title, content; };
    auto ca = std::make_shared<CreateArgs>();
    auto* create = sub->add_subcommand("create", "Create page");
    create->add_option("parent_id", ca->parent_id)->required();
    create->add_option("title", ca->title)->required();
    create->add_option("-c,--content", ca->content);
    create->callback([&client, ca] {
        auto children = ca->content.empty() ? json(nullptr) : json(fmt::text_to_blocks(ca->content));
        auto res = client.create_page(ca->parent_id, ca->title, children);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("created: {} {}", res->id, res->url);
    });

    // update
    struct UpdateArgs { std::string id, properties; };
    auto ua = std::make_shared<UpdateArgs>();
    auto* update = sub->add_subcommand("update", "Update properties (JSON)");
    update->add_option("id", ua->id)->required();
    update->add_option("properties", ua->properties)->required();
    update->callback([&client, ua] {
        auto props = json::parse(ua->properties, nullptr, false);
        if (props.is_discarded()) { io::eprintln("Invalid JSON"); return; }
        auto res = client.update_page(ua->id, props);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("updated: {}", res->url);
    });

    // append
    struct AppendArgs { std::string id, text; };
    auto aa = std::make_shared<AppendArgs>();
    auto* append = sub->add_subcommand("append", "Append markdown content");
    append->add_option("id", aa->id)->required();
    append->add_option("text", aa->text)->required();
    append->callback([&client, aa] {
        auto blocks = fmt::text_to_blocks(aa->text);
        auto res = client.append_blocks(aa->id, json(blocks));
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("appended to {}", aa->id);
    });

    // archive
    auto id_arch = std::make_shared<std::string>();
    auto* archive = sub->add_subcommand("archive", "Archive page");
    archive->add_option("id", *id_arch)->required();
    archive->callback([&client, id_arch] {
        auto res = client.archive_page(*id_arch);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("archived: {}", res->url);
    });

    // unarchive
    auto id_unarch = std::make_shared<std::string>();
    auto* unarchive = sub->add_subcommand("unarchive", "Unarchive page");
    unarchive->add_option("id", *id_unarch)->required();
    unarchive->callback([&client, id_unarch] {
        auto res = client.archive_page(*id_unarch, false);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("unarchived: {}", res->url);
    });
}

} // namespace cmd
