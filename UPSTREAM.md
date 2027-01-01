# Upstream and generation

The Isabell C core header is derived from [Khronos Vulkan-Headers](https://github.com/KhronosGroup/Vulkan-Headers), commit `b32b336a4e540ca06c830c48deee337b6f5bca20`. Copyright remains with the respective upstream holders. The upstream project offers Apache-2.0 or MIT for the included files. This copy uses Apache-2.0, included in [LICENSE](LICENSE). Original SPDX and copyright notices are retained in the generated header.

## Changes

- C type names, constants, macros, function pointer types, and public command aliases use the Isabell prefix.
- The core, platform support, and required video headers are combined into a single header. Video standard types retain their upstream names.
- Loader exports and extension-name strings retain their Vulkan spelling. Command aliases map to the actual `vk*` exports.
- This is a derived C header. It does not include the Vulkan-Hpp C++ bindings, platform surface headers, a loader, or a new GPU driver.

## Regenerate

Check out the pinned upstream commit, then run from this repository:

```sh
python3 generate_isabell.py /path/to/Vulkan-Headers isabell.h
```

The generated header is committed for convenience. Review upstream licensing and changes before updating the pinned revision.

## Compatibility

Use the Isabell header with a compatible Vulkan loader and driver. When loading commands dynamically, request their original `vk*` names. Avoid including both this header and upstream Vulkan C headers in the same translation unit because their declarations use different C types for the same loader exports.
