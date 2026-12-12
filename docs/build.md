# Build

ReXGlue 0.14.0. Codegen runs as part of the build and writes `generated/`. That tree is build output. Hooks belong in `src/rekef_hooks.cpp`. Menu file patches belong in `tools/rekef_patch.cpp`.

`./setup [package] [title-update-2]` configures CMake (again when Title Update 2 is applied, so the hooks see `REKEF_TITLE_UPDATE=2`), builds `rekef`, `rekef-patch` and `rekef-apply-tu`, and runs the patch. For a code-only change:

```sh
cmake --build --preset linux-amd64-relwithdebinfo --target rekef
```

Binary: `out/build/linux-amd64/RelWithDebInfo/rekef`. `rekef-patch` needs libbz2 (`bzip2`).

The presets use `clang` / `clang++`. The published 0.14.0 SDK is built against libstdc++ 13. With a newer system libstdc++ (Arch and CachyOS ship 16), the game crashes at startup unless the configure gets `--gcc-install-dir` pointing at GCC 13. `local.env` (not in git) holds `REXSDK`, `CC=clang`, `CXX=clang++`, and `REKEF_CFLAGS`:

```sh
REXSDK=/path/to/rexglue-sdk-0.14.0/linux-amd64
CC=clang
CXX=clang++
REKEF_CFLAGS="--gcc-install-dir=/path/to/gcc-13/usr/lib/gcc/x86_64-linux-gnu/13"
```

Ubuntu 24.04's `gcc-13`, `g++-13`, `cpp-13`, `gcc-13-base`, `libgcc-13-dev` and `libstdc++-13-dev` packages, unpacked into one folder, give that tree on other distributions. A distribution that already uses GCC 13 needs no flag.

To change the compiler, delete `out/build/linux-amd64/CMakeCache.txt` and `CMakeFiles/`, then run `./setup`. The SDK CMake option `REX_PHYSICAL_OFFSET_IN_CODE=0` is required by the headers. A small tool that decodes the XEX must define it too.

Git ignores `.sdk/` and `.package/`, so the SDK and your package can live in the checkout: `REXSDK=.sdk/linux-amd64`, then `./setup .package/80EB5221…` extracts a fresh `assets/`.

Codegen wrote 132 files. One warning stays: `0x8241A640` runs off its end into `0x8241A924`, which is not a function. That is the original code. The block at `0x8241A918` clears a flag and falls into a zero word, which is an illegal instruction on the console, so the game never takes that path. A `[functions]` size entry does not silence it, and nothing needs fixing.

Tested on CachyOS with Clang 23 and an NVIDIA RTX 3060 (Vulkan device 0).
