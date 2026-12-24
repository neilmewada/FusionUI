file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS *.cpp *.h)

add_fusion_test(FusionWidgetsTests
    TARGET  FusionWidgets
    FOLDER  "Tests"
    SOURCES ${TEST_SOURCES}
)
