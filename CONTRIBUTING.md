# Contributing to Clang Nullability Safety

Development branch: `nullability-safety`

## Building

### Standard (x86)

**Clang only:**
```bash
mkdir build && cd build
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -DLLVM_ENABLE_PROJECTS="clang" ../llvm
ninja clang
```

**Clang + clangd (language server):**
```bash
mkdir build && cd build
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -DLLVM_ENABLE_PROJECTS="clang;clang-tools-extra" ../llvm
ninja clang clangd
```

### WASM (playground)
```bash
# Clone and setup Emscripten (first time only)
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
./emsdk install latest
./emsdk activate latest
source ./emsdk_env.sh
cd ..

# Build WASM
mkdir build-wasm && cd build-wasm
export PATH="/path/to/emsdk/upstream/emscripten:$PATH"
emcmake cmake -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DLLVM_ENABLE_PROJECTS="clang" -DLLVM_TARGETS_TO_BUILD="WebAssembly" \
  -DLLVM_ENABLE_THREADS=OFF \
  -DCMAKE_EXE_LINKER_FLAGS="-sEXPORTED_RUNTIME_METHODS=callMain -sEXIT_RUNTIME=0 -sALLOW_MEMORY_GROWTH=1" \
  ../llvm
ninja clang

# Output: bin/clang.wasm and bin/clang.js
```

## Testing
```bash
cd build
ninja FileCheck count not split-file llvm-config
./bin/llvm-lit -v ../clang/test/Sema/strict-nullability.c
```

## Releases

**Binaries:** tag main with `safe-c-vX.Y.Z` and push the tag; CI builds the packages and attaches them to the release.
Then bump the version and sha256s in [safe-c-project/homebrew-tap](https://github.com/safe-c-project/homebrew-tap) so
`brew upgrade safe-c` finds it.

Downloads: https://github.com/safe-c-project/safe-c/releases
