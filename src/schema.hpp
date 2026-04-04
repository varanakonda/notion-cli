#pragma once
#include "client_interface.hpp"
#include <map>
#include <algorithm>

namespace schema {

// Fetch DB schema: property name -> type
inline std::map<std::string, std::string> get_property_types(const INotionClient& client, const std::string& db_id) {
    std::map<std::string, std::string> types;
    auto res = client.get_database(db_id);
    if (!res) return types;
    if (res->contains("properties")) {
        for (auto& [name, prop] : (*res)["properties"].items()) {
            types[name] = prop.value("type", "");
        }
    }
    return types;
}

// Find title property name
inline std::string find_title_property(const std::map<std::string, std::string>& types) {
    for (const auto& [name, type] : types) {
        if (type == "title") return name;
    }
    return "Name";
}

// Case-insensitive property name lookup
inline std::string resolve_property_name(const std::string& key, const std::map<std::string, std::string>& types) {
    if (types.contains(key)) return key;
    auto lower = key;
    std::ranges::transform(lower, lower.begin(), ::tolower);
    for (const auto& [name, _] : types) {
        auto name_lower = name;
        std::ranges::transform(name_lower, name_lower.begin(), ::tolower);
        if (name_lower == lower) return name;
    }
    auto capitalized = key;
    if (!capitalized.empty()) capitalized[0] = std::toupper(capitalized[0]);
    return capitalized;
}

// Build Notion filter JSON based on property type
inline json build_filter(const std::string& prop_name, const std::string& prop_type, const std::string& val) {
    if (prop_type == "status")
        return {{"property", prop_name}, {"status", {{"equals", val}}}};
    if (prop_type == "select")
        return {{"property", prop_name}, {"select", {{"equals", val}}}};
    if (prop_type == "multi_select")
        return {{"property", prop_name}, {"multi_select", {{"contains", val}}}};
    if (prop_type == "checkbox")
        return {{"property", prop_name}, {"checkbox", {{"equals", val == "true" || val == "yes"}}}};
    if (prop_type == "number")
        return {{"property", prop_name}, {"number", {{"equals", std::stod(val)}}}};
    if (prop_type == "title")
        return {{"property", prop_name}, {"title", {{"contains", val}}}};
    return {{"property", prop_name}, {"rich_text", {{"contains", val}}}};
}

} // namespace schema
