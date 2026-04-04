#include <catch2/catch_test_macros.hpp>
#include "format.hpp"
#include "types.hpp"

SCENARIO("sanitize_utf8 handles valid and invalid byte sequences", "[format][utf8][bdd]") {

    GIVEN("valid ASCII text") {
        WHEN("sanitized") {
            auto result = fmt::sanitize_utf8("Hello, world!");
            THEN("passes through unchanged") {
                REQUIRE(result == "Hello, world!");
            }
        }
    }

    GIVEN("valid multibyte UTF-8 (e.g. em-dash U+2014)") {
        std::string input = "\xE2\x80\x94"; // —
        WHEN("sanitized") {
            auto result = fmt::sanitize_utf8(input);
            THEN("passes through unchanged") {
                REQUIRE(result == input);
            }
        }
    }

    GIVEN("valid 4-byte UTF-8 (e.g. emoji U+1F527)") {
        std::string input = "\xF0\x9F\x94\xA7"; // wrench emoji
        WHEN("sanitized") {
            auto result = fmt::sanitize_utf8(input);
            THEN("passes through unchanged") {
                REQUIRE(result == input);
            }
        }
    }

    GIVEN("isolated invalid byte 0x80") {
        std::string input = "a\x80" "b";
        WHEN("sanitized") {
            auto result = fmt::sanitize_utf8(input);
            THEN("replaces with U+FFFD and preserves surrounding text") {
                REQUIRE(result.size() == 5); // 'a' + 3-byte FFFD + 'b'
                REQUIRE(result[0] == 'a');
                REQUIRE(result.back() == 'b');
            }
        }
    }

    GIVEN("truncated multibyte sequence") {
        std::string input = "x\xE2\x80"; // missing third byte of 3-byte seq
        WHEN("sanitized") {
            auto result = fmt::sanitize_utf8(input);
            THEN("replaces invalid bytes") {
                REQUIRE(result.find('x') == 0);
                REQUIRE(result.size() > 1);
            }
        }
    }

    GIVEN("empty string") {
        WHEN("sanitized") {
            auto result = fmt::sanitize_utf8("");
            THEN("returns empty") {
                REQUIRE(result.empty());
            }
        }
    }
}

SCENARIO("rich_text_join extracts plain text from Notion rich_text arrays", "[format][bdd]") {

    GIVEN("a rich_text array with multiple segments") {
        json rt = json::array({
            {{"plain_text", "Hello "}},
            {{"plain_text", "World"}}
        });

        WHEN("rich_text_join is called") {
            auto result = fmt::rich_text_join(rt);

            THEN("all segments are concatenated") {
                REQUIRE(result == "Hello World");
            }
        }
    }

    GIVEN("an empty rich_text array") {
        json rt = json::array();

        WHEN("rich_text_join is called") {
            auto result = fmt::rich_text_join(rt);

            THEN("returns empty string") {
                REQUIRE(result.empty());
            }
        }
    }

    GIVEN("a non-array value") {
        json rt = "not an array";

        WHEN("rich_text_join is called") {
            auto result = fmt::rich_text_join(rt);

            THEN("returns empty string") {
                REQUIRE(result.empty());
            }
        }
    }
}

SCENARIO("extract_title_from_props finds title property", "[format][bdd]") {

    GIVEN("properties with a title field") {
        json props = {
            {"Name", {
                {"type", "title"},
                {"title", json::array({{{"plain_text", "My Page"}}})},
            }},
            {"Status", {
                {"type", "select"},
                {"select", {{"name", "Done"}}},
            }}
        };

        WHEN("extract_title_from_props is called") {
            auto result = fmt::extract_title_from_props(props);

            THEN("returns the title text") {
                REQUIRE(result == "My Page");
            }
        }
    }

    GIVEN("properties without a title field") {
        json props = {
            {"Status", {{"type", "select"}, {"select", {{"name", "Done"}}}}}
        };

        WHEN("extract_title_from_props is called") {
            auto result = fmt::extract_title_from_props(props);

            THEN("returns empty string") {
                REQUIRE(result.empty());
            }
        }
    }
}

SCENARIO("text_to_blocks converts markdown to Notion blocks", "[format][bdd]") {

    GIVEN("a markdown string with headings") {
        std::string md = "# Heading 1\n## Heading 2\n### Heading 3\n";

        WHEN("text_to_blocks is called") {
            auto blocks = fmt::text_to_blocks(md);

            THEN("produces heading blocks") {
                REQUIRE(blocks.size() == 3);
                REQUIRE(blocks[0]["type"] == "heading_1");
                REQUIRE(blocks[1]["type"] == "heading_2");
                REQUIRE(blocks[2]["type"] == "heading_3");
            }
        }
    }

    GIVEN("a markdown string with list items") {
        std::string md = "- item 1\n- [ ] todo unchecked\n- [x] todo checked\n";

        WHEN("text_to_blocks is called") {
            auto blocks = fmt::text_to_blocks(md);

            THEN("produces list and todo blocks") {
                REQUIRE(blocks.size() == 3);
                REQUIRE(blocks[0]["type"] == "bulleted_list_item");
                REQUIRE(blocks[1]["type"] == "to_do");
                REQUIRE(blocks[1]["to_do"]["checked"] == false);
                REQUIRE(blocks[2]["type"] == "to_do");
                REQUIRE(blocks[2]["to_do"]["checked"] == true);
            }
        }
    }

    GIVEN("a markdown string with a code block") {
        std::string md = "```cpp\nint x = 42;\n```\n";

        WHEN("text_to_blocks is called") {
            auto blocks = fmt::text_to_blocks(md);

            THEN("produces a code block with language") {
                REQUIRE(blocks.size() == 1);
                REQUIRE(blocks[0]["type"] == "code");
                REQUIRE(blocks[0]["code"]["language"] == "cpp");
            }
        }
    }

    GIVEN("a markdown string with quotes and dividers") {
        std::string md = "> a quote\n---\n";

        WHEN("text_to_blocks is called") {
            auto blocks = fmt::text_to_blocks(md);

            THEN("produces quote and divider blocks") {
                REQUIRE(blocks.size() == 2);
                REQUIRE(blocks[0]["type"] == "quote");
                REQUIRE(blocks[1]["type"] == "divider");
            }
        }
    }

    GIVEN("text with valid UTF-8 (ASCII + multibyte)") {
        std::string md = "Hello world\n";

        WHEN("text_to_blocks is called") {
            auto blocks = fmt::text_to_blocks(md);

            THEN("produces valid blocks without crashing") {
                REQUIRE(blocks.size() == 1);
                REQUIRE(blocks[0]["type"] == "paragraph");
            }
        }
    }

    GIVEN("text with invalid UTF-8 bytes") {
        std::string md = "bad byte \x80\xFE here\n";

        WHEN("text_to_blocks is called") {
            auto blocks = fmt::text_to_blocks(md);

            THEN("does not crash and produces a block") {
                REQUIRE(blocks.size() == 1);
                REQUIRE(blocks[0]["type"] == "paragraph");
            }
        }
    }

    GIVEN("markdown exceeding 100 blocks") {
        std::string md;
        for (int i = 0; i < 120; i++) md += "line " + std::to_string(i) + "\n";

        WHEN("text_to_blocks is called") {
            auto blocks = fmt::text_to_blocks(md);

            THEN("is capped at 100 blocks") {
                REQUIRE(blocks.size() == 100);
            }
        }
    }
}
