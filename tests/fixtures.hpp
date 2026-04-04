#pragma once
#include "types.hpp"

namespace fixtures {

inline json make_page(const std::string& id, const std::string& title,
                      const std::string& status = "Not started",
                      const std::string& priority = "") {
    json props = {
        {"Task", {{"type", "title"}, {"title", {{{"plain_text", title}}}}}},
        {"Status", {{"type", "status"}, {"status", {{"name", status}}}}},
    };
    if (!priority.empty()) {
        props["Priority"] = {{"type", "select"}, {"select", {{"name", priority}}}};
    }
    return {{"id", id}, {"url", "https://notion.so/" + id}, {"properties", props}, {"archived", false}};
}

inline Page make_page_obj(const std::string& id, const std::string& title,
                          const std::string& status = "Not started",
                          const std::string& priority = "") {
    auto j = make_page(id, title, status, priority);
    return j.get<Page>();
}

inline json make_user(const std::string& name = "Test Bot", const std::string& type = "bot") {
    return {{"id", "user-123"}, {"name", name}, {"type", type}};
}

inline json make_database(const std::string& id = "db-123", const std::string& title = "Tasks") {
    return {
        {"id", id},
        {"title", {{{"plain_text", title}}}},
        {"properties", {
            {"Task", {{"type", "title"}}},
            {"Status", {{"type", "status"}, {"status", {
                {"options", {{{"name", "Not started"}}, {{"name", "In progress"}}, {{"name", "Done"}}}},
                {"groups", {
                    {"to_do", {{{"name", "Not started"}}}},
                    {"in_progress", {{{"name", "In progress"}}}},
                    {"complete", {{{"name", "Done"}}}}
                }}
            }}}},
            {"Priority", {{"type", "select"}, {"select", {
                {"options", {{{"name", "Urgent"}}, {{"name", "High"}}, {{"name", "Medium"}}, {{"name", "Low"}}}}
            }}}},
        }}
    };
}

inline json make_block(const std::string& type, const std::string& text = "") {
    json block = {{"id", "block-1"}, {"type", type}, {"has_children", false}};
    if (type == "paragraph" || type == "heading_1" || type == "heading_2" || type == "heading_3" ||
        type == "bulleted_list_item" || type == "callout" || type == "quote") {
        block[type] = {{"rich_text", {{{"plain_text", text}}}}};
    } else if (type == "to_do") {
        block["to_do"] = {{"rich_text", {{{"plain_text", text}}}}, {"checked", false}};
    } else if (type == "child_page") {
        block["child_page"] = {{"title", text}};
    } else if (type == "child_database") {
        block["child_database"] = {{"title", text}};
    } else if (type == "divider") {
        block["divider"] = json::object();
    }
    return block;
}

inline json make_paginated(const std::vector<json>& items, bool has_more = false) {
    return {{"results", items}, {"has_more", has_more}, {"next_cursor", nullptr}};
}

} // namespace fixtures
