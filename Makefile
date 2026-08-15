CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -O2 -Iinclude
COV_FLAGS = -std=c11 -Wall -Wextra -O0 -Iinclude --coverage

SRC = src/aes_cipher.c src/protocol_stack.c
DEMO_SRC = $(SRC) src/main.c
TEST_SRC = $(SRC) tests/test_runner.c

BUILD_DIR = build

.PHONY: all demo test coverage clean

all: demo

demo: $(BUILD_DIR)/iot_demo

test: $(BUILD_DIR)/iot_test
	./$(BUILD_DIR)/iot_test

$(BUILD_DIR)/iot_demo: $(DEMO_SRC) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(DEMO_SRC) -o $@

$(BUILD_DIR)/iot_test: $(TEST_SRC) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(TEST_SRC) -o $@

coverage:
	$(CC) $(COV_FLAGS) $(TEST_SRC) -o iot_test_cov
	./iot_test_cov
	gcov iot_test_cov-aes_cipher.gcda iot_test_cov-protocol_stack.gcda

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR) *.gcov
