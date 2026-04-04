#include <catch2/catch_test_macros.hpp>
#include "types.hpp"

SCENARIO("Page serialization/deserialization with nlohmann/json", "[types][bdd]") {

    GIVEN("a JSON object representing a Notion page") {
        json j = {
            {"id", "abc-123"},
            {"url", "https://notion.so/abc-123"},
            {"properties", {{"Title", {{"type", "title"}}}}},
            {"archived", false}
        };

        WHEN("deserialized to Page struct") {
            auto page = j.get<Page>();

            THEN("all fields are populated") {
                REQUIRE(page.id == "abc-123");
                REQUIRE(page.url == "https://notion.so/abc-123");
                REQUIRE(page.archived == false);
                REQUIRE(page.properties.contains("Title"));
            }
        }

        WHEN("serialized back to JSON") {
            auto page = j.get<Page>();
            json out = page;

            THEN("round-trip preserves data") {
                REQUIRE(out["id"] == "abc-123");
                REQUIRE(out["url"] == "https://notion.so/abc-123");
                REQUIRE(out["archived"] == false);
            }
        }
    }

    GIVEN("a JSON object with missing optional fields") {
        json j = {
            {"id", "def-456"},
            {"url", "https://notion.so/def-456"}
        };

        WHEN("deserialized to Page struct") {
            auto page = j.get<Page>();

            THEN("defaults are applied") {
                REQUIRE(page.id == "def-456");
                REQUIRE(page.archived == false);
                // nlohmann default-constructed json is null, not object
                REQUIRE((page.properties.is_object() || page.properties.is_null()));
            }
        }
    }
}

SCENARIO("User serialization/deserialization", "[types][bdd]") {

    GIVEN("a JSON object representing a Notion user") {
        json j = {
            {"id", "user-1"},
            {"name", "Claude"},
            {"type", "bot"}
        };

        WHEN("deserialized to User struct") {
            auto user = j.get<User>();

            THEN("all fields match") {
                REQUIRE(user.id == "user-1");
                REQUIRE(user.name == "Claude");
                REQUIRE(user.type == "bot");
            }
        }
    }
}

SCENARIO("Paginated<json> deserialization", "[types][bdd]") {

    GIVEN("a paginated API response with results") {
        json j = {
            {"results", json::array({{{"id", "page-1"}}, {{"id", "page-2"}}})},
            {"has_more", true},
            {"next_cursor", "cursor-abc"}
        };

        WHEN("deserialized to Paginated<json>") {
            auto p = j.get<Paginated<json>>();

            THEN("results are populated") {
                REQUIRE(p.results.size() == 2);
                REQUIRE(p.has_more == true);
                REQUIRE(p.next_cursor.has_value());
                REQUIRE(*p.next_cursor == "cursor-abc");
            }
        }
    }

    GIVEN("a paginated response with no more pages") {
        json j = {
            {"results", json::array()},
            {"has_more", false},
            {"next_cursor", nullptr}
        };

        WHEN("deserialized") {
            auto p = j.get<Paginated<json>>();

            THEN("has_more is false and cursor is empty") {
                REQUIRE(p.results.empty());
                REQUIRE(p.has_more == false);
                REQUIRE_FALSE(p.next_cursor.has_value());
            }
        }
    }
}

SCENARIO("Result<T> (std::expected) error handling", "[types][bdd]") {

    GIVEN("a successful Result") {
        Result<int> r = 42;

        THEN("has value") {
            REQUIRE(r.has_value());
            REQUIRE(*r == 42);
        }
    }

    GIVEN("a failed Result") {
        Result<int> r = std::unexpected("something went wrong");

        THEN("has error") {
            REQUIRE_FALSE(r.has_value());
            REQUIRE(r.error() == "something went wrong");
        }
    }
}
