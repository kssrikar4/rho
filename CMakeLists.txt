cmake_minimum_required(VERSION 3.24)

project(rho
    VERSION 2027.0.0
    DESCRIPTION "rho (ρ) — Cross-platform computational chemistry desktop application"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS
    Core
    Widgets
    OpenGL
    OpenGLWidgets
    Sql
    Test
)

find_package(SQLite3 REQUIRED)

if(APPLE)
    foreach(target Qt6::Gui WrapOpenGL)
        if(TARGET ${target})
            get_target_property(ns_libs ${target} INTERFACE_LINK_LIBRARIES)
            if(ns_libs)
                list(REMOVE_ITEM ns_libs "-framework AGL")
                set_target_properties(${target} PROPERTIES INTERFACE_LINK_LIBRARIES "${ns_libs}")
            endif()
        endif()
    endforeach()
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Core library (non-GUI data model, periodic table, IO, project DB, engine registry)
add_library(rho_core STATIC
    src/core/ElementData.cpp
    src/core/Units.cpp
    src/core/Molecule.cpp
    src/core/MolecularProperties.cpp
    src/core/UndoCommands.cpp
    src/core/RuntimeEnvironment.cpp
    src/io/XyzCodec.cpp
    src/io/ChemistryBridge.cpp
    src/project/ProjectDatabase.cpp
    src/engines/EngineRegistry.cpp
    src/engines/XtbAdapter.cpp
    src/engines/Psi4Adapter.cpp
    src/engines/PyscfAdapter.cpp
    src/engines/Cp2kAdapter.cpp
    src/engines/CalculationManager.cpp
)

target_include_directories(rho_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(rho_core PUBLIC
    Qt6::Core
    Qt6::Widgets
    Qt6::Sql
    SQLite::SQLite3
)

# Visualization & Desktop UI library
add_library(rho_ui STATIC
    src/viz/CubeIsosurface.cpp
    src/viz/MoleculeGLWidget.cpp
    src/ui/PeriodicTableDialog.cpp
    src/ui/ProjectExplorerWidget.cpp
    src/ui/SketcherPaletteWidget.cpp
    src/ui/InspectorWidget.cpp
    src/ui/ConsoleWidget.cpp
    src/ui/SpectrumPlotWidget.cpp
    src/ui/CalculationSetupDialog.cpp
    src/ui/CalculationHistoryDialog.cpp
    src/ui/ResultsWidget.cpp
    src/ui/MainWindow.cpp
)

target_include_directories(rho_ui PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(rho_ui PUBLIC
    rho_core
    Qt6::Widgets
    Qt6::OpenGL
    Qt6::OpenGLWidgets
)

# Main desktop executable
set(RHO_APP_SOURCES
    src/app/main.cpp
    src/resources.qrc
)
if(WIN32)
    list(APPEND RHO_APP_SOURCES src/app/rho.rc)
endif()
add_executable(rho ${RHO_APP_SOURCES})

target_link_libraries(rho PRIVATE
    rho_ui
    rho_core
)

# Install rules for packaging (DEB, RPM, NSIS, DMG, AppImage)
install(TARGETS rho RUNTIME DESTINATION bin)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/rho_worker DESTINATION share/rho)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/logo.png DESTINATION share/icons/hicolor/256x256/apps RENAME rho.png)
if(UNIX AND NOT APPLE)
    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/rho.desktop
        "[Desktop Entry]\nName=rho\nComment=Computational Chemistry Desktop Workspace\nExec=rho\nIcon=rho\nTerminal=false\nType=Application\nCategories=Science;Chemistry;\n")
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/rho.desktop DESTINATION share/applications)
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/runtime")
    install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/runtime DESTINATION lib/rho USE_SOURCE_PERMISSIONS)
endif()

if(WIN32)
    get_target_property(_qmake_exe Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin_dir "${_qmake_exe}" DIRECTORY)
    find_program(WINDEPLOYQT_EXE windeployqt6 HINTS "${_qt_bin_dir}")
    if(WINDEPLOYQT_EXE)
        install(CODE "
            execute_process(
                COMMAND \"${WINDEPLOYQT_EXE}\" --no-translations --no-compiler-runtime \"\${CMAKE_INSTALL_PREFIX}/bin/rho.exe\"
                RESULT_VARIABLE _wdq_res
            )
            if(NOT _wdq_res EQUAL 0)
                message(FATAL_ERROR \"windeployqt6 failed\")
            endif()
        ")
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/runtime/Library/bin/sqlite3.dll")
        install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/runtime/Library/bin/sqlite3.dll" DESTINATION bin)
    endif()
endif()

set(CPACK_PACKAGE_NAME "rho")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Cross-platform computational chemistry desktop application")
set(CPACK_PACKAGE_VENDOR "rho")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
endif()
set(CPACK_PACKAGE_EXECUTABLES "rho" "rho")
set(CPACK_CREATE_DESKTOP_LINKS "rho")
set(CPACK_NSIS_DISPLAY_NAME "rho (2027.0.0)")
set(CPACK_NSIS_COMPRESSOR "zlib")
set(CPACK_NSIS_MENU_LINKS "bin/rho.exe" "rho")
if(WIN32 AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/rho.ico")
    set(CPACK_NSIS_MUI_ICON "${CMAKE_CURRENT_SOURCE_DIR}/rho.ico")
    set(CPACK_NSIS_MUI_UNIICON "${CMAKE_CURRENT_SOURCE_DIR}/rho.ico")
endif()
include(CPack)

# Tests
enable_testing()

function(rho_add_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE rho_ui rho_core Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

rho_add_test(test_molecule tests/test_molecule.cpp)
rho_add_test(test_xyz tests/test_xyz.cpp)
rho_add_test(test_project tests/test_project.cpp)
rho_add_test(test_ui tests/test_ui.cpp)
rho_add_test(test_engines tests/test_engines.cpp)
rho_add_test(test_science tests/test_science.cpp)
