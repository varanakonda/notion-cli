#include <catch2/catch_test_macros.hpp>
#include "mock_client.hpp"
#include "fixtures.hpp"
#include "format.hpp"

using namespace fixtures;

// ── Stats ──

SCENARIO("stats breaks down database by property", "[stats][bdd]") {
    GIVEN("a database with pages in different statuses") {
        MockClient client;
        client.all_pages = {
            make_page_obj("1", "Task A", "Done"),
            make_page_obj("2", "Task B", "Done"),
            make_page_obj("3", "Task C", "In progress"),
            make_page_obj("4", "Task D", "Not started"),
            make_page_obj("5", "Task E", "Not started"),
        };

        WHEN("query_database_all is called") {
            auto pages = client.query_database_all(std::string("db-1"), nullptr, nullptr);

            THEN("returns all 5 pages") {
                REQUIRE(pages.has_value());
                REQUIRE(pages->size() == 5);
            }
        }
    }
}

// ── Validate ──

SCENARIO("validate detects empty fields", "[validate][bdd]") {
    GIVEN("pages with some empty properties") {
        MockClient client;
        client.all_pages = {
            make_page_obj("1", "Task A", "Done", "High"),
            make_page_obj("2", "", "In progress"), // empty title
            make_page_obj("3", "Task C"), // no priority
        };

        WHEN("all pages are retrieved") {
            auto pages = client.query_database_all(std::string("db-1"), nullptr, nullptr);

            THEN("returns 3 pages") {
                REQUIRE(pages->size() == 3);
            }

            THEN("one page has empty title") {
                int empty_titles = 0;
                for (const auto& p : *pages) {
                    auto title = fmt::extract_title_from_props(p.properties);
                    if (title.empty()) empty_titles++;
                }
                REQUIRE(empty_titles == 1);
            }
        }
    }
}

// ── Find ──

SCENARIO("find queries database with filters", "[find][bdd]") {
    GIVEN("a mock client with pages") {
        MockClient client;
        client.all_pages = {
            make_page_obj("1", "Urgent task", "Not started", "Urgent"),
            make_page_obj("2", "Normal task", "Done", "Medium"),
        };

        WHEN("query_database is called with filter") {
            json filter = {{"property", "Priority"}, {"select", {{"equals", "Urgent"}}}};
            auto res = client.query_database(std::string("db-1"), filter, json(nullptr), 10u, std::nullopt);

            THEN("the call is tracked") {
                REQUIRE(res.has_value());
                REQUIRE(client.calls.back().first == "query_database");
                REQUIRE(client.calls.back().second["filter"]["property"] == "Priority");
            }
        }
    }
}

// ── Page CRUD ──

SCENARIO("page operations track API calls", "[page][bdd]") {
    GIVEN("a mock client") {
        MockClient client;

        WHEN("create_page is called") {
            auto res = client.create_page(std::string("parent-1"), std::string("New Page"), nullptr);

            THEN("returns new page with id") {
                REQUIRE(res.has_value());
                REQUIRE(res->id == "new-page-1");
            }

            THEN("call is tracked") {
                REQUIRE(client.calls.back().first == "create_page");
                REQUIRE(client.calls.back().second["title"] == "New Page");
            }
        }

        WHEN("update_page is called with status change") {
            json props = {{"Status", {{"status", {{"name", "Done"}}}}}};
            auto res = client.update_page(std::string("page-1"), props);

            THEN("returns updated page") {
                REQUIRE(res.has_value());
                REQUIRE(res->id == "page-1");
            }

            THEN("properties are passed through") {
                REQUIRE(client.calls.back().second["properties"]["Status"]["status"]["name"] == "Done");
            }
        }

        WHEN("archive_page is called") {
            auto res = client.archive_page(std::string("page-1"), true);

            THEN("page is archived") {
                REQUIRE(res.has_value());
                REQUIRE(res->archived == true);
            }
        }
    }
}

// ── Export ──

SCENARIO("export gets page content for markdown conversion", "[export][bdd]") {
    GIVEN("a page with blocks") {
        MockClient client;
        client.page_results["page-1"] = make_page_obj("page-1", "Test Export", "Done", "High");
        client.all_children = {
            make_block("heading_2", "Introduction"),
            make_block("paragraph", "This is a test."),
            make_block("bulleted_list_item", "Item 1"),
            make_block("to_do", "Check this"),
        };

        WHEN("page and blocks are fetched") {
            auto page = client.get_page(std::string("page-1"));
            auto blocks = client.get_all_children(std::string("page-1"));

            THEN("page has title") {
                REQUIRE(page.has_value());
                auto title = fmt::extract_title_from_props(page->properties);
                REQUIRE(title == "Test Export");
            }

            THEN("blocks are returned") {
                REQUIRE(blocks.has_value());
                REQUIRE(blocks->size() == 4);
                REQUIRE((*blocks)[0]["type"] == "heading_2");
            }
        }
    }
}

// ── Batch ──

SCENARIO("batch tracks multiple operations", "[batch][bdd]") {
    GIVEN("a mock client") {
        MockClient client;
        client.page_results["p1"] = make_page_obj("p1", "Task 1");

        WHEN("multiple operations are executed") {
            client.get_page(std::string("p1"));
            client.update_page(std::string("p1"), {{"Status", {{"status", {{"name", "Done"}}}}}});
            client.archive_page(std::string("p2"), true);

            THEN("all calls are tracked in order") {
                REQUIRE(client.calls.size() == 3);
                REQUIRE(client.calls[0].first == "get_page");
                REQUIRE(client.calls[1].first == "update_page");
                REQUIRE(client.calls[2].first == "archive_page");
            }
        }
    }
}

// ── Inspect ──

SCENARIO("inspect returns database schema", "[inspect][bdd]") {
    GIVEN("a database with properties") {
        MockClient client;
        client.database_result = make_database("db-1", "My Tasks");

        WHEN("get_database is called") {
            auto res = client.get_database(std::string("db-1"));

            THEN("returns schema with properties") {
                REQUIRE(res.has_value());
                REQUIRE(res->contains("properties"));
                REQUIRE((*res)["properties"].contains("Status"));
                REQUIRE((*res)["properties"].contains("Priority"));
            }
        }
    }
}

// ── Tree ──

SCENARIO("tree traverses nested blocks", "[tree][bdd]") {
    GIVEN("blocks with child pages") {
        MockClient client;
        client.all_children = {
            make_block("child_page", "Engineering"),
            make_block("child_page", "Marketing"),
            make_block("child_database", "Tasks"),
        };

        WHEN("get_all_children is called") {
            auto res = client.get_all_children(std::string("root-1"));

            THEN("returns all child blocks") {
                REQUIRE(res.has_value());
                REQUIRE(res->size() == 3);
                REQUIRE((*res)[0].value("type", "") == "child_page");
                REQUIRE((*res)[2].value("type", "") == "child_database");
            }
        }
    }
}

// ── Comments ──

SCENARIO("comments can be listed and created", "[comments][bdd]") {
    GIVEN("a mock client") {
        MockClient client;
        client.comments_result = Paginated<json>{
            {json{{"rich_text", {{{"plain_text", "Nice work!"}}}}, {"created_by", {{"name", "Alice"}}}}},
            false, {}
        };

        WHEN("comments are listed") {
            auto res = client.get_comments(std::string("page-1"));

            THEN("returns comments") {
                REQUIRE(res.has_value());
                REQUIRE(res->results.size() == 1);
            }
        }

        WHEN("a comment is created") {
            auto res = client.create_comment(std::string("page-1"), std::string("Great!"));

            THEN("returns comment id") {
                REQUIRE(res.has_value());
                REQUIRE((*res)["id"] == "comment-1");
            }

            THEN("call is tracked") {
                REQUIRE(client.calls.back().second["text"] == "Great!");
            }
        }
    }
}

// ── Block Append ──

SCENARIO("block append creates children blocks", "[block][append][bdd]") {
    GIVEN("a mock client") {
        MockClient client;

        WHEN("append_blocks is called with paragraph and heading") {
            json children = json::array({
                {{"object", "block"}, {"type", "paragraph"}, {"paragraph", {{"rich_text", {{{"type", "text"}, {"text", {{"content", "Hello world"}}}}}}}}},
                {{"object", "block"}, {"type", "heading_2"}, {"heading_2", {{"rich_text", {{{"type", "text"}, {"text", {{"content", "Section"}}}}}}}}},
            });
            auto res = client.append_blocks(std::string("page-1"), children);

            THEN("returns results with appended blocks") {
                REQUIRE(res.has_value());
                REQUIRE((*res)["results"].size() == 2);
            }

            THEN("call is tracked with correct count") {
                REQUIRE(client.calls.back().first == "append_blocks");
                REQUIRE(client.calls.back().second["id"] == "page-1");
                REQUIRE(client.calls.back().second["count"] == 2);
            }
        }
    }
}
