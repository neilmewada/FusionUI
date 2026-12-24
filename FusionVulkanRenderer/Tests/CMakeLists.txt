file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS *.cpp *.h)

add_fusion_test(FusionVulkanRendererTests
    TARGET  FusionVulkanRenderer
    FOLDER  "Tests"
    SOURCES ${TEST_SOURCES}
)
