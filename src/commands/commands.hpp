#pragma once
#include <CLI/CLI.hpp>
#include "../client_interface.hpp"

namespace cmd {

void register_me(CLI::App& app, const INotionClient& client);
void register_search(CLI::App& app, const INotionClient& client);
void register_page(CLI::App& app, const INotionClient& client);
void register_db(CLI::App& app, const INotionClient& client);
void register_block(CLI::App& app, const INotionClient& client);
void register_tree(CLI::App& app, const INotionClient& client);
void register_comment(CLI::App& app, const INotionClient& client);
void register_export(CLI::App& app, const INotionClient& client);
void register_import(CLI::App& app, const INotionClient& client);
void register_batch(CLI::App& app, const INotionClient& client);
void register_stats(CLI::App& app, const INotionClient& client);
void register_validate(CLI::App& app, const INotionClient& client);
void register_find(CLI::App& app, const INotionClient& client);
void register_inspect(CLI::App& app, const INotionClient& client);
void register_bulk(CLI::App& app, const INotionClient& client);

} // namespace cmd
