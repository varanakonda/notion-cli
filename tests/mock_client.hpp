#pragma once
#include "client_interface.hpp"
#include <functional>
#include <map>

class MockClient : public INotionClient {
public:
    // Configurable responses
    Result<User> me_result = User{"user-123", "Mock Bot", "bot"};
    Result<Paginated<json>> search_result = Paginated<json>{{}, false, {}};
    std::map<std::string, Result<Page>> page_results;
    Result<json> database_result = json::object();
    std::vector<Page> all_pages;
    Result<json> block_result = json::object();
    std::vector<json> all_children;
    Result<Paginated<json>> comments_result = Paginated<json>{{}, false, {}};

    // Track calls
    mutable std::vector<std::pair<std::string, json>> calls;

    Result<User> me() const override { return me_result; }

    Result<Paginated<json>> search(const std::string& query, std::optional<std::string>, uint32_t, std::optional<std::string>) const override {
        calls.push_back({"search", {{"query", query}}});
        return search_result;
    }

    Result<Page> get_page(const std::string& id) const override {
        calls.push_back({"get_page", {{"id", id}}});
        if (auto it = page_results.find(id); it != page_results.end()) return it->second;
        // Return from all_pages
        for (const auto& p : all_pages) if (p.id == id) return p;
        return std::unexpected("page not found: " + id);
    }

    Result<Page> create_page(const std::string& parent_id, const std::string& title, const json&) const override {
        calls.push_back({"create_page", {{"parent", parent_id}, {"title", title}}});
        return Page{"new-page-1", "https://notion.so/new-page-1", {}, false};
    }

    Result<Page> update_page(const std::string& id, const json& props) const override {
        calls.push_back({"update_page", {{"id", id}, {"properties", props}}});
        return Page{id, "https://notion.so/" + id, props, false};
    }

    Result<Page> archive_page(const std::string& id, bool archived) const override {
        calls.push_back({"archive_page", {{"id", id}, {"archived", archived}}});
        return Page{id, "https://notion.so/" + id, {}, archived};
    }

    Result<json> get_database(const std::string& id) const override {
        calls.push_back({"get_database", {{"id", id}}});
        return database_result;
    }

    Result<json> create_database(const std::string&, const std::string& title, const json&) const override {
        return json{{"id", "new-db-1"}, {"title", {{{"plain_text", title}}}}};
    }

    Result<json> update_database(const std::string& id, const json& updates) const override {
        calls.push_back({"update_database", {{"id", id}}});
        return updates;
    }

    Result<Paginated<Page>> query_database(const std::string& id, const json& filter, const json&,
                                            uint32_t page_size, std::optional<std::string>) const override {
        calls.push_back({"query_database", {{"id", id}, {"filter", filter}}});
        auto end = std::min(static_cast<size_t>(page_size), all_pages.size());
        std::vector<Page> subset(all_pages.begin(), all_pages.begin() + end);
        return Paginated<Page>{subset, false, {}};
    }

    Result<std::vector<Page>> query_database_all(const std::string& id, const json& filter, const json&) const override {
        calls.push_back({"query_database_all", {{"id", id}, {"filter", filter}}});
        return all_pages;
    }

    Result<Page> create_db_page(const std::string&, const json& props, const json&) const override {
        return Page{"new-db-page-1", "https://notion.so/new-db-page-1", props, false};
    }

    Result<json> get_block(const std::string& id) const override {
        calls.push_back({"get_block", {{"id", id}}});
        return block_result;
    }

    Result<Paginated<json>> get_block_children(const std::string& id, uint32_t, std::optional<std::string>) const override {
        calls.push_back({"get_block_children", {{"id", id}}});
        return Paginated<json>{all_children, false, {}};
    }

    Result<std::vector<json>> get_all_children(const std::string& id) const override {
        calls.push_back({"get_all_children", {{"id", id}}});
        return all_children;
    }

    Result<json> append_blocks(const std::string& id, const json& children) const override {
        calls.push_back({"append_blocks", {{"id", id}, {"count", children.size()}}});
        return json{{"results", children}};
    }

    Result<json> update_block(const std::string& id, const json&) const override {
        calls.push_back({"update_block", {{"id", id}}});
        return json{{"id", id}};
    }

    Result<json> delete_block(const std::string& id) const override {
        calls.push_back({"delete_block", {{"id", id}}});
        return json{{"id", id}, {"archived", true}};
    }

    Result<Paginated<json>> get_comments(const std::string& id) const override {
        calls.push_back({"get_comments", {{"id", id}}});
        return comments_result;
    }

    Result<json> create_comment(const std::string& page_id, const std::string& text) const override {
        calls.push_back({"create_comment", {{"page_id", page_id}, {"text", text}}});
        return json{{"id", "comment-1"}};
    }
};
