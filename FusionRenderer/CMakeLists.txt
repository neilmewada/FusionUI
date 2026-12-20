
add_fusion_target(FusionRenderer STATIC
    ALIAS       Fusion::Renderer
    FOLDER      "Modules"
    FILES_CMAKE
        PRIVATE fusionrenderer_private_files.cmake
        PUBLIC  fusionrenderer_public_files.cmake
    INCLUDE_DIRECTORIES
        PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Include
    PCHHEADER
        PRIVATE Include/Fusion/Renderer.h
    BUILD_DEPENDENCIES
        PUBLIC
            Fusion::Core
            Fusion::Platform
            Fusion::ShaderLibrary
            Fusion::Resources
)

if(FUSION_BUILD_TESTS)
    add_subdirectory(Tests)
endif()
