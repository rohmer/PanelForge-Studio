if(LVGL_RUNTIME_TARGET STREQUAL "9.6")
    add_executable(UICreatorWidgetSuiteFixture "${PROJECT_SOURCE_DIR}/Tests/Integration/CodeGeneration/WidgetSuite/Fixture.cpp")
    target_link_libraries(UICreatorWidgetSuiteFixture PRIVATE UICreatorCodeGeneration)
    set(suite_generated "${CMAKE_CURRENT_BINARY_DIR}/widget-suite-generated")
    add_custom_command(OUTPUT "${suite_generated}/ui.c" "${suite_generated}/ui_assets.c" "${suite_generated}/ui.h"
        COMMAND UICreatorWidgetSuiteFixture "${PROJECT_SOURCE_DIR}/Tests/Integration/CodeGeneration/WidgetSuite/project.json" "${suite_generated}"
        DEPENDS UICreatorWidgetSuiteFixture "${PROJECT_SOURCE_DIR}/Tests/Integration/CodeGeneration/WidgetSuite/project.json" VERBATIM)
    add_executable(UICreatorWidgetSuiteGeneratedCTests "${PROJECT_SOURCE_DIR}/Tests/Integration/CodeGeneration/WidgetSuite/Generated.c"
        "${suite_generated}/ui.c" "${suite_generated}/ui_assets.c")
    target_include_directories(UICreatorWidgetSuiteGeneratedCTests PRIVATE "${suite_generated}")
    target_link_libraries(UICreatorWidgetSuiteGeneratedCTests PRIVATE LVSerial)
    set_target_properties(UICreatorWidgetSuiteGeneratedCTests PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES)
    if(MSVC)
        target_compile_options(UICreatorWidgetSuiteFixture PRIVATE /utf-8)
        target_compile_options(UICreatorWidgetSuiteGeneratedCTests PRIVATE /utf-8 /we4013)
    endif()
    add_test(NAME UICreatorWidgetSuiteGeneratedC COMMAND UICreatorWidgetSuiteGeneratedCTests)
    set_tests_properties(UICreatorWidgetSuiteGeneratedC PROPERTIES LABELS "functional;export;widgets;bindings" TIMEOUT 90)
endif()
