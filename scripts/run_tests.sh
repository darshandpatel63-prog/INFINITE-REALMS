#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

echo "=== [1/5] Python data & shader-embed check ==="
python3 tools/validate_data.py
TMP_GEN="$(mktemp -d)"
trap 'rm -rf "$TMP_GEN"' EXIT
python3 tools/embed_shaders.py --shader-dir shaders --output "$TMP_GEN/embedded_shaders.hpp"

echo "=== [2/5] Rust core (format + unit tests + release cdylib) ==="
cargo fmt --manifest-path core/Cargo.toml --check
cargo test --manifest-path core/Cargo.toml
cargo build --manifest-path core/Cargo.toml --release

echo "=== [3/5] C99 ABI test (Rust <-> C99) ==="
gcc -std=c99 -Wall -Wextra -Werror -Icore/include tests/c_abi/test_abi.c \
    -Lcore/target/release -linfinite_realms_core -lm \
    -Wl,-rpath,"$(pwd)/core/target/release" \
    -o "$TMP_GEN/test_abi"
"$TMP_GEN/test_abi"

echo "=== [4/5] C99 engine bridge & C++20 terrain math tests (CMake) ==="
cmake -S engine -B "$TMP_GEN/engine_tests" -DIR_BUILD_DESKTOP=OFF -DIR_BUILD_TESTS=ON
cmake --build "$TMP_GEN/engine_tests" --config Release
ctest --test-dir "$TMP_GEN/engine_tests" --output-on-failure

echo "=== [5/5] C# (.NET 10) pure tools validator ==="
if command -v dotnet >/dev/null 2>&1; then
    dotnet build tools/InfiniteRealms.Tools/InfiniteRealms.Tools.csproj -c Release --nologo
    dotnet run --project tools/InfiniteRealms.Tools/InfiniteRealms.Tools.csproj -c Release --no-build -- data
else
    echo "SKIP: dotnet not installed"
fi

echo "RUN_TESTS_OK"
