CC := cc
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -pthread -Iinclude
LDFLAGS := -pthread
BUILD_DIR := build
BIN_DIR := bin

SERVER_SRCS := \
	src/main.c \
	src/server.c \
	src/work_queue.c \
	src/logger.c \
	src/metrics.c

CLIENT_SRCS := src/load_client.c

SERVER_OBJS := $(SERVER_SRCS:src/%.c=$(BUILD_DIR)/%.o)
CLIENT_OBJS := $(CLIENT_SRCS:src/%.c=$(BUILD_DIR)/%.o)

.PHONY: all clean

all: $(BIN_DIR)/order_server $(BIN_DIR)/load_client

$(BIN_DIR)/order_server: $(SERVER_OBJS) | $(BIN_DIR)
	$(CC) $(SERVER_OBJS) -o $@ $(LDFLAGS)

$(BIN_DIR)/load_client: $(CLIENT_OBJS) | $(BIN_DIR)
	$(CC) $(CLIENT_OBJS) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)

