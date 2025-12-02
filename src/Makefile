CC       = gcc
CFLAGS   = -std=c11 -Wall -Wextra -Werror
LDFLAGS  = -lncurses

BG_DIR   = brick_game/tetris
GUI_DIR  = gui/cli
TEST_DIR = tests

BG_SRC   = $(BG_DIR)/tetris.c
BG_OBJ   = $(BG_SRC:.c=.o)
BG_LIB   = libtetris.a

GUI_SRC  = $(GUI_DIR)/main.c
GUI_OBJ  = $(GUI_SRC:.c=.o)

TEST_SRC = $(TEST_DIR)/test_tetris.c
TEST_OBJ = $(TEST_SRC:.c=.o)

TARGET   = tetris_cli
TEST_BIN = test_tetris

CLANG_FORMAT = clang-format
FORMAT_FILE  = ../materials/linters/.clang-format

VALGRIND = valgrind --leak-check=full --show-leak-kinds=all \
                    --track-origins=yes -s

.PHONY: all clean test gcov_report install uninstall dist dvi style valgrind

all: $(TARGET)

$(BG_LIB): $(BG_OBJ)
	ar rcs $@ $^

$(TARGET): $(BG_LIB) $(GUI_OBJ)
	$(CC) $(CFLAGS) -o $@ $(GUI_OBJ) $(BG_LIB) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(BG_OBJ) $(GUI_OBJ) $(TEST_OBJ) $(BG_LIB) $(TARGET) $(TEST_BIN)
	rm -rf coverage docs

# ----------------- ТЕСТЫ -----------------

test: $(BG_LIB) $(TEST_OBJ)
	$(CC) $(CFLAGS) -o $(TEST_BIN) $(TEST_OBJ) $(BG_LIB) \
	    -lcheck -lm -lpthread -lrt -lsubunit
	./$(TEST_BIN)

gcov_report: CFLAGS += --coverage
gcov_report: clean $(BG_LIB) $(TEST_OBJ)
	$(CC) $(CFLAGS) -o $(TEST_BIN) $(TEST_OBJ) $(BG_LIB) \
	    -lcheck -lm -lpthread -lrt -lsubunit --coverage
	./$(TEST_BIN)
	mkdir -p coverage
	lcov -t "tetris" -o coverage/coverage.info -c -d .
	genhtml -o coverage/report coverage/coverage.info
	@echo "Coverage report: coverage/report/index.html"

# ----------------- CLANG-FORMAT -----------------

style:
	@if [ -f $(FORMAT_FILE) ]; then \
		echo "Checking code style with clang-format..."; \
		$(CLANG_FORMAT) -style=file:$(FORMAT_FILE) -n \
			$(BG_SRC) $(GUI_SRC) $(TEST_SRC) $(BG_DIR)/tetris.h; \
		echo "Style check passed"; \
	else \
		echo "Error: .clang-format not found at $(FORMAT_FILE)"; \
		exit 1; \
	fi

# ----------------- VALGRIND -----------------

valgrind: CFLAGS += -g
valgrind: $(BG_LIB) $(TEST_OBJ)
	$(CC) $(CFLAGS) -o $(TEST_BIN) $(TEST_OBJ) $(BG_LIB) \
	    -lcheck -lm -lpthread -lrt -lsubunit
	$(VALGRIND) ./$(TEST_BIN)

# ----------------- УСТАНОВКА / ДИСТ / ДОКИ -----------------

install: $(TARGET)
	mkdir -p ../bin
	cp $(TARGET) ../bin/$(TARGET)
	@echo "Installed to ../bin/$(TARGET)"

uninstall:
	rm -f ../bin/$(TARGET)

dist:
	tar czf tetris_dist.tgz brick_game gui tests Makefile Doxyfile

dvi: Doxyfile
	doxygen Doxyfile
