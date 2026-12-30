# Build configuration for Student Management System (C11 + GTK3)
CC       ?= cc
PKG_CONFIG ?= pkg-config
PREFIX   ?= /usr/local
BINDIR   ?= $(PREFIX)/bin

TARGET   := student_mgmt
BUILD_DIR := build

CFLAGS_COMMON := -std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 -Isrc
LDFLAGS_COMMON := -lm

GTK_CFLAGS := $(shell $(PKG_CONFIG) --cflags gtk+-3.0 2>/dev/null)
GTK_LIBS   := $(shell $(PKG_CONFIG) --libs gtk+-3.0 2>/dev/null)

CORE_SRCS := src/validation.c src/student.c src/storage.c
APP_SRCS  := $(CORE_SRCS) src/ui.c src/main.c
APP_OBJS  := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(APP_SRCS))

TEST_BINS := $(BUILD_DIR)/test_validation $(BUILD_DIR)/test_student $(BUILD_DIR)/test_storage

SANITIZE_FLAGS := -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer

.PHONY: all run test sanitize clean install uninstall check-deps

all: check-deps $(TARGET)

check-deps:
	@command -v $(PKG_CONFIG) >/dev/null 2>&1 || { \
		echo "Error: pkg-config not found. Install pkg-config and GTK3 development files."; \
		exit 1; \
	}
	@$(PKG_CONFIG) --exists gtk+-3.0 || { \
		echo "Error: GTK3 development package (gtk+-3.0) not found."; \
		echo "  macOS (Homebrew): brew install gtk+3 pkg-config"; \
		echo "  Ubuntu / Debian:  sudo apt install libgtk-3-dev pkg-config"; \
		echo "  Fedora:           sudo dnf install gtk3-devel pkgconf-pkg-config"; \
		exit 1; \
	}

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/validation.o: src/validation.c src/validation.h | $(BUILD_DIR)
	$(CC) $(CFLAGS_COMMON) -O2 -c $< -o $@

$(BUILD_DIR)/student.o: src/student.c src/student.h src/validation.h | $(BUILD_DIR)
	$(CC) $(CFLAGS_COMMON) -O2 -c $< -o $@

$(BUILD_DIR)/storage.o: src/storage.c src/storage.h src/student.h src/validation.h | $(BUILD_DIR)
	$(CC) $(CFLAGS_COMMON) -O2 -c $< -o $@

$(BUILD_DIR)/ui.o: src/ui.c src/ui.h src/student.h src/storage.h src/validation.h | $(BUILD_DIR)
	$(CC) $(CFLAGS_COMMON) -O2 $(GTK_CFLAGS) -c $< -o $@

$(BUILD_DIR)/main.o: src/main.c src/ui.h src/storage.h src/student.h src/validation.h | $(BUILD_DIR)
	$(CC) $(CFLAGS_COMMON) -O2 $(GTK_CFLAGS) -c $< -o $@

$(TARGET): $(APP_OBJS)
	$(CC) $(APP_OBJS) -o $@ $(GTK_LIBS) $(LDFLAGS_COMMON)

run: $(TARGET)
	./$(TARGET)

$(BUILD_DIR)/test_validation: tests/test_validation.c src/validation.c src/validation.h | $(BUILD_DIR)
	$(CC) $(CFLAGS_COMMON) -O2 tests/test_validation.c src/validation.c -o $@ $(LDFLAGS_COMMON)

$(BUILD_DIR)/test_student: tests/test_student.c src/student.c src/validation.c src/student.h src/validation.h | $(BUILD_DIR)
	$(CC) $(CFLAGS_COMMON) -O2 tests/test_student.c src/student.c src/validation.c -o $@ $(LDFLAGS_COMMON)

$(BUILD_DIR)/test_storage: tests/test_storage.c $(CORE_SRCS) src/storage.h src/student.h src/validation.h | $(BUILD_DIR)
	$(CC) $(CFLAGS_COMMON) -O2 tests/test_storage.c $(CORE_SRCS) -o $@ $(LDFLAGS_COMMON)

test: $(TEST_BINS)
	./$(BUILD_DIR)/test_validation
	./$(BUILD_DIR)/test_student
	./$(BUILD_DIR)/test_storage

sanitize: | $(BUILD_DIR)
	$(CC) $(CFLAGS_COMMON) $(SANITIZE_FLAGS) tests/test_validation.c src/validation.c -o $(BUILD_DIR)/test_validation_san $(LDFLAGS_COMMON)
	$(CC) $(CFLAGS_COMMON) $(SANITIZE_FLAGS) tests/test_student.c src/student.c src/validation.c -o $(BUILD_DIR)/test_student_san $(LDFLAGS_COMMON)
	$(CC) $(CFLAGS_COMMON) $(SANITIZE_FLAGS) tests/test_storage.c $(CORE_SRCS) -o $(BUILD_DIR)/test_storage_san $(LDFLAGS_COMMON)
	./$(BUILD_DIR)/test_validation_san
	./$(BUILD_DIR)/test_student_san
	./$(BUILD_DIR)/test_storage_san

install: $(TARGET)
	install -d $(DESTDIR)$(BINDIR)
	install -m 755 $(TARGET) $(DESTDIR)$(BINDIR)/$(TARGET)

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/$(TARGET)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)
