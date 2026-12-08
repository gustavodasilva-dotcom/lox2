CC ?= cc
CLANG_FORMAT ?= clang-format

TARGET := lox2
SRC_DIR := src
BUILD_DIR := build

SOURCES := $(shell find $(SRC_DIR) -type f -name '*.c' | sort)
HEADERS := $(shell find $(SRC_DIR) -type f -name '*.h' | sort)
INCLUDE_DIRS := $(shell find $(SRC_DIR) -type d | sort)
CPPFLAGS := $(addprefix -I,$(INCLUDE_DIRS))

C_STANDARD := -std=c17
WARNINGS := -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror=incompatible-pointer-types

CONFIG ?= debug
ifeq ($(CONFIG),release)
  CFLAGS ?= -O2 -DNDEBUG
else ifeq ($(CONFIG),debug)
  CFLAGS ?= -O0 -g3
else
  $(error CONFIG must be either "debug" or "release")
endif

OBJECTS := $(SOURCES:$(SRC_DIR)/%.c=$(BUILD_DIR)/$(CONFIG)/%.o)
DEPENDS := $(OBJECTS:.o=.d)
BINARY := $(BUILD_DIR)/$(CONFIG)/$(TARGET)

.PHONY: all debug release clean format format-check

all: $(BINARY)

debug:
	$(MAKE) CONFIG=debug all

release:
	$(MAKE) CONFIG=release all

$(BINARY): $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD_DIR)/$(CONFIG)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(C_STANDARD) $(WARNINGS) $(CFLAGS) -MMD -MP -c $< -o $@

format:
	$(CLANG_FORMAT) -i $(SOURCES) $(HEADERS)

format-check:
	$(CLANG_FORMAT) --dry-run --Werror $(SOURCES) $(HEADERS)

clean:
	rm -rf $(BUILD_DIR)

-include $(DEPENDS)
