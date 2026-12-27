
file(GLOB_RECURSE SAMPLES_SOURCES CONFIGURE_DEPENDS
    Source/*.cpp
    Source/*.h
)

add_executable(PopupSamples ${SAMPLES_SOURCES})
add_executable(FusionSamples::PopupSamples ALIAS PopupSamples)

target_link_libraries(PopupSamples
    PUBLIC
        Fusion::Core
        Fusion::Platform
        Fusion::SDL3Platform
        Fusion::Renderer
        Fusion::VulkanRenderer
        Fusion::Widgets
)

set_target_properties(PopupSamples PROPERTIES FOLDER "Samples")

fusion_configure_target(PopupSamples)

