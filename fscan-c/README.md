# fscan-c (pure C, linux/armv5)

Go fscan binaries fail on some **ARMv5** kernels (`epollwait` / `netpoll failed`). **fscan-c** uses **`poll(2)`** and **pthreads** only — no Go runtime, no epoll.

## Flavors (phased)

| Phase | Binary | Go parity |
|-------|--------|-----------|
| **A (now)** | `fscan-lite-c_linux_armv5` | **fscan-lite** — alive + TCP port scan |
| **B** | `fscan-nolocal-c_linux_armv5` | **fscan-nolocal** — + remote service/web/UDP plugins |
| **C** | `fscan-c_linux_armv5` → `fscan-standard-c_linux_armv5` | **fscan-standard** remote surface |

Scope: Grok Build store `docs/fscan-c-port-scope.md`.

## Release build (static + UPX)

Release artifacts are **fully static** (`-static`) and **UPX-packed** (`upx -6`, fallback `upx --best`), matching Go release practice.

```bash
sudo apt install gcc-arm-linux-gnueabi upx-ucl binutils-arm-linux-gnueabi qemu-user-static
cd fscan-c
make release-lite-armv5
# → dist/release/fscan-lite-c_linux_armv5
```

Verification (also run by `make release-lite-armv5`):

```bash
file dist/release/fscan-lite-c_linux_armv5    # expects "statically linked"
arm-linux-gnueabi-readelf -d dist/release/fscan-lite-c_linux_armv5 | grep NEEDED || true  # expect empty
```

## Dev build (host)

```bash
make                    # ./fscan-lite-c (dynamic libc OK on host)
make test-local
```

## QEMU smoke

```bash
qemu-arm-static ./dist/release/fscan-lite-c_linux_armv5 2>&1 | grep 'Target input is empty'
qemu-arm-static ./dist/release/fscan-lite-c_linux_armv5; test $? -eq 1
```

## CLI (lite, Phase A)

`-h`, `-p`, `-t`, `-time`, `-o`, `-silent`, `-np`, `-ao`, `-no` — same semantics as Go lite for network scan.

```bash
./fscan-lite-c -h 192.168.1.0/24
./fscan-lite-c -h 192.168.1.1 -p 22,80,443 -np -silent
```

## Gaps

- **nolocal:** all service/web/UDP plugins, `-m`, `-list-plugins`, brute, web `-u`, POC, proxies.
- **standard:** nolocal plus eventual full remote parity; **local** plugins stay Go-only by design.