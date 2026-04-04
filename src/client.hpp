#pragma once
#include "client_interface.hpp"
#include <cstdint>

class NotionClient : public INotionClient {
public:
    explicit NotionClient(std::string token, std::string version = "2025-09-03");
    ~NotionClient();

    NotionClient(const NotionClient&) = delete;
    NotionClient& operator=(const NotionClient&) = delete;

    // Auth
    [[nodiscard]] Result<User> me() const override;

    // Search
    [[nodiscard]] Result<Paginated<json>> search(
        const std::string& query,
        std::optional<std::string> filter_type = {},
        uint32_t page_size = 10,
        std::optional<std::string> cursor = {}) const override;

    // Pages
    [[nodiscard]] Result<Page> get_page(const std::string& id) const override;
    [[nodiscard]] Result<Page> create_page(const std::string& parent_id, const std::string& title, const json& children = nullptr) const override;
    [[nodiscard]] Result<Page> update_page(const std::string& id, const json& properties) const override;
    [[nodiscard]] Result<Page> archive_page(const std::string& id, bool archived = true) const override;

    // Databases
    [[nodiscard]] Result<json> get_database(const std::string& id) const override;
    [[nodiscard]] Result<json> create_database(const std::string& parent_id, const std::string& title, const json& properties) const override;
    [[nodiscard]] Result<json> update_database(const std::string& id, const json& updates) const override;
    [[nodiscard]] Result<Paginated<Page>> query_database(
        const std::string& id,
        const json& filter = nullptr,
        const json& sorts = nullptr,
        uint32_t page_size = 10,
        std::optional<std::string> cursor = {}) const override;
    [[nodiscard]] Result<std::vector<Page>> query_database_all(
        const std::string& id,
        const json& filter = nullptr,
        const json& sorts = nullptr) const override;
    [[nodiscard]] Result<Page> create_db_page(const std::string& db_id, const json& properties, const json& children = nullptr) const override;

    // Blocks
    [[nodiscard]] Result<json> get_block(const std::string& id) const override;
    [[nodiscard]] Result<Paginated<json>> get_block_children(
        const std::string& id,
        uint32_t page_size = 100,
        std::optional<std::string> cursor = {}) const override;
    [[nodiscard]] Result<std::vector<json>> get_all_children(const std::string& id) const override;
    [[nodiscard]] Result<json> append_blocks(const std::string& id, const json& children) const override;
    [[nodiscard]] Result<json> update_block(const std::string& id, const json& updates) const override;
    [[nodiscard]] Result<json> delete_block(const std::string& id) const override;

    // Comments
    [[nodiscard]] Result<Paginated<json>> get_comments(const std::string& id) const override;
    [[nodiscard]] Result<json> create_comment(const std::string& page_id, const std::string& text) const override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;

    [[nodiscard]] Result<json> get(const std::string& path) const;
    [[nodiscard]] Result<json> post(const std::string& path, const json& body) const;
    [[nodiscard]] Result<json> patch(const std::string& path, const json& body) const;
    [[nodiscard]] Result<std::string> resolve_data_source(const std::string& db_id) const;
};
