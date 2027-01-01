# Isabell 1.x

**A Vulkan-based graphics API in development.**

**Version series:** Isabell 1.x (planned)

Isabell is an upcoming graphics API designed to provide a clear, modern foundation for rendering. Built on Vulkan, the project aims to bring explicit GPU control together with a more approachable interface for graphics developers.

> **Project status:** Early planning and development. The API is not yet available for production use. Design and feature plans may change.

## Project goals

- **Vulkan foundation** — Build on Vulkan's explicit graphics and compute model.
- **Clear API design** — Keep resource ownership, command recording, and synchronization understandable.
- **Rendering performance** — Aim for low overhead and predictable GPU workloads.
- **Developer experience** — Provide documentation and practical examples as the API develops.

## Planned scope

The following areas are under consideration for the initial design:

- Device and context initialization
- GPU resource management for buffers, textures, and shaders
- Command recording and submission
- Rendering pipelines and presentation
- Synchronization and error reporting

These are design goals. The derived C header is available, while higher-level abstractions remain planned. Compatibility guarantees are not yet defined.

## Roadmap

- [ ] Define the API architecture and core abstractions
- [ ] Establish the Vulkan backend
- [ ] Implement core resource and command handling
- [ ] Build a minimal rendering example
- [ ] Publish initial documentation and developer guidance

## C core header

The [isabell.h](isabell.h) header provides Isabell-prefixed C types, constants, and command aliases derived from Khronos Vulkan-Headers. Loader exports and extension strings retain their Vulkan names for compatibility. See [UPSTREAM.md](UPSTREAM.md) for attribution, scope, and regeneration instructions.

```c
#include "isabell.h"

IsabellApplicationInfo app = {
    .sType = ISABELL_STRUCTURE_TYPE_APPLICATION_INFO,
};
```

The header requires a compatible Vulkan loader and driver to execute graphics commands. Platform surface headers and C++ bindings are outside the initial core.

## Getting started

Include `isabell.h` in a C or C++ project. To run graphics commands, provide a compatible Vulkan loader and driver. Further build instructions will follow as development progresses.

## Contributing

Ideas and design feedback are welcome through GitHub Issues. Contribution guidelines will be added as the project takes shape.

## License

Isabell is licensed under the [Apache License 2.0](LICENSE). You may use, modify, and distribute it, including for commercial purposes, subject to the license terms.

- **Attribution** — Redistributed copies must include the license and retain applicable copyright and attribution notices. Modified files must be marked as changed.
- **Patents** — Contributors grant a patent license for claims covered by the Apache 2.0 terms.
- **Project name** — The license does not grant rights to use the Isabell name or trademarks beyond the limited uses allowed by the license.
