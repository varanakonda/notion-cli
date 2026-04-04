#include "commands.hpp"
#include "../format.hpp"
#include "../print.hpp"

namespace cmd {

static void print_tree(const INotionClient& client, const std::string& id, int depth, int max_depth) {
    auto res = client.get_all_children(id);
    if (!res) { io::eprintln("Error: {}", res.error()); return; }

    for (const auto& b : *res) {
        fmt::print_block(b, depth);
        const auto btype = b.value("type", "");
        const auto has_ch = b.value("has_children", false);
        const auto bid = b.value("id", "");
        if ((btype == "child_page" || has_ch) && depth < max_depth && !bid.empty()) {
            print_tree(client, bid, depth + 1, max_depth);
        }
    }
}

void register_tree(CLI::App& app, const INotionClient& client) {
    struct Args { std::string id; int depth = 3; };
    auto args = std::make_shared<Args>();

    auto* sub = app.add_subcommand("tree", "Print page tree (recursive)");
    sub->add_option("id", args->id)->required();
    sub->add_option("-d,--depth", args->depth);

    sub->callback([&client, args] {
        print_tree(client, args->id, 0, args->depth);
    });
}

} // namespace cmd
