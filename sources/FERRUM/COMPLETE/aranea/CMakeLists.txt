cmake_minimum_required(VERSION 3.21)
project(AraneaWeaver LANGUAGES CXX C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../CORE/cmake/armistice_source_config.cmake")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

option(ARANEA_STATIC "Build with static Qt6" OFF)

if(ARANEA_STATIC)
    armistice_select_qt(TRUE)
    set(QT_SKIP_AUTO_PLUGIN_INCLUSION TRUE)
else()
    armistice_select_qt(FALSE)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets OpenGL OpenGLWidgets)
armistice_capture_qt_prefix()

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../CORE ${CMAKE_BINARY_DIR}/armistice_core)

set(ARANEA_SOURCES
    src/main.cpp
    src/weaver_studio.cpp
    src/web_canvas.cpp
    src/web_builder.cpp
    src/spider_glyph.cpp
)

include(${CMAKE_CURRENT_SOURCE_DIR}/../../CORE/cmake/armistice_app_icon.cmake)
armistice_app_icon(aranea ARANEA_RC)
add_executable(aranea WIN32 ${ARANEA_SOURCES} ${ARANEA_RC})

target_include_directories(aranea PRIVATE
    src
    ${CMAKE_CURRENT_SOURCE_DIR}/../../CORE/include
)

if(ARANEA_STATIC)
    target_compile_definitions(aranea PRIVATE QT_STATICPLUGIN)

    target_link_libraries(aranea PRIVATE
        armistice_core
        Qt6::OpenGL Qt6::OpenGLWidgets
        opengl32 dwmapi
    )

    set_property(TARGET aranea PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded")
    set_property(TARGET armistice_core PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded")
    set_property(TARGET armistice_engine PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded")

    set(QTS "${ARMISTICE_QT_ROOT}")
    target_link_options(aranea PRIVATE
        /WHOLEARCHIVE:${QTS}/plugins/platforms/qwindows.lib
        /WHOLEARCHIVE:${QTS}/plugins/styles/qmodernwindowsstyle.lib
        /WHOLEARCHIVE:${QTS}/plugins/imageformats/qico.lib
    )
    target_link_libraries(aranea PRIVATE
        ${QTS}/plugins/platforms/qwindows.lib
        ${QTS}/plugins/styles/qmodernwindowsstyle.lib
        ${QTS}/plugins/imageformats/qico.lib
        ${QTS}/lib/Qt6BundledFreetype.lib
        ${QTS}/lib/Qt6BundledHarfbuzz.lib
        ${QTS}/lib/Qt6BundledLibpng.lib
        ${QTS}/lib/Qt6BundledZLIB.lib
        ${QTS}/lib/Qt6BundledPcre2.lib
        winspool uxtheme imm32 winmm d3d11 dxgi dxguid dwrite mscms
        uiautomationcore shcore shlwapi setupapi d3d9 wtsapi32
    )
else()
    target_link_libraries(aranea PRIVATE
        armistice_core
        Qt6::OpenGL Qt6::OpenGLWidgets
        opengl32 dwmapi
    )
endif()

target_compile_definitions(aranea PRIVATE NOMINMAX)

target_compile_options(aranea PRIVATE
    /Zc:__cplusplus /permissive- /W3 /utf-8 /O2 /fp:fast
)

# --- Test executable ---
include(CTest)
option(ARANEA_BUILD_TEST "Build test harness" ${BUILD_TESTING})
if(ARANEA_BUILD_TEST)
    add_executable(aranea_test
        src/test_families.cpp
        src/web_builder.cpp
    )
    target_include_directories(aranea_test PRIVATE
        src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../CORE/include
    )
    target_link_libraries(aranea_test PRIVATE
        armistice_core
        Qt6::Core Qt6::Gui Qt6::Widgets
        dwmapi
    )
    target_compile_definitions(aranea_test PRIVATE NOMINMAX)
    target_compile_options(aranea_test PRIVATE
        /Zc:__cplusplus /permissive- /W3 /utf-8 /O2 /fp:fast
    )
    if(ARANEA_STATIC)
        set_property(TARGET aranea_test PROPERTY
                     MSVC_RUNTIME_LIBRARY "MultiThreaded")
    endif()

    add_test(NAME aranea.web_families
             COMMAND $<TARGET_FILE:aranea_test> --no-render)
    set_tests_properties(aranea.web_families PROPERTIES
        TIMEOUT 120
        LABELS "product;geometry"
    )
    if(NOT ARANEA_STATIC)
        set_tests_properties(aranea.web_families PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${ARMISTICE_QT_ROOT}/plugins"
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${ARMISTICE_QT_ROOT}/bin"
        )
    endif()
endif()
