# fscan-c — pure C fscan for linux/armv5 (poll only, no epoll)
#
# Phase A: fscan-lite-c (alive + TCP scan)
# Phase B: fscan-nolocal-c (planned)
# Phase C: fscan-standard-c (planned)

.PHONY: all clean deps test-local \
	linux-armv5-lite release-lite-armv5 verify-lite-armv5 upx-lite-armv5 \
	linux-armv5-nolocal linux-armv5-standard \
	release-armv5-all verify-static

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
VERSION := $(shell cat VERSION 2>/dev/null || echo 0.1.0-mvp)
CFLAGS_COMMON := -O2 -std=c11 -Wall -Wextra -D_DEFAULT_SOURCE $(INC) -DFSCAN_VERSION=\"$(VERSION)\"

ARM_CC ?= arm-linux-gnueabi-gcc
ARM_READELF ?= arm-linux-gnueabi-readelf

DIST := dist
RELEASE := $(DIST)/release

# Dev binary (host dynamic link OK)
BIN_DEV := fscan-lite-c
CFLAGS_DEV ?= $(CFLAGS_COMMON) -pthread
LDFLAGS_DEV ?= -pthread

# Release armv5: fully static, UPX-packed (mandatory for release targets)
ARM_LDFLAGS := -static -pthread

LITE_BIN := fscan-lite-c_linux_armv5
NOLOCAL_BIN := fscan-nolocal-c_linux_armv5
STANDARD_BIN := fscan-standard-c_linux_armv5

LITE_RELEASE := $(RELEASE)/$(LITE_BIN)
NOLOCAL_RELEASE := $(RELEASE)/$(NOLOCAL_BIN)
STANDARD_RELEASE := $(RELEASE)/$(STANDARD_BIN)

LITE_CFLAGS := $(CFLAGS_COMMON) -DFSCAN_FLAVOR_NAME=\"lite\" -pthread

all: $(BIN_DEV)

$(BIN_DEV): $(SRCS)
	$(CC) $(CFLAGS_DEV) -DFSCAN_FLAVOR_NAME=\"lite\" -o $@ $(SRCS) $(LDFLAGS_DEV)

$(LITE_RELEASE).unpacked: $(SRCS)
	@mkdir -p $(RELEASE)
	$(ARM_CC) $(LITE_CFLAGS) $(ARM_LDFLAGS) -o $@ $(SRCS)

linux-armv5-lite: $(LITE_RELEASE).unpacked

define verify_static
	@file "$(1)" | grep -q 'statically linked' || \
		(echo "FAIL: not statically linked: $(1)"; file "$(1)"; exit 1)
	@if $(ARM_READELF) -d "$(1)" 2>/dev/null | grep -q NEEDED; then \
		echo "FAIL: dynamic NEEDED entries on $(1):"; \
		$(ARM_READELF) -d "$(1)" | grep NEEDED; \
		exit 1; \
	fi
	@echo "OK static: $(1)"
endef

verify-lite-armv5: $(LITE_RELEASE).unpacked
	$(call verify_static,$(LITE_RELEASE).unpacked)

define upx_pack
	@if command -v upx >/dev/null 2>&1; then \
		cp "$(1)" "$(2)"; \
		upx -6 "$(2)" 2>/dev/null || upx --best "$(2)"; \
	else \
		echo "FAIL: upx required for release artifacts"; exit 1; \
	fi
endef

$(LITE_RELEASE): $(LITE_RELEASE).unpacked
	$(call upx_pack,$(LITE_RELEASE).unpacked,$(LITE_RELEASE))
	@rm -f $(LITE_RELEASE).unpacked

upx-lite-armv5: $(LITE_RELEASE)

release-lite-armv5: verify-lite-armv5 upx-lite-armv5
	@$(call verify_static,$(LITE_RELEASE))
	@echo "Release ready: $(LITE_RELEASE)"

# Phase B/C placeholders (not built in CI yet)
linux-armv5-nolocal:
	@echo "Phase B: fscan-nolocal-c — remote plugins subset; not implemented yet"
	@exit 1

linux-armv5-standard:
	@echo "Phase C: fscan-standard-c — full remote standard parity; not implemented yet"
	@exit 1

release-armv5-all: release-lite-armv5
	@echo "Built flavors: lite only (nolocal/standard pending Phases B/C)"

test-local: $(BIN_DEV)
	./$(BIN_DEV) -h 127.0.0.1 -p 1 -np -silent -time 1 -t 4 -o /tmp/fscan-c-test.txt

clean:
	rm -f $(BIN_DEV)
	rm -rf $(DIST)

deps:
	@echo "Host dev: gcc, pthread"
	@echo "Release: gcc-arm-linux-gnueabi, upx, arm-linux-gnueabi-readelf"
	@echo "  sudo apt install gcc-arm-linux-gnueabi upx-ucl binutils-arm-linux-gnueabi qemu-user-static"