#include "commands.hpp"
#include "../format.hpp"
#include "../print.hpp"
#include <fstream>
#include <chrono>

namespace cmd {

void register_batch(CLI::App& app, const INotionClient& client) {
    struct Args { std::string file, ops_json; };
    auto args = std::make_shared<Args>();

    auto* sub = app.add_subcommand("batch", "Execute multiple operations from JSON");
    sub->add_option("--file,-f", args->file, "JSON file with operations");
    sub->add_option("--ops", args->ops_json, "Inline JSON operations");

    sub->callback([&client, args] {
        json operations;

        if (!args->file.empty()) {
            std::ifstream in(args->file);
            if (!in) { io::eprintln("Cannot open: {}", args->file); return; }
            operations = json::parse(in, nullptr, false);
        } else if (!args->ops_json.empty()) {
            operations = json::parse(args->ops_json, nullptr, false);
        } else {
            io::eprintln("Provide --file or --ops"); return;
        }

        if (!operations.is_array()) { io::eprintln("Operations must be a JSON array"); return; }

        int success = 0, failed = 0;
        for (size_t i = 0; i < operations.size(); i++) {
            const auto& op = operations[i];
            auto action = op.value("op", "");
            auto type = op.value("type", "");
            auto id = op.value("id", "");

            auto start = std::chrono::steady_clock::now();
            Result<json> res = std::unexpected("unknown operation");

            if (action == "get" && type == "page") {
                auto r = client.get_page(id);
                res = r ? Result<json>(json(*r)) : std::unexpected(r.error());
            } else if (action == "get" && type == "block") {
                res = client.get_block(id);
            } else if (action == "update" && type == "page") {
                auto r = client.update_page(id, op.value("data", json::object()));
                res = r ? Result<json>(json(*r)) : std::unexpected(r.error());
            } else if (action == "create" && type == "page") {
                auto title = op.value("title", "Untitled");
                auto parent = op.value("parent", "");
                auto r = client.create_page(parent, title);
                res = r ? Result<json>(json(*r)) : std::unexpected(r.error());
            } else if (action == "query" && type == "database") {
                auto r = client.query_database(id, op.value("filter", json(nullptr)),
                    op.value("sorts", json(nullptr)), op.value("page_size", 10));
                if (r) {
                    json j; j["count"] = r->results.size(); j["has_more"] = r->has_more;
                    res = j;
                } else { res = std::unexpected(r.error()); }
            } else if (action == "append" && type == "block") {
                res = client.append_blocks(id, op.value("children", json::array()));
            } else if (action == "delete" && type == "page") {
                auto r = client.archive_page(id);
                res = r ? Result<json>(json(*r)) : std::unexpected(r.error());
            } else if (action == "delete" && type == "block") {
                res = client.delete_block(id);
            }

            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - start).count();

            if (res) {
                success++;
                io::println("  [{}] {} {} → ok ({}ms)", i, action, type, elapsed);
            } else {
                failed++;
                io::eprintln("  [{}] {} {} → FAILED: {} ({}ms)", i, action, type, res.error(), elapsed);
            }
        }
        io::println("\nBatch complete: {} success, {} failed", success, failed);
    });
}

} // namespace cmd
