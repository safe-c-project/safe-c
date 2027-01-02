# Independent projects

**Using Safe C or Safe C++?**
[Add your project](https://github.com/safe-c-project/safe-c/issues/new?template=adopter.md) with a link and one sentence.
To be removed, open the same form and say so.

These are projects outside this one, found by searching public code on GitHub. A listing isn't an endorsement by the
project.

## By the project's own maintainers

| Project | What it does with it |
|---|---|
| [libsodium](https://github.com/jedisct1/libsodium) (cryptography library) | The author compiled it with Safe C and [fixed the issues it found](https://github.com/jedisct1/libsodium/commit/420990fb868478c2d5a8b366a80d11f319b7249e) |
| [tinyexr](https://github.com/syoyo/tinyexr) (OpenEXR image library) | The maintainer ported the library's sources to Safe C, along with the libraries it bundles |
| [Pure-FTPd](https://github.com/jedisct1/pure-ftpd) (FTP server) | The author [fixed the bugs it found](https://github.com/jedisct1/pure-ftpd/commit/6df3a2d47b58bf48be6ce659aeca47b1f83840be), including a write past the end of an array |
| [nanopdf](https://github.com/lighttransport/nanopdf) (PDF parser) | tinyexr's maintainer ported its C library and C API |
| [xlib-wayland](https://github.com/jmalcolm137/xlib-wayland) (libX11 for Wayland) | The whole tree builds with `safecc` ([write-up](https://github.com/jmalcolm137/xlib-wayland/blob/HEAD/docs/SAFECC-AUDIT.md)) |
| [Ananicy C++ NG](https://github.com/fpucore/ananicy-cpp-ng) (Linux process priorities) | Largely rewritten to build with `safec++` |
| [manyan](https://github.com/soasme/manyan) (TLA+ model checker) | Fixed a [misaligned read](https://github.com/soasme/manyan/commit/f128a97ee5851685505fb11e18cf5778dbcd8ea7) that `safecc` found |
| [bfetch](https://github.com/Mjoyufull/bfetch) (system info tool) | `bfetchsafe` is a port that builds with `safecc` |
| [aptx-adaptive-linux](https://github.com/AKS-LOGIC/aptx-adaptive-linux) (Bluetooth audio codec) | Runs `safecc` as a strict check next to its normal compiler |
| [Doom Legacy 2.x](https://github.com/darkdruid1231-web/DoomLegacy2x) (Doom engine) | CI runs `safec++` over the whole engine and holds each file to an error count that may only go down ([plan](https://github.com/darkdruid1231-web/DoomLegacy2x/blob/main/src/docs/SAFE_CPP_MIGRATION_PLAN.md)); [fixed three bugs it found](https://github.com/darkdruid1231-web/DoomLegacy2x/commit/8449ec10f8b20180610bb48c62261c91e16cad1c), including an array read at index -1 |

## Experimental ports by other developers

| Project | What it does with it |
|---|---|
| [safe-c-linux](https://github.com/ramosian-glider/safe-c-linux) (Linux kernel) | One developer's experimental port of Linux 7.4-rc5, which boots. It isn't a project of the Linux kernel or the Linux Foundation. A bounds check caught an out-of-bounds read in the kernel at boot, and a [fix](https://lore.kernel.org/all/20261220134402.1021531-1-glider@google.com/) was sent |
| [zlib](https://github.com/cristianadam/zlib/tree/safe-c) (compression, a fork) | An independent Safe C port |
| [markus](https://github.com/cristianadam/markus) (Markdown parser) | Ported to Safe C++ without `__unsafe`; its 727 tests pass ([write-up](https://cristianadam.eu/20261217/porting-markus-to-safe-cpp/)) |

## Toolchains and packages

| Project | What it does with it |
|---|---|
| [Elide toolchain](https://github.com/elide-dev/toolchain) | Ships Safe C as an add-on |
| [vaur](https://github.com/bflycomputer/vaur) (Arch Linux packages) | Packages `safe-c` and `safe-c-bin` |

Ports made by the Safe C project itself are on the [Evidence](guide.md#evidence) page.
