
file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS *.cpp *.h)

add_fusion_test(FusionSDL3PlatformTests
    TARGET  FusionSDL3Platform
    FOLDER  "Tests"
    SOURCES ${TEST_SOURCES}
)
