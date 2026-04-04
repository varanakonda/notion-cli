#include "commands.hpp"
#include "../format.hpp"
#include "../print.hpp"
#include "../schema.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <format>

namespace fs = std::filesystem;

namespace cmd {

struct FrontMatter {
    std::map<std::string, std::string> fields;
    std::string body;
};

static FrontMatter parse_frontmatter(const std::string& content) {
    FrontMatter fm;
    if (!content.starts_with("---\n")) {
        fm.body = content;
        return fm;
    }

    auto end = content.find("\n---\n", 4);
    if (end == std::string::npos) {
        fm.body = content;
        return fm;
    }

    auto yaml = content.substr(4, end - 4);
    fm.body = content.substr(end + 5);

    std::istringstream ss(yaml);
    std::string line;
    while (std::getline(ss, line)) {
        auto colon = line.find(':');
        if (colon == std::string::npos) continue;
        auto key = line.substr(0, colon);
        auto val = line.substr(colon + 1);
        // trim
        while (!key.empty() && key.back() == ' ') key.pop_back();
        while (!val.empty() && val.front() == ' ') val.erase(val.begin());
        // strip quotes
        if (val.size() >= 2 && val.front() == '"' && val.back() == '"')
            val = val.substr(1, val.size() - 2);
        fm.fields[key] = val;
    }
    return fm;
}

void register_import(CLI::App& app, const INotionClient& client) {
    auto* sub = app.add_subcommand("import", "Import from Markdown/Obsidian");
    sub->require_subcommand(1);

    // import file → page
    struct FileArgs { std::string file, parent_id; };
    auto fa = std::make_shared<FileArgs>();
    auto* imp_file = sub->add_subcommand("file", "Import single .md file as page");
    imp_file->add_option("file", fa->file)->required();
    imp_file->add_option("parent_id", fa->parent_id)->required();
    imp_file->callback([&client, fa] {
        std::ifstream in(fa->file);
        if (!in) { io::eprintln("Cannot open: {}", fa->file); return; }
        std::string content((std::istreambuf_iterator<char>(in)), {});
        in.close();

        auto fm = parse_frontmatter(content);
        auto title = fm.fields.count("title") ? fm.fields["title"] : fs::path(fa->file).stem().string();

        auto blocks = fmt::text_to_blocks(fm.body);
        auto res = client.create_page(fa->parent_id, title, json(blocks));
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("imported: {} → {} {}", fa->file, res->id, res->url);
    });

    // import file → db page
    struct DbFileArgs { std::string file, db_id; };
    auto dfa = std::make_shared<DbFileArgs>();
    auto* imp_db = sub->add_subcommand("db-file", "Import .md file as database page");
    imp_db->add_option("file", dfa->file)->required();
    imp_db->add_option("db_id", dfa->db_id)->required();
    imp_db->callback([&client, dfa] {
        std::ifstream in(dfa->file);
        if (!in) { io::eprintln("Cannot open: {}", dfa->file); return; }
        std::string content((std::istreambuf_iterator<char>(in)), {});
        in.close();

        auto fm = parse_frontmatter(content);

        // Auto-detect schema to map frontmatter fields correctly
        auto prop_types = schema::get_property_types(client, dfa->db_id);
        auto title_prop = schema::find_title_property(prop_types);

        // Find title from frontmatter: try "title", then title property name, then filename
        auto title = fm.fields.count("title") ? fm.fields["title"] :
                     fm.fields.count(title_prop) ? fm.fields[title_prop] :
                     fs::path(dfa->file).stem().string();

        // Build properties from frontmatter using schema
        json props;
        props[title_prop] = {{"title", {{{"text", {{"content", title}}}}}}};

        for (const auto& [key, val] : fm.fields) {
            if (key == "title" || key == title_prop) continue;
            auto resolved = schema::resolve_property_name(key, prop_types);
            auto type = prop_types.contains(resolved) ? prop_types[resolved] : "";
            if (type == "status") props[resolved] = {{"status", {{"name", val}}}};
            else if (type == "select") props[resolved] = {{"select", {{"name", val}}}};
            else if (type == "multi_select") props[resolved] = {{"multi_select", {{{"name", val}}}}};
            else if (type == "checkbox") props[resolved] = {{"checkbox", val == "true" || val == "yes"}};
            else if (type == "number") props[resolved] = {{"number", std::stod(val)}};
            else if (type == "url") props[resolved] = {{"url", val}};
            else if (type == "email") props[resolved] = {{"email", val}};
            else if (type == "rich_text") props[resolved] = {{"rich_text", {{{"text", {{"content", val}}}}}}};
        }

        auto blocks = fmt::text_to_blocks(fm.body);
        auto res = client.create_db_page(dfa->db_id, props, json(blocks));
        if (!res) { io::eprintln("Error: {}", res.error()); return; }
        io::println("imported: {} → {} {}", dfa->file, res->id, res->url);
    });

    // import dir → db (bulk)
    struct DirArgs { std::string dir, db_id; };
    auto da = std::make_shared<DirArgs>();
    auto* imp_dir = sub->add_subcommand("dir", "Import all .md files from directory to database");
    imp_dir->add_option("dir", da->dir)->required();
    imp_dir->add_option("db_id", da->db_id)->required();
    imp_dir->callback([&client, da] {
        int count = 0, errors = 0;
        for (const auto& entry : fs::directory_iterator(da->dir)) {
            if (entry.path().extension() != ".md") continue;

            std::ifstream in(entry.path());
            if (!in) continue;
            std::string content((std::istreambuf_iterator<char>(in)), {});
            in.close();

            auto fm = parse_frontmatter(content);
            auto title = fm.fields.count("title") ? fm.fields["title"] : entry.path().stem().string();

            json props;
            props["Task"] = {{"title", {{{"text", {{"content", title}}}}}}};
            if (fm.fields.count("Status")) props["Status"] = {{"status", {{"name", fm.fields["Status"]}}}};
            if (fm.fields.count("Priority")) props["Priority"] = {{"select", {{"name", fm.fields["Priority"]}}}};

            auto blocks = fmt::text_to_blocks(fm.body);
            auto res = client.create_db_page(da->db_id, props, json(blocks));
            if (res) { count++; io::println("  {} → {}", entry.path().filename().string(), res->id); }
            else { errors++; io::eprintln("  {} FAILED: {}", entry.path().filename().string(), res.error()); }
        }
        io::println("Done. {} imported, {} errors", count, errors);
    });
}

} // namespace cmd
