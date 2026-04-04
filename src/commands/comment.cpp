#include "commands.hpp"
#include "../format.hpp"
#include "../print.hpp"
#include <string>

namespace cmd {

void register_comment(CLI::App& app, const INotionClient& client) {
    auto* sub = app.add_subcommand("comment", "Comment operations");
    sub->require_subcommand(1);

    auto id_list = std::make_shared<std::string>();
    auto* list = sub->add_subcommand("list", "List comments");
    list->add_option("id", *id_list)->required();
    list->callback([&client, id_list] {
        auto res = client.get_comments(*id_list);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("{} comments", res->results.size());
        for (const auto& c : res->results) {
            auto text = fmt::rich_text_join(c.value("rich_text", json::array()));
            auto created_by = c.value("created_by", json::object());
            auto author = created_by.value("name", created_by.value("type", "bot"));
            io::println("  [{}] {}", author, text);
        }
    });

    struct AddArgs { std::string page_id, text; };
    auto aa = std::make_shared<AddArgs>();
    auto* add = sub->add_subcommand("add", "Add comment to page");
    add->add_option("page_id", aa->page_id)->required();
    add->add_option("text", aa->text)->required();
    add->callback([&client, aa] {
        auto res = client.create_comment(aa->page_id, fmt::sanitize_utf8(aa->text));
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("comment added to {}", aa->page_id);
    });
}

} // namespace cmd
