cmake_minimum_required(VERSION 3.16)
project(Isabell VERSION 1.0.0 LANGUAGES C CXX)

find_library(ISABELL_VULKAN_LOADER NAMES vulkan vulkan-1 libvulkan.so.1)
if(NOT ISABELL_VULKAN_LOADER)
    message(FATAL_ERROR "Vulkan loader not found. Install the Vulkan runtime or set ISABELL_VULKAN_LOADER.")
endif()

option(BUILD_SHARED_LIBS "Build Isabell as a shared library" ON)
add_library(isabell
    src/isabell_runtime.c
    src/isabell_clear.c
    src/isabell_resources.c
    src/isabell_pipeline.c
    src/isabell_images.c
    src/isabell_descriptors.c
    src/isabell_scene.c
    src/isabell_pool.c
    src/isabell_batch.c
    src/isabell_render.c
    src/isabell_graph.c
    src/isabell_image_graph.c
    src/isabell_visibility.c
    src/isabell_sprite.c
    src/isabell_compute.c
    src/isabell_culling.c
    src/isabell_pbr.c
    src/isabell_cascades.c
    src/isabell_buffer_graph.c
    src/isabell_skinning.c
    src/isabell_ibl.c
    src/isabell_msaa.c
    src/isabell_reflection.c
    src/isabell_advanced.c
    src/isabell_particles.c
    src/isabell_occlusion.c
    src/isabell_motion.c
    src/isabell_util.c
    src/isabell_pbr_maps.c
    src/isabell_temporal.c
    src/isabell_postfx.c
    src/isabell_world.c
    src/isabell_frame.c
    src/isabell_transient_graph.c
    src/isabell_upload.c
    src/isabell_clustered.c
    src/isabell_virtual_texture.c
    src/isabell_pbr_ibl.c
    src/isabell_gltf.c
    src/isabell_gltf_scene.c
    src/isabell_gltf_runtime.c
    src/isabell_meshopt.cpp
    third_party/meshoptimizer/vertexcodec.cpp
    third_party/meshoptimizer/indexcodec.cpp
    third_party/meshoptimizer/vertexfilter.cpp
    src/isabell_screen_effects.c
    src/isabell_aaa_effects.c
    src/isabell_world_stream.c
    src/isabell_frame_plan.c
)
set_target_properties(isabell PROPERTIES
    OUTPUT_NAME isabell
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    WINDOWS_EXPORT_ALL_SYMBOLS ON)
include(GNUInstallDirs)
install(TARGETS isabell
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/isabell DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES LICENSE docs/THIRD_PARTY_NOTICES.txt DESTINATION ${CMAKE_INSTALL_DATADIR}/isabell)
target_include_directories(isabell PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/include/isabell")
target_compile_features(isabell PUBLIC c_std_11)
target_link_libraries(isabell PUBLIC "${ISABELL_VULKAN_LOADER}")
if(UNIX)
    target_link_libraries(isabell PUBLIC m)
endif()
add_library(Isabell::Isabell ALIAS isabell)

option(ISABELL_ENABLE_DRACO "Enable KHR_draco_mesh_compression when Draco development files are available" ON)
if(ISABELL_ENABLE_DRACO)
    find_path(ISABELL_DRACO_INCLUDE_DIR draco/compression/decode.h)
    find_path(ISABELL_DRACO_CONFIG_DIR draco/draco_features.h HINTS "${ISABELL_DRACO_INCLUDE_DIR}")
    find_library(ISABELL_DRACO_LIBRARY NAMES draco libdraco.so.9)
    if(ISABELL_DRACO_INCLUDE_DIR AND ISABELL_DRACO_CONFIG_DIR AND ISABELL_DRACO_LIBRARY)
        target_sources(isabell PRIVATE src/isabell_draco.cpp)
        target_include_directories(isabell PRIVATE "${ISABELL_DRACO_INCLUDE_DIR}" "${ISABELL_DRACO_CONFIG_DIR}")
        target_link_libraries(isabell PUBLIC "${ISABELL_DRACO_LIBRARY}")
        target_compile_definitions(isabell PUBLIC ISABELL_HAS_DRACO=1)
    else()
        message(STATUS "Draco development files not found; Draco import disabled")
    endif()
endif()


option(ISABELL_BUILD_EXAMPLE "Build the adapter enumeration example" ON)
if(ISABELL_BUILD_EXAMPLE)
    add_executable(isabell_example examples/adapters.c)
    target_link_libraries(isabell_example PRIVATE Isabell::Isabell)
    add_executable(isabell_clear_example examples/clear_color.c)
    target_link_libraries(isabell_clear_example PRIVATE Isabell::Isabell)
    add_executable(isabell_lod_benchmark benchmarks/lod_benchmark.c)
    target_link_libraries(isabell_lod_benchmark PRIVATE Isabell::Isabell)
    add_executable(isabell_clear_benchmark benchmarks/clear_benchmark.c)
    target_link_libraries(isabell_clear_benchmark PRIVATE Isabell::Isabell)
endif()

option(ISABELL_WINDOW_SDL2 "Build the optional SDL2 window backend when available" ON)
if(ISABELL_WINDOW_SDL2)
    find_package(SDL2 QUIET CONFIG)
    if(TARGET SDL2::SDL2)
        target_sources(isabell PRIVATE src/isabell_window.c)
        target_link_libraries(isabell PUBLIC SDL2::SDL2)
        target_compile_definitions(isabell PUBLIC ISABELL_HAS_SDL2=1)
        if(ISABELL_BUILD_EXAMPLE)
            function(isabell_add_window_example name source)
                add_executable(${name} ${source})
                if(TARGET SDL2::SDL2main)
                    target_link_libraries(${name} PRIVATE SDL2::SDL2main)
                endif()
                target_link_libraries(${name} PRIVATE Isabell::Isabell)
            endfunction()
            foreach(example pbr_maps cascades particles deferred ibl pbr culling compute shadow post batch cube triangle)
                isabell_add_window_example(isabell_window_${example} examples/window_${example}.c)
            endforeach()
            isabell_add_window_example(isabell_window_example examples/window_clear.c)
        endif()
    else()
        message(STATUS "SDL2 not found; window backend disabled")
    endif()
endif()

option(ISABELL_BUILD_SHADERC_WRAPPER "Build the optional shaderc command-line wrapper" ON)
if(ISABELL_BUILD_SHADERC_WRAPPER)
    find_library(ISABELL_SHADERC_LIBRARY NAMES shaderc_shared libshaderc_shared.so.1)
    if(ISABELL_SHADERC_LIBRARY)
        add_executable(isabell_shaderc tools/isabell_shaderc.c)
        target_compile_features(isabell_shaderc PRIVATE c_std_11)
        target_link_libraries(isabell_shaderc PRIVATE "${ISABELL_SHADERC_LIBRARY}")
    endif()
endif()

option(ISABELL_OPTIMIZE_SHADERC_OUTPUT "Optimize shaders built with the shaderc wrapper" ON)
option(ISABELL_COMPILE_EXAMPLE_SHADERS "Compile example GLSL when a compiler is available" ON)
if(ISABELL_COMPILE_EXAMPLE_SHADERS)
    find_program(ISABELL_GLSLC glslc)
    find_program(ISABELL_GLSLANG glslangValidator)
    if(ISABELL_GLSLC OR ISABELL_GLSLANG OR TARGET isabell_shaderc)
        set(shader_dependency)
        if(NOT ISABELL_GLSLC AND NOT ISABELL_GLSLANG AND TARGET isabell_shaderc)
            set(shader_dependency isabell_shaderc)
        endif()
        set(shader_outputs)
        foreach(shader triangle.vert triangle.frag cube.vert cube.frag batch.vert batch.frag post.vert post.frag shadow.vert shadow.frag shadow_lit.vert shadow_lit.frag indirect.comp cull.comp culled.vert pbr.vert pbr.frag cascade_lit.vert cascade_lit.frag skinning.comp pbr_ibl.frag gbuffer.frag deferred.frag particles.comp particles.vert particles.frag motion.vert motion.frag pbr_maps.vert pbr_maps.frag taa.frag motion_blur.frag bloom.frag
            pbr_maps_ibl.frag ssgi.frag ssgi_resolve.frag height_fog.frag bloom_down.frag bloom_up.frag
            bloom_composite.frag temporal_upscale.frag decal.frag atmosphere.frag water.vert water.frag
            virtual_texture.frag terrain.vert terrain.frag volumetric_fog.frag clustered_lighting.frag cluster_scene.frag
            hiz_reduce.comp hiz_cull.comp exposure_histogram.comp exposure_adapt.comp exposure_tonemap.frag contact_shadows.frag)
            set(src "${CMAKE_CURRENT_SOURCE_DIR}/examples/shaders/${shader}")
            set(dst "${CMAKE_CURRENT_BINARY_DIR}/shaders/${shader}.spv")
            if(ISABELL_GLSLC)
                set(compiler "${ISABELL_GLSLC}")
                set(flags)
            elseif(ISABELL_GLSLANG)
                set(compiler "${ISABELL_GLSLANG}")
                set(flags -V)
            else()
                set(compiler "$<TARGET_FILE:isabell_shaderc>")
                if(ISABELL_OPTIMIZE_SHADERC_OUTPUT)
                    set(flags -O)
                else()
                    set(flags)
                endif()
            endif()
            add_custom_command(OUTPUT "${dst}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/shaders"
                COMMAND "${compiler}" ${flags} "${src}" -o "${dst}"
                DEPENDS "${src}" ${shader_dependency} VERBATIM)
            list(APPEND shader_outputs "${dst}")
        endforeach()
        add_custom_target(isabell_shaders DEPENDS ${shader_outputs})
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    foreach(test render_helpers feature_helpers util_helpers)
        if(test STREQUAL "util_helpers")
            set(target isabell_util_test)
        else()
            set(target isabell_${test}_test)
        endif()
        add_executable(${target} tests/${test}.c)
        target_link_libraries(${target} PRIVATE Isabell::Isabell)
        add_test(NAME isabell_${test} COMMAND ${target})
    endforeach()
    # These tests require a Vulkan device. Run them manually.
    add_executable(isabell_gpu_frames_test tests/gpu_frames.c)
    target_link_libraries(isabell_gpu_frames_test PRIVATE Isabell::Isabell)
    # The following tests also require compiled shaders.
    add_executable(isabell_gpu_features_test tests/gpu_features.c)
    target_link_libraries(isabell_gpu_features_test PRIVATE Isabell::Isabell)
    add_executable(isabell_gpu_visibility_test tests/gpu_visibility.c)
    target_link_libraries(isabell_gpu_visibility_test PRIVATE Isabell::Isabell)
endif()

if(BUILD_TESTING)
    add_executable(isabell_world_test tests/world_helpers.c)
    target_link_libraries(isabell_world_test PRIVATE Isabell::Isabell)
    add_test(NAME isabell_world COMMAND isabell_world_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/triangle.gltf" "${CMAKE_CURRENT_SOURCE_DIR}/tests/triangle.glb")
endif()

if(ISABELL_BUILD_EXAMPLE)
    add_executable(isabell_clustered_offscreen examples/clustered_offscreen.c)
    target_link_libraries(isabell_clustered_offscreen PRIVATE Isabell::Isabell)
endif()

if(BUILD_TESTING)
    add_executable(isabell_cluster_test tests/clustered.c)
    target_link_libraries(isabell_cluster_test PRIVATE Isabell::Isabell)
    add_test(NAME isabell_cluster COMMAND isabell_cluster_test)
    add_executable(isabell_gpu_transient_test tests/gpu_transient.c)
    target_link_libraries(isabell_gpu_transient_test PRIVATE Isabell::Isabell)
endif()

if(BUILD_TESTING)
    add_executable(isabell_screen_effects_test tests/screen_effects.c)
    target_link_libraries(isabell_screen_effects_test PRIVATE Isabell::Isabell)
    add_test(NAME isabell_screen_effects COMMAND isabell_screen_effects_test)
endif()

if(BUILD_TESTING)
    add_executable(isabell_world_stream_test tests/world_stream.c)
    target_link_libraries(isabell_world_stream_test PRIVATE Isabell::Isabell)
    add_test(NAME isabell_world_stream COMMAND isabell_world_stream_test)
endif()

if(BUILD_TESTING)
    add_executable(isabell_frame_plan_test tests/frame_plan.c)
    target_link_libraries(isabell_frame_plan_test PRIVATE Isabell::Isabell)
    add_test(NAME isabell_frame_plan COMMAND isabell_frame_plan_test)
endif()

if(BUILD_TESTING AND TARGET isabell_shaderc)
    foreach(shader hiz_reduce.comp hiz_cull.comp exposure_histogram.comp exposure_adapt.comp exposure_tonemap.frag contact_shadows.frag)
        add_test(NAME isabell_compile_${shader} COMMAND isabell_shaderc -O
            "${CMAKE_CURRENT_SOURCE_DIR}/examples/shaders/${shader}"
            -o "${CMAKE_CURRENT_BINARY_DIR}/test_${shader}.spv")
    endforeach()
    foreach(stage vert frag comp)
        if(stage STREQUAL "comp")
            set(shader cull.comp)
        elseif(stage STREQUAL "vert")
            set(shader post.vert)
        else()
            set(shader bloom_down.frag)
        endif()
        add_test(NAME isabell_shaderc_${stage} COMMAND isabell_shaderc -O
            "${CMAKE_CURRENT_SOURCE_DIR}/examples/shaders/${shader}"
            -o "${CMAKE_CURRENT_BINARY_DIR}/shaderc_test_${stage}.spv")
    endforeach()
    add_test(NAME isabell_shaderc_invalid COMMAND isabell_shaderc --stage=bad
        "${CMAKE_CURRENT_SOURCE_DIR}/examples/shaders/post.vert"
        -o "${CMAKE_CURRENT_BINARY_DIR}/invalid.spv")
    set_tests_properties(isabell_shaderc_invalid PROPERTIES WILL_FAIL TRUE)
endif()

if(BUILD_TESTING)
    add_executable(isabell_optimization_test tests/optimization.c)
    target_link_libraries(isabell_optimization_test PRIVATE Isabell::Isabell)
    add_test(NAME isabell_optimization COMMAND isabell_optimization_test)
endif()

if(BUILD_TESTING)
    add_executable(isabell_aaa_effects_test tests/aaa_effects.c)
    target_link_libraries(isabell_aaa_effects_test PRIVATE Isabell::Isabell)
    add_test(NAME isabell_aaa_effects COMMAND isabell_aaa_effects_test)
    add_executable(isabell_gltf_runtime_test tests/gltf_runtime.c)
    target_link_libraries(isabell_gltf_runtime_test PRIVATE Isabell::Isabell)
    add_test(NAME isabell_gltf_runtime COMMAND isabell_gltf_runtime_test
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/morph.gltf" "${CMAKE_CURRENT_SOURCE_DIR}/tests/animated.gltf")
    add_executable(isabell_gltf_morph_test tests/gltf_morph.c)
    target_link_libraries(isabell_gltf_morph_test PRIVATE Isabell::Isabell)
    add_test(NAME isabell_gltf_morph COMMAND isabell_gltf_morph_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/morph.gltf")
    add_executable(isabell_gltf_compression_test tests/gltf_compression.c)
    target_link_libraries(isabell_gltf_compression_test PRIVATE Isabell::Isabell)
    add_test(NAME isabell_gltf_meshopt COMMAND isabell_gltf_compression_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/meshopt.gltf")
    if(ISABELL_ENABLE_DRACO AND ISABELL_DRACO_INCLUDE_DIR AND ISABELL_DRACO_CONFIG_DIR AND ISABELL_DRACO_LIBRARY)
        add_test(NAME isabell_gltf_draco COMMAND isabell_gltf_compression_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/draco.gltf")
    endif()
    add_executable(isabell_gltf_scene_test tests/gltf_scene.c)
    target_link_libraries(isabell_gltf_scene_test PRIVATE Isabell::Isabell)
    add_test(NAME isabell_gltf_scene COMMAND isabell_gltf_scene_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/animated.gltf")
endif()
