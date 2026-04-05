#include "commands.hpp"
#include "../format.hpp"
#include "../print.hpp"

namespace cmd {

void register_block(CLI::App& app, const INotionClient& client) {
    auto* sub = app.add_subcommand("block", "Block operations");
    sub->require_subcommand(1);

    auto id_list = std::make_shared<std::string>();
    auto* list = sub->add_subcommand("list", "List children (auto-paginate)");
    list->add_option("id", *id_list)->required();
    list->callback([&client, id_list] {
        auto res = client.get_all_children(*id_list);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        for (const auto& b : *res) {
            io::print("{} ", b.value("id", "?"));
            fmt::print_block(b, 0);
        }
    });

    auto id_get = std::make_shared<std::string>();
    auto* get = sub->add_subcommand("get", "Get block");
    get->add_option("id", *id_get)->required();
    get->callback([&client, id_get] {
        auto res = client.get_block(*id_get);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("{}", res->dump(2));
    });

    struct UpdateArgs { std::string id, data; };
    auto ua = std::make_shared<UpdateArgs>();
    auto* update = sub->add_subcommand("update", "Update block (JSON)");
    update->add_option("id", ua->id)->required();
    update->add_option("data", ua->data)->required();
    update->callback([&client, ua] {
        auto upd = json::parse(ua->data, nullptr, false);
        if (upd.is_discarded()) { io::eprintln("Invalid JSON"); return; }
        auto res = client.update_block(ua->id, upd);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("updated block: {}", ua->id);
    });

    auto id_del = std::make_shared<std::string>();
    auto* del = sub->add_subcommand("delete", "Delete (archive) block");
    del->add_option("id", *id_del)->required();
    del->callback([&client, id_del] {
        auto res = client.delete_block(*id_del);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("deleted block: {}", *id_del);
    });

    struct AppendArgs { std::string id, data; };
    auto aa = std::make_shared<AppendArgs>();
    auto* append = sub->add_subcommand("append", "Append children blocks (JSON array)");
    append->add_option("id", aa->id, "Parent block/page ID")->required();
    append->add_option("data", aa->data, "JSON array of block objects")->required();
    append->callback([&client, aa] {
        auto children = json::parse(aa->data, nullptr, false);
        if (children.is_discarded()) { io::eprintln("Invalid JSON"); return; }
        if (!children.is_array()) children = json::array({children});
        auto res = client.append_blocks(aa->id, children);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        auto count = (*res).contains("results") ? (*res)["results"].size() : 0;
        io::println("appended {} block(s) to {}", count, aa->id);
    });
}

} // namespace cmd
