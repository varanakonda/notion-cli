#include "client.hpp"
#include "dotenv.hpp"
#include "output_mode.hpp"
#include "commands/commands.hpp"
#include <CLI/CLI.hpp>
#include "print.hpp"

int main(int argc, char** argv) {
    // Load .env but don't fail yet — --help should work without token
    dotenv::init();

    auto token = dotenv::get("NOTION_INTERNAL_INTEGRATION_SECRET");


    // Build CLI (needs client ref — use optional + lazy init)
    CLI::App app{"notion-cli — Notion API client (C++23)"};
    app.require_subcommand(1);

    bool json_flag = false, llm_flag = false;
    app.add_flag("--json,-j", json_flag, "Raw JSON output (for piping to jq)");
    app.add_flag("--llm", llm_flag, "Compact output optimized for AI agent context");

    std::string completion_shell;
    app.add_option("--generate-completions", completion_shell, "Generate shell completions (bash/zsh/fish)")
       ->expected(0, 1)
       ->default_val("bash");

    // Check token after CLI setup but before command registration
    if (!token) {
        // Still register app for --help to work, then fail on actual execution
        app.parse_complete_callback([&]() {
            io::eprintln("NOTION_INTERNAL_INTEGRATION_SECRET not set");
            io::eprintln("Set it in .env or as environment variable");
        });
        try {
            app.parse(argc, argv);
        } catch (const CLI::ParseError& e) {
            return app.exit(e);
        }
        return 1;
    }

    NotionClient client(std::move(*token));

    app.parse_complete_callback([&]() {
        if (json_flag) global_output_mode() = OutputMode::json;
        else if (llm_flag) global_output_mode() = OutputMode::llm;
    });

    cmd::register_me(app, client);
    cmd::register_search(app, client);
    cmd::register_page(app, client);
    cmd::register_db(app, client);
    cmd::register_block(app, client);
    cmd::register_tree(app, client);
    cmd::register_comment(app, client);
    cmd::register_export(app, client);
    cmd::register_import(app, client);
    cmd::register_batch(app, client);
    cmd::register_stats(app, client);
    cmd::register_validate(app, client);
    cmd::register_find(app, client);
    cmd::register_inspect(app, client);
    cmd::register_bulk(app, client);

    CLI11_PARSE(app, argc, argv);
    return 0;
}
