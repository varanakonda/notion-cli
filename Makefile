CXX ?= g++
CXXFLAGS = -O2 -Wall -Wextra -std=c++23 -DUSE_CURL_BACKEND

# Platform detection
UNAME := $(shell uname -s 2>/dev/null || echo Windows)

ifeq ($(UNAME),Darwin)
    # macOS: curl from system
    INCLUDES = $(shell pkg-config --cflags libcurl 2>/dev/null)
    LDFLAGS = $(shell pkg-config --libs libcurl 2>/dev/null || echo "-lcurl")
    TARGET = notion-cli
else ifeq ($(UNAME),Linux)
    # Linux: curl from system
    INCLUDES = $(shell pkg-config --cflags libcurl 2>/dev/null)
    LDFLAGS = $(shell pkg-config --libs libcurl 2>/dev/null || echo "-lcurl")
    TARGET = notion-cli
else
    # Windows/MinGW: use CURL_DIR env or default CTOOLS path
    CURL_DIR ?= C:/CTOOLS/curl64/curl-8.12.1_1-win64-mingw
    INCLUDES = -I$(CURL_DIR)/include
    LDFLAGS = -L$(CURL_DIR)/lib -lcurl.dll -lws2_32
    TARGET = notion-cli.exe
endif

# Fetch deps (nlohmann/json + CLI11) to deps/ dir
DEPS_DIR = deps
JSON_DIR = $(DEPS_DIR)/json/include
CLI11_DIR = $(DEPS_DIR)/cli11/include
INCLUDES += -I$(JSON_DIR) -I$(CLI11_DIR) -Isrc

SRC = src/main.cpp src/client.cpp src/format.cpp src/dotenv.cpp \
      src/commands/me.cpp src/commands/search.cpp src/commands/page.cpp \
      src/commands/db.cpp src/commands/block.cpp src/commands/tree.cpp \
      src/commands/comment.cpp src/commands/export_cmd.cpp src/commands/import_cmd.cpp \
      src/commands/batch.cpp src/commands/stats.cpp src/commands/validate.cpp \
      src/commands/find.cpp src/commands/inspect.cpp src/commands/bulk.cpp

OBJ = $(SRC:.cpp=.o)

$(TARGET): deps $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJ) $(LDFLAGS)
	@echo "Built: $(TARGET)"

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -o $@ $<

deps:
	@mkdir -p $(DEPS_DIR)
	@if [ ! -d "$(JSON_DIR)" ]; then \
		echo "Fetching nlohmann/json..."; \
		curl -sL https://github.com/nlohmann/json/releases/download/v3.11.3/include.zip -o /tmp/json.zip && \
		unzip -qo /tmp/json.zip -d $(DEPS_DIR)/json; \
	fi
	@if [ ! -d "$(CLI11_DIR)" ]; then \
		echo "Fetching CLI11..."; \
		curl -sL https://github.com/CLIUtils/CLI11/releases/download/v2.4.2/CLI11.hpp -o /tmp/CLI11.hpp && \
		mkdir -p $(CLI11_DIR)/CLI && \
		cp /tmp/CLI11.hpp $(CLI11_DIR)/CLI/CLI.hpp; \
	fi

clean:
	rm -f $(OBJ) $(TARGET)

distclean: clean
	rm -rf $(DEPS_DIR)

.PHONY: clean distclean deps
