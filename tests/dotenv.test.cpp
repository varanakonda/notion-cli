#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_session.hpp>
#include "dotenv.hpp"
#include <fstream>
#include <filesystem>
#include <cstdlib>

namespace fs = std::filesystem;

SCENARIO("dotenv loads environment variables from .env file", "[dotenv][bdd]") {

    GIVEN("a .env file exists in the current directory") {
        auto temp = fs::temp_directory_path() / "notion-cli-test-dotenv";
        fs::create_directories(temp);
        auto env_file = temp / ".env";

        {
            std::ofstream f(env_file);
            f << "TEST_KEY_PLAIN=hello\n";
            f << "TEST_KEY_QUOTED=\"world\"\n";
            f << "TEST_KEY_SINGLE='single'\n";
            f << "# this is a comment\n";
            f << "TEST_KEY_SPACES = spaced \n";
            f << "\n";
            f << "TEST_KEY_EMPTY=\n";
        }

        auto old_cwd = fs::current_path();
        fs::current_path(temp);

        WHEN("dotenv::init() is called") {
            dotenv::init();

            THEN("plain values are loaded") {
                auto val = dotenv::get("TEST_KEY_PLAIN");
                REQUIRE(val.has_value());
                REQUIRE(*val == "hello");
            }

            THEN("double-quoted values have quotes stripped") {
                auto val = dotenv::get("TEST_KEY_QUOTED");
                REQUIRE(val.has_value());
                REQUIRE(*val == "world");
            }

            THEN("single-quoted values have quotes stripped") {
                auto val = dotenv::get("TEST_KEY_SINGLE");
                REQUIRE(val.has_value());
                REQUIRE(*val == "single");
            }

            THEN("values with spaces are trimmed") {
                auto val = dotenv::get("TEST_KEY_SPACES");
                REQUIRE(val.has_value());
                REQUIRE(*val == "spaced");
            }

            THEN("comments are ignored") {
                auto val = dotenv::get("# this is a comment");
                REQUIRE_FALSE(val.has_value());
            }
        }

        WHEN("an env var already exists in process env") {
#ifdef _WIN32
            _putenv_s("TEST_EXISTING", "from_env");
#else
            setenv("TEST_EXISTING", "from_env", 1);
#endif
            dotenv::init();

            THEN("process env takes precedence over .env file") {
                auto val = dotenv::get("TEST_EXISTING");
                REQUIRE(val.has_value());
                REQUIRE(*val == "from_env");
            }
        }

        WHEN("a key does not exist anywhere") {
            THEN("get returns nullopt") {
                auto val = dotenv::get("ABSOLUTELY_NONEXISTENT_KEY_12345");
                REQUIRE_FALSE(val.has_value());
            }
        }

        fs::current_path(old_cwd);
        std::error_code ec;
        fs::remove_all(temp, ec); // ignore errors on Windows
    }
}
