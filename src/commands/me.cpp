#include "commands.hpp"
#include "../print.hpp"

namespace cmd {

void register_me(CLI::App& app, const INotionClient& client) {
    app.add_subcommand("me", "Show bot info")->callback([&] {
        auto res = client.me();
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("bot: {} ({}), id: {}", res->name, res->type, res->id);
    });
}

} // namespace cmd
