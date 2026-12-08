# fscan-c — three flavors for linux/armv5 (static + UPX mandatory on release)

.PHONY: all clean deps test-local release-armv5-all checksums-armv5 sizes-armv5

MAX_UPX_BYTES := 10485760

CORE_SRCS := \
	src/main.c \
	src/cli.c \
	src/targets.c \
	src/ports.c \
	src/main_ports.c \
	src/tcp_scan.c \
	src/icmp.c \
	src/output.c \
	src/scan.c \
	src/util.c \
	src/net_io.c

INC := -Iinclude
VERSION := $(shell cat VERSION 2>/dev/null || echo 0.1.0-mvp)
CFLAGS_COMMON := -O2 -std=c11 -Wall -Wextra -D_DEFAULT_SOURCE $(INC) -DFSCAN_VERSION=\"$(VERSION)\"
ARM_CC ?= arm-linux-gnueabi-gcc
ARM_READELF ?= arm-linux-gnueabi-readelf
ARM_LDFLAGS := -static -pthread
DIST := dist
RELEASE := $(DIST)/release

LITE_BIN := fscan-lite-c_linux_armv5
NOLOCAL_BIN := fscan-nolocal-c_linux_armv5
STANDARD_BIN := fscan-standard-c_linux_armv5

define verify_static
	@file "$(1)" | grep -q 'statically linked' || \
		(echo "FAIL: not statically linked: $(1)"; file "$(1)"; exit 1)
	@if $(ARM_READELF) -d "$(1)" 2>/dev/null | grep -q NEEDED; then \
		echo "FAIL: dynamic NEEDED on $(1)"; $(ARM_READELF) -d "$(1)" | grep NEEDED; exit 1; \
	fi
	@echo "OK static: $(1)"
endef

define check_upx_size
	@sz=$$(stat -c%s "$(1)"); \
	echo "SIZE $(1) $$sz bytes UPX"; \
	if [ "$$sz" -gt $(MAX_UPX_BYTES) ]; then \
		echo "FAIL: $$sz > $(MAX_UPX_BYTES) (10 MiB cap)"; exit 1; \
	fi
endef

define upx_pack
	@cp "$(1)" "$(2)"
	@upx -6 "$(2)" 2>/dev/null || upx --best "$(2)"
endef

# --- flavor rules ---
define flavor_release
$(RELEASE)/$(1): $(RELEASE)/$(1).unpacked
	$$(call upx_pack,$$<,$$@)
	@rm -f $$<
	$$(call verify_static,$$@)
	$$(call check_upx_size,$$@)
	@echo "Release ready: $$@"

$(RELEASE)/$(1).unpacked:
	@mkdir -p $(RELEASE)
	$(ARM_CC) $(CFLAGS_COMMON) -DFSCAN_FLAVOR_NAME=\"$(2)\" $(3) $(ARM_LDFLAGS) -o $$@ $(4)
	$$(call verify_static,$$@)
endef

LITE_SRCS := $(CORE_SRCS) src/plugins_lite.c
NOLOCAL_SRCS := $(CORE_SRCS) src/probes.c src/plugins_remote.c
STANDARD_SRCS := $(CORE_SRCS) src/probes.c src/plugins_remote.c

$(eval $(call flavor_release,$(LITE_BIN),lite,-DFSCAN_PLUGINS_BUILD=0 -pthread,$(LITE_SRCS)))
$(eval $(call flavor_release,$(NOLOCAL_BIN),nolocal,-DFSCAN_PLUGINS_BUILD=1 -DFSCAN_PLUGIN_MAX_TIER=1 -pthread,$(NOLOCAL_SRCS)))
$(eval $(call flavor_release,$(STANDARD_BIN),standard,-DFSCAN_PLUGINS_BUILD=1 -DFSCAN_PLUGIN_MAX_TIER=2 -pthread,$(STANDARD_SRCS)))

release-lite-armv5: $(RELEASE)/$(LITE_BIN)
release-nolocal-armv5: $(RELEASE)/$(NOLOCAL_BIN)
release-standard-armv5: $(RELEASE)/$(STANDARD_BIN)

release-armv5-all: release-lite-armv5 release-nolocal-armv5 release-standard-armv5
	@$(MAKE) checksums-armv5-internal sizes-armv5

checksums-armv5-internal:
	@cd $(RELEASE) && sha256sum $(LITE_BIN) $(NOLOCAL_BIN) $(STANDARD_BIN) > checksums.txt
	@cat $(RELEASE)/checksums.txt

sizes-armv5:
	@for f in $(RELEASE)/$(LITE_BIN) $(RELEASE)/$(NOLOCAL_BIN) $(RELEASE)/$(STANDARD_BIN); do \
		stat -c '%s %n' "$$f"; \
	done

all:
	$(CC) $(CFLAGS_COMMON) -DFSCAN_FLAVOR_NAME=\"lite\" -DFSCAN_PLUGINS_BUILD=0 -pthread -o fscan-lite-c $(LITE_SRCS) -pthread

test-local: all
	./fscan-lite-c -h 127.0.0.1 -p 1 -np -silent -time 1 -t 4 -o /tmp/fscan-c-test.txt

clean:
	rm -f fscan-lite-c
	rm -rf $(DIST)

deps:
	@echo "sudo apt install gcc-arm-linux-gnueabi binutils-arm-linux-gnueabi upx-ucl"