# fscan-standard-c — pure C port for linux/armv5 (no epoll)

.PHONY: all clean linux-armv5 linux-amd64 test-local deps upx-armv5

SRCS := \
	src/main.c \
	src/cli.c \
	src/targets.c \
	src/ports.c \
	src/main_ports.c \
	src/tcp_scan.c \
	src/icmp.c \
	src/output.c \
	src/scan.c \
	src/util.c

INC := -Iinclude
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -pthread -D_DEFAULT_SOURCE
LDFLAGS ?= -pthread

BIN := fscan-standard-c
DIST := dist
ARM_CC ?= arm-linux-gnueabi-gcc

all: $(BIN)

$(BIN): $(SRCS)
	$(CC) $(CFLAGS) $(INC) -DFSCAN_VERSION=\"$(shell cat VERSION 2>/dev/null || echo 0.1.0-mvp)\" \
		-o $@ $(SRCS) $(LDFLAGS)

linux-amd64: $(SRCS)
	mkdir -p $(DIST)
	$(CC) $(CFLAGS) $(INC) -DFSCAN_VERSION=\"$(shell cat VERSION 2>/dev/null || echo 0.1.0-mvp)\" \
		-o $(DIST)/$(BIN)_linux_amd64 $(SRCS) $(LDFLAGS)

linux-armv5: $(SRCS)
	mkdir -p $(DIST)
	$(ARM_CC) $(CFLAGS) $(INC) -DFSCAN_VERSION=\"$(shell cat VERSION 2>/dev/null || echo 0.1.0-mvp)\" \
		-static -o $(DIST)/$(BIN)_linux_armv5 $(SRCS) $(LDFLAGS) -pthread

upx-armv5:
	@if command -v upx >/dev/null 2>&1; then \
		upx -6 $(DIST)/$(BIN)_linux_armv5; \
	else \
		echo "upx not installed; skipping compression"; \
	fi

test-local: $(BIN)
	./$(BIN) -h 127.0.0.1 -p 1 -np -silent -time 1 -t 4 -o /tmp/fscan-c-test.txt

clean:
	rm -f $(BIN)
	rm -rf $(DIST)

deps:
	@echo "Host: gcc + pthread"
	@echo "Cross: gcc-arm-linux-gnueabi (apt install gcc-arm-linux-gnueabi)"