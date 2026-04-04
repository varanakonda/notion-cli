#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_session.hpp>
#include "client.hpp"
#include "dotenv.hpp"
#include "schema.hpp"
#include <cstdlib>

// Integration tests — run only when NOTION_INTERNAL_INTEGRATION_SECRET is set
// These hit the real Notion API and verify end-to-end functionality.
//
// To run locally:   NOTION_INTERNAL_INTEGRATION_SECRET=ntn_... ./notion-cli-integration
// In CI:            set as GitHub Secret, injected via env

static bool has_token() {
    dotenv::init();
    return dotenv::get("NOTION_INTERNAL_INTEGRATION_SECRET").has_value();
}

// Skip all tests if no token
#define REQUIRE_TOKEN() if (!has_token()) { SKIP("No NOTION_INTERNAL_INTEGRATION_SECRET — skipping integration test"); return; }

SCENARIO("me returns bot user info", "[integration][api]") {
    REQUIRE_TOKEN();

    GIVEN("a real Notion client") {
        auto token = *dotenv::get("NOTION_INTERNAL_INTEGRATION_SECRET");
        NotionClient client(std::move(token));

        WHEN("calling me()") {
            auto res = client.me();

            THEN("returns a valid user") {
                REQUIRE(res.has_value());
                REQUIRE(!res->id.empty());
                REQUIRE(!res->name.empty());
            }
        }
    }
}

SCENARIO("search returns results", "[integration][api]") {
    REQUIRE_TOKEN();

    GIVEN("a real Notion client") {
        auto token = *dotenv::get("NOTION_INTERNAL_INTEGRATION_SECRET");
        NotionClient client(std::move(token));

        WHEN("searching for any content") {
            auto res = client.search("test", {}, 1);

            THEN("returns a paginated result") {
                REQUIRE(res.has_value());
                // May or may not have results, but should not error
            }
        }
    }
}

SCENARIO("database operations work end-to-end", "[integration][api][database]") {
    REQUIRE_TOKEN();

    // Use NOTION_TEST_DB env or skip
    auto db_env = std::getenv("NOTION_TEST_DB");
    if (!db_env) { SKIP("No NOTION_TEST_DB — skipping database tests"); return; }
    std::string db_id = db_env;

    GIVEN("a real Notion client and database") {
        auto token = *dotenv::get("NOTION_INTERNAL_INTEGRATION_SECRET");
        NotionClient client(std::move(token));

        WHEN("getting database schema via data_sources API") {
            auto res = client.get_database(db_id);

            THEN("returns properties") {
                REQUIRE(res.has_value());
                REQUIRE(res->contains("properties"));
                REQUIRE(res->at("properties").size() > 0);
            }
        }

        WHEN("querying database") {
            auto res = client.query_database(db_id, nullptr, nullptr, 2);

            THEN("returns paginated pages") {
                REQUIRE(res.has_value());
                REQUIRE(res->results.size() <= 2);
            }
        }

        WHEN("resolving schema property types") {
            auto types = schema::get_property_types(client, db_id);

            THEN("finds at least one property") {
                REQUIRE(!types.empty());
            }

            THEN("has a title property") {
                auto title = schema::find_title_property(types);
                REQUIRE(!title.empty());
            }
        }
    }
}

SCENARIO("page CRUD lifecycle", "[integration][api][page]") {
    REQUIRE_TOKEN();

    auto parent_env = std::getenv("NOTION_TEST_PARENT");
    if (!parent_env) { SKIP("No NOTION_TEST_PARENT — skipping page CRUD tests"); return; }
    std::string parent_id = parent_env;

    GIVEN("a real Notion client") {
        auto token = *dotenv::get("NOTION_INTERNAL_INTEGRATION_SECRET");
        NotionClient client(std::move(token));

        WHEN("creating, updating, and archiving a page") {
            auto res = client.create_page(parent_id, "INTEGRATION TEST DELETE ME");

            THEN("full lifecycle succeeds") {
                REQUIRE(res.has_value());
                REQUIRE(!res->id.empty());

                auto upd = client.update_page(res->id,
                    {{"title", {{"title", {{{"text", {{"content", "UPDATED TEST"}}}}}}}}});
                REQUIRE(upd.has_value());

                auto arch = client.archive_page(res->id);
                REQUIRE(arch.has_value());
            }
        }
    }
}
