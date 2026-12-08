# fscan-c (pure C, linux/armv5)

Go fscan fails on some **ARMv5** kernels (`epollwait` / `netpoll failed`). **fscan-c** uses **`poll(2)`** and **pthreads** — no Go runtime.

## Release trio (static + UPX, ≤ 10 MiB each)

| Flavor | Binary | Go parity (intent) |
|--------|--------|-------------------|
| **lite** | `fscan-lite-c_linux_armv5` | Alive + TCP port scan |
| **nolocal** | `fscan-nolocal-c_linux_armv5` | + 20 core remote plugins (`-m`, `-list-plugins`) |
| **standard** | `fscan-standard-c_linux_armv5` | + full remote plugin registry (~40; tier-2 banner probes) |

```bash
sudo apt install gcc-arm-linux-gnueabi binutils-arm-linux-gnueabi upx-ucl
cd fscan-c
make release-armv5-all   # → dist/release/* + checksums.txt
```

**Verification (enforced by Makefile):**

- `file` → `statically linked`
- `arm-linux-gnueabi-readelf -d` → no `NEEDED`
- UPX: `upx -6` with fallback `upx --best`
- Size: each UPX artifact ≤ **10,485,760** bytes

### Reference UPX sizes (build host sample)

| Artifact | UPX bytes |
|----------|-----------|
| `fscan-lite-c_linux_armv5` | ~301,540 |
| `fscan-nolocal-c_linux_armv5` | ~303,684 |
| `fscan-standard-c_linux_armv5` | ~303,684 |

GitHub release (manual): workflow **fscan-c GitHub release (armv5 C trio)** → tag default `v2.2.2_c_upx_armv5`.

## Remaining gaps vs Go

| Area | lite-c | nolocal-c | standard-c |
|------|--------|-----------|------------|
| TCP port scan | yes | yes | yes |
| Plugin probes | no | 20 TCP plugins | +20 tier-2 (mostly generic banner) |
| UDP plugins | — | listed, not executed | listed, not executed |
| Brute / POC / webpoc logic | — | no | stub registry only |
| JSON/CSV output | — | no | no |
| Local plugins | — | — | **Go-only** (by design) |

Scope: Grok Build store `docs/fscan-c-port-scope.md`.