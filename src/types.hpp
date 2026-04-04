#pragma once
#include <string>
#include <vector>
#include <optional>
#include <expected>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

template<typename T>
using Result = std::expected<T, std::string>;

struct Page {
    std::string id;
    std::string url;
    json properties;
    bool archived = false;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Page, id, url, properties, archived)

struct User {
    std::string id;
    std::string name;
    std::string type;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(User, id, name, type)

template<typename T>
struct Paginated {
    std::vector<T> results;
    bool has_more = false;
    std::optional<std::string> next_cursor;
};

// Specialization for json results
inline void from_json(const json& j, Paginated<json>& p) {
    p.results = j.value("results", json::array()).get<std::vector<json>>();
    p.has_more = j.value("has_more", false);
    if (j.contains("next_cursor") && !j["next_cursor"].is_null())
        p.next_cursor = j["next_cursor"].get<std::string>();
}

inline void from_json(const json& j, Paginated<Page>& p) {
    for (const auto& item : j.value("results", json::array()))
        p.results.push_back(item.get<Page>());
    p.has_more = j.value("has_more", false);
    if (j.contains("next_cursor") && !j["next_cursor"].is_null())
        p.next_cursor = j["next_cursor"].get<std::string>();
}
