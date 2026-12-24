
add_fusion_target(FusionVulkanRenderer STATIC
    ALIAS       Fusion::VulkanRenderer
    FOLDER      "Modules"
    FILES_CMAKE
        PRIVATE fusionvulkanrenderer_private_files.cmake
        PUBLIC  fusionvulkanrenderer_public_files.cmake
    INCLUDE_DIRECTORIES
        PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Include
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Source
    COMPILE_DEFINITIONS
        PRIVATE $<$<BOOL:${FUSION_SHADER_DEBUG_SYMBOLS}>:FUSION_SHADER_DEBUG_SYMBOLS=1>
    PCHHEADER
        PRIVATE Source/VulkanRendererPrivate.h
    BUILD_DEPENDENCIES
        PRIVATE
            $<$<BOOL:${FUSION_PLATFORM_LINUX}>:wayland-client>
            $<$<BOOL:${FUSION_PLATFORM_LINUX}>:X11>
        PUBLIC
            Fusion::Core
            Fusion::Platform
            Fusion::Renderer
            Vulkan::Vulkan
)

if(FUSION_PLATFORM_MAC)
    # ObjC++ .mm files cannot share the C++ PCH
    set_source_files_properties(
        Source/PAL/Mac/VulkanMacPlatform.mm
        PROPERTIES SKIP_PRECOMPILE_HEADERS ON
    )

    target_link_libraries(FusionVulkanRenderer PRIVATE
        "-framework Cocoa"
        "-framework QuartzCore"
    )
endif()

if(FUSION_BUILD_TESTS)
    add_subdirectory(Tests)
endif()
