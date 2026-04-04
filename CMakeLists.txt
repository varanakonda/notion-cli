cmake_minimum_required(VERSION 3.20)
project(notion-cli CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(nlohmann_json REQUIRED)
find_package(CLI11 REQUIRED)

# CURL: Conan provides it; CURL_DIR env overrides for local prebuilt (MinGW)
if(DEFINED ENV{CURL_DIR})
    set(CURL_DIR $ENV{CURL_DIR})
    set(CURL_INCLUDE_DIR "${CURL_DIR}/include")
    set(CURL_LIBRARY "${CURL_DIR}/lib/libcurl.dll.a")
endif()
find_package(CURL REQUIRED)

add_executable(notion-cli
    src/main.cpp
    src/client.cpp
    src/format.cpp
    src/dotenv.cpp
    src/commands/me.cpp
    src/commands/search.cpp
    src/commands/page.cpp
    src/commands/db.cpp
    src/commands/block.cpp
    src/commands/tree.cpp
    src/commands/comment.cpp
    src/commands/export_cmd.cpp
    src/commands/import_cmd.cpp
    src/commands/batch.cpp
    src/commands/stats.cpp
    src/commands/validate.cpp
    src/commands/find.cpp
    src/commands/inspect.cpp
    src/commands/bulk.cpp
)

target_include_directories(notion-cli PRIVATE src)
target_link_libraries(notion-cli PRIVATE nlohmann_json::nlohmann_json CLI11::CLI11 CURL::libcurl)
target_compile_definitions(notion-cli PRIVATE USE_CURL_BACKEND)

if(WIN32)
    target_link_libraries(notion-cli PRIVATE ws2_32)
endif()

# ── Tests ──
find_package(Catch2 3 REQUIRED)

add_executable(notion-cli-tests
    tests/main.test.cpp
    tests/dotenv.test.cpp
    tests/format.test.cpp
    tests/types.test.cpp
    tests/commands.test.cpp
    src/format.cpp
    src/dotenv.cpp
)

target_include_directories(notion-cli-tests PRIVATE src)
target_link_libraries(notion-cli-tests PRIVATE Catch2::Catch2 nlohmann_json::nlohmann_json)
target_compile_definitions(notion-cli-tests PRIVATE USE_CURL_BACKEND)

include(CTest)
include(Catch)
catch_discover_tests(notion-cli-tests)

# ── Integration Tests (requires NOTION_INTERNAL_INTEGRATION_SECRET) ──
add_executable(notion-cli-integration
    tests/integration.test.cpp
    src/client.cpp
    src/format.cpp
    src/dotenv.cpp
)

target_include_directories(notion-cli-integration PRIVATE src)
target_link_libraries(notion-cli-integration PRIVATE
    Catch2::Catch2WithMain nlohmann_json::nlohmann_json CURL::libcurl)
target_compile_definitions(notion-cli-integration PRIVATE USE_CURL_BACKEND)

if(WIN32)
    target_link_libraries(notion-cli-integration PRIVATE ws2_32)
endif()
