# Contributing

Thanks for considering contributing to notion-cli!

## Development Setup

1. Install GCC 14+ with C++23 support
2. Install [Conan 2](https://conan.io/): `pip install conan`
3. Install [CMake](https://cmake.org/) 3.20+
4. Clone and build:

```bash
git clone https://github.com/varanakonda/notion-cli.git
cd notion-cli
conan install . --output-folder=build --build=missing
cmake --preset conan-release
cmake --build --preset conan-release
```

## Running Tests

```bash
./build/build/Release/notion-cli-tests
# or with verbose output:
./build/build/Release/notion-cli-tests --reporter compact
```

Tests use [Catch2](https://github.com/catchorg/Catch2) with BDD-style SCENARIO/GIVEN/WHEN/THEN macros.

## Adding a New Command

1. Create `src/commands/mycommand.cpp`
2. Add `void register_mycommand(CLI::App& app, const NotionClient& client);` to `src/commands/commands.hpp`
3. Register in `src/main.cpp`: `cmd::register_mycommand(app, client);`
4. Add source to `CMakeLists.txt` and `Makefile`
5. Write BDD tests in `tests/mycommand.test.cpp`
6. Build and verify all tests pass

## Code Style

- C++23 standard (`-std=c++23`)
- `std::expected<T, std::string>` for error handling — no exceptions for expected errors
- `std::format` for string formatting
- `const` by default, `[[nodiscard]]` on return values
- RAII — `std::unique_ptr`, no manual new/delete
- nlohmann/json `NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT` for serde
- CLI11 subcommands with lambda callbacks

## Pull Request Process

1. Fork the repo
2. Create a feature branch: `git checkout -b feat/my-feature`
3. Write failing test first (TDD)
4. Implement until tests pass
5. Ensure all existing tests still pass
6. Submit PR with description of what and why

## Reporting Issues

Use GitHub Issues. Include:
- Command that failed
- Expected vs actual output
- OS and compiler version
- Notion API version if relevant
