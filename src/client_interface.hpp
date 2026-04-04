#pragma once
#include "types.hpp"
#include <cstdint>

class INotionClient {
public:
    virtual ~INotionClient() = default;

    // Auth
    [[nodiscard]] virtual Result<User> me() const = 0;

    // Search
    [[nodiscard]] virtual Result<Paginated<json>> search(
        const std::string& query, std::optional<std::string> filter_type = {},
        uint32_t page_size = 10, std::optional<std::string> cursor = {}) const = 0;

    // Pages
    [[nodiscard]] virtual Result<Page> get_page(const std::string& id) const = 0;
    [[nodiscard]] virtual Result<Page> create_page(const std::string& parent_id, const std::string& title, const json& children = nullptr) const = 0;
    [[nodiscard]] virtual Result<Page> update_page(const std::string& id, const json& properties) const = 0;
    [[nodiscard]] virtual Result<Page> archive_page(const std::string& id, bool archived = true) const = 0;

    // Databases
    [[nodiscard]] virtual Result<json> get_database(const std::string& id) const = 0;
    [[nodiscard]] virtual Result<json> create_database(const std::string& parent_id, const std::string& title, const json& properties) const = 0;
    [[nodiscard]] virtual Result<json> update_database(const std::string& id, const json& updates) const = 0;
    [[nodiscard]] virtual Result<Paginated<Page>> query_database(
        const std::string& id, const json& filter = nullptr, const json& sorts = nullptr,
        uint32_t page_size = 10, std::optional<std::string> cursor = {}) const = 0;
    [[nodiscard]] virtual Result<std::vector<Page>> query_database_all(
        const std::string& id, const json& filter = nullptr, const json& sorts = nullptr) const = 0;
    [[nodiscard]] virtual Result<Page> create_db_page(const std::string& db_id, const json& properties, const json& children = nullptr) const = 0;

    // Blocks
    [[nodiscard]] virtual Result<json> get_block(const std::string& id) const = 0;
    [[nodiscard]] virtual Result<Paginated<json>> get_block_children(
        const std::string& id, uint32_t page_size = 100, std::optional<std::string> cursor = {}) const = 0;
    [[nodiscard]] virtual Result<std::vector<json>> get_all_children(const std::string& id) const = 0;
    [[nodiscard]] virtual Result<json> append_blocks(const std::string& id, const json& children) const = 0;
    [[nodiscard]] virtual Result<json> update_block(const std::string& id, const json& updates) const = 0;
    [[nodiscard]] virtual Result<json> delete_block(const std::string& id) const = 0;

    // Comments
    [[nodiscard]] virtual Result<Paginated<json>> get_comments(const std::string& id) const = 0;
    [[nodiscard]] virtual Result<json> create_comment(const std::string& page_id, const std::string& text) const = 0;
};
