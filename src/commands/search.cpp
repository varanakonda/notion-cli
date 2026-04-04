#include "commands.hpp"
#include "../format.hpp"
#include "../print.hpp"
#include "../output_mode.hpp"
#include "../color.hpp"

namespace cmd {

void register_search(CLI::App& app, const INotionClient& client) {
    struct Args { std::string query; int limit = 10; std::string filter; };
    auto args = std::make_shared<Args>();

    auto* sub = app.add_subcommand("search", "Search workspace");
    sub->add_option("query", args->query)->required();
    sub->add_option("-l,--limit", args->limit);
    sub->add_option("-f,--filter", args->filter, "page or database");

    sub->callback([&client, args] {
        auto filter_opt = args->filter.empty() ? std::optional<std::string>{} : std::optional{args->filter};
        auto res = client.search(args->query, filter_opt, args->limit);
        if (!res) { io::eprintln("Error: {}", res.error()); return; }

        if (is_json_mode()) {
            json out = json::array();
            for (const auto& r : res->results) out.push_back(r);
            io::println("{}", out.dump());
            return;
        }

        io::println("{} results (has_more: {})", res->results.size(), res->has_more);
        for (const auto& r : res->results) {
            auto obj = r.value("object", "?");
            auto id = r.value("id", "?");
            auto title = fmt::extract_title(r);
            if (is_llm_mode()) {
                io::println("{} {} {}", obj, id, title);
            } else {
                auto obj_color = obj == "page" ? color::cyan() : color::magenta();
                io::println("  [{}{}{}] {}{}{} {}", obj_color, obj, color::reset(), color::muted(), id, color::reset(), title);
            }
        }
    });
}

} // namespace cmd
