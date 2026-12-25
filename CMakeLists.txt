cmake_minimum_required(VERSION 3.25)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)
project(tool-common VERSION 0.1.0 LANGUAGES CXX DESCRIPTION "Shared GUI libraries for LU-Rebuilt tools")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Guard: disable options when consumed as subdirectory
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(TOOL_COMMON_IS_TOP_LEVEL ON)
else()
    set(TOOL_COMMON_IS_TOP_LEVEL OFF)
endif()

# qt_common — standalone, no lu_assets dependency
find_package(Qt6 COMPONENTS Widgets QUIET)
if(Qt6_FOUND)
    set(CMAKE_AUTOMOC ON)

    add_library(qt_common STATIC
        src/qt_common/file_browser.h
        src/qt_common/file_browser.cpp
        src/qt_common/appearance.h
        src/qt_common/appearance.cpp
    )
    target_link_libraries(qt_common PUBLIC Qt6::Widgets)
    target_compile_features(qt_common PUBLIC cxx_std_20)
    target_include_directories(qt_common PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/qt_common>
    )
    add_library(tool_common::qt_common ALIAS qt_common)

    if(TOOL_COMMON_IS_TOP_LEVEL)
        enable_testing()
        add_executable(appearance_tests tests/appearance_tests.cpp)
        target_link_libraries(appearance_tests PRIVATE qt_common)
        add_test(NAME appearance_tests COMMAND appearance_tests)
    endif()
else()
    message(STATUS "Skipping qt_common (Qt6 not found)")
endif()

# lu_widgets — Qt widgets that depend on lu_assets types (LDF table, Vec3/Quat editors)
if(Qt6_FOUND AND TARGET lu_assets)
    add_library(lu_widgets STATIC
        src/lu_widgets/ldf_table_widget.h src/lu_widgets/ldf_table_widget.cpp
        src/lu_widgets/float_spin_box.h src/lu_widgets/float_spin_box.cpp
        src/lu_widgets/vec_edit_widget.h src/lu_widgets/vec_edit_widget.cpp
    )
    target_link_libraries(lu_widgets PUBLIC Qt6::Widgets lu_assets)
    target_compile_features(lu_widgets PUBLIC cxx_std_20)
    target_include_directories(lu_widgets PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/lu_widgets>
    )
    add_library(tool_common::lu_widgets ALIAS lu_widgets)
else()
    message(STATUS "Skipping lu_widgets (Qt6 or lu_assets not found)")
endif()

# gl_viewport — standalone OpenGL viewport, no lu_assets dependency
find_package(Qt6 COMPONENTS Widgets OpenGLWidgets QUIET)
find_package(OpenGL QUIET)

if(Qt6_FOUND AND OpenGL_FOUND)
    add_library(gl_viewport STATIC
        src/gl_viewport/render_mesh.h
        src/gl_viewport/orbit_camera.h src/gl_viewport/orbit_camera.cpp
        src/gl_viewport/gl_viewport_widget.h src/gl_viewport/gl_viewport_widget.cpp
        src/gl_viewport/ray_pick.h src/gl_viewport/ray_pick.cpp
        src/gl_viewport/gl_helpers.h src/gl_viewport/gl_helpers.cpp
        src/gl_viewport/transform_math.h src/gl_viewport/transform_math.cpp
    )
    target_link_libraries(gl_viewport PUBLIC
        Qt6::Widgets
        Qt6::OpenGLWidgets
        OpenGL::GL
    )
    target_compile_features(gl_viewport PUBLIC cxx_std_20)
    target_include_directories(gl_viewport PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/gl_viewport>
    )
    add_library(tool_common::gl_viewport ALIAS gl_viewport)

    if(TOOL_COMMON_IS_TOP_LEVEL)
        add_executable(camera_tests tests/camera_tests.cpp)
        target_link_libraries(camera_tests PRIVATE gl_viewport)
        add_test(NAME camera_tests COMMAND camera_tests)
    endif()
else()
    message(STATUS "Skipping gl_viewport (Qt6 or OpenGL not found)")
endif()
