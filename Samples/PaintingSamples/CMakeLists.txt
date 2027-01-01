
file(GLOB_RECURSE SAMPLES_SOURCES CONFIGURE_DEPENDS
    Source/*.cpp
    Source/*.h
)

add_executable(PaintingSamples ${SAMPLES_SOURCES})
add_executable(FusionSamples::PaintingSamples ALIAS PaintingSamples)

target_link_libraries(PaintingSamples
    PUBLIC
        Fusion::Core
        Fusion::Platform
        Fusion::SDL3Platform
        Fusion::Renderer
        Fusion::VulkanRenderer
        Fusion::Widgets
)

set_target_properties(PaintingSamples PROPERTIES FOLDER "Samples")

fusion_configure_target(PaintingSamples)

