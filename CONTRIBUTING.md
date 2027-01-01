# Contributing

Build with CMake and run the CPU tests before submitting changes.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

For rendering changes, compile the shaders with `isabell_shaders` and run the
relevant example or manual GPU test described in the [feature guide](docs/FEATURE_GUIDE.md).
These tests require a compatible driver and, for window examples, SDL2 and a
display.

Keep public headers under `include/isabell/`, implementations under `src/`,
and tests under `tests/`. Document resource ownership, synchronization and
hardware requirements for new GPU helpers. Include a test or example where
practical.

Preserve upstream copyright and license notices when modifying the derived
core header. See [upstream notes](docs/UPSTREAM.md).
