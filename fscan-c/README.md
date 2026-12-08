# fscan-standard-c

Pure C network scanner for **linux/armv5** systems where Go `fscan-standard` fails (`epollwait` / `netpoll failed`). Uses **`poll(2)`** for TCP connects and **pthread** workers — no Go runtime, no epoll.

**Phase 1 MVP:** TCP connect scan + optional ICMP alive check; flags `-h`, `-p`, `-t`, `-time`, `-o`, `-silent`, `-np`, `-ao`, `-no`.

See Project docs: `docs/fscan-c-port-scope.md` (in the fs-build Grok Build store).

## Build

```bash
# Native (dev / smoke test)
make
make test-local

# ARMv5 cross-build (Debian/Ubuntu)
sudo apt install gcc-arm-linux-gnueabi
make linux-armv5
file dist/fscan-standard-c_linux_armv5

# Optional UPX (not required; no AV-stealth claims)
make upx-armv5
```

### QEMU smoke (optional)

```bash
sudo apt install qemu-user-static
qemu-arm ./dist/fscan-standard-c_linux_armv5 -silent -h 127.0.0.1 -p 1 -np -time 1 -t 2
```

## Examples

```bash
./fscan-standard-c -h 192.168.1.0/24
./fscan-standard-c -h 192.168.1.1 -p 22,80,443 -np -silent
./fscan-standard-c -h 10.0.0.0/24 -ao
```

## Defaults

| Flag | Default |
|------|---------|
| `-p` | Same **MainPorts** list as Go `common/config/constants.go` |
| `-t` | 600 (lower on embedded if needed) |
| `-time` | 3 seconds |
| `-o` | `result.txt` |

## Gap vs fscan-standard (Go)

No plugins, brute, web/POC, UDP, service fingerprinting, or `-list-plugins`. Roadmap in scope doc (phases 2–4).