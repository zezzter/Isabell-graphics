# Shader compilation

CMake prefers glslc, then glslangValidator, then the optional
`isabell_shaderc` executable linked against the shaderc shared library.
The wrapper builds with runtime-only shaderc installations. Set
`ISABELL_BUILD_SHADERC_WRAPPER=OFF` to disable it. If no compiler is
available, the shader target is omitted. Wrapper-generated shaders use
optimization by default. Disable it with `ISABELL_OPTIMIZE_SHADERC_OUTPUT=OFF`.

```sh
cmake -S . -B build
cmake --build build --target isabell_shaders
./build/isabell_shaderc -O --target-env=vulkan1.2 examples/shaders/post.vert -o post.spv
```

The wrapper accepts vertex, fragment and compute shaders. Use `--stage=`
to override the extension, `-O0`, `-O` or `-Os` to choose optimization,
and `-g` for debug information. Run `--help` for options. It compiles
one file per invocation, allowing CMake to build independent shaders in
parallel. Diagnostics go to stderr and failures return a nonzero status.
Shader includes are not supported by the wrapper. The default target is
Vulkan 1.0. Choose a target supported by your deployment devices.
