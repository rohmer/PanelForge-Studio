if(UICREATOR_TEST_LVGL_VERSIONS AND TEST UICreatorSymbolWidgets)
    add_test(NAME LVGLSymbolExport COMMAND "${CMAKE_COMMAND}"
        "-DSOURCE_ROOT=${PROJECT_SOURCE_DIR}"
        "-DLVGL_BUILD_DIR=${PROJECT_BINARY_DIR}/version-matrix/9.6"
        "-DEXPORTED_DIR=${PROJECT_BINARY_DIR}/symbol-widget-tests/code96"
        "-DBINARY_DIR=${PROJECT_BINARY_DIR}/symbol-generated"
        "-DPARENT_TOOLCHAIN=${CMAKE_TOOLCHAIN_FILE}"
        "-DPARENT_EMULATOR_SETTINGS=${generator_parent_emulator_settings}"
        -P "${PROJECT_SOURCE_DIR}/Tests/Integration/SymbolGenerated/Verify.cmake")
    set_tests_properties(UICreatorSymbolWidgets PROPERTIES FIXTURES_SETUP SymbolWidgetExports)
    set_tests_properties(LVGLSymbolExport PROPERTIES
        DEPENDS "UICreatorSymbolWidgets;LVGLGenerator96"
        FIXTURES_REQUIRED SymbolWidgetExports
        TIMEOUT 180 LABELS "functional;export;symbols;images;firmware")
endif()
