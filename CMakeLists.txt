cmake_minimum_required(VERSION 3.21)
project(Networked2DGameEngine VERSION 1.0.0 LANGUAGES CXX)

include(CTest)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(engine_spatial INTERFACE)
target_include_directories(engine_spatial INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/engine/include")

add_executable(spatial_grid_tests tests/cpp/spatial_grid_test.cpp)
target_link_libraries(spatial_grid_tests PRIVATE engine_spatial)

add_executable(spatial_grid_demo examples/spatial_grid_demo.cpp)
target_link_libraries(spatial_grid_demo PRIVATE engine_spatial)
if(BUILD_TESTING)
    add_test(NAME spatial_grid_tests COMMAND spatial_grid_tests)
endif()

if(WIN32)
    include(FetchContent)
    FetchContent_Declare(imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG v1.91.9b
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(imgui)

    find_package(OpenGL REQUIRED)

    set(SDL3_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/libraries/SDL3")
    if(NOT EXISTS "${SDL3_ROOT}/lib/libSDL3.dll.a")
        message(FATAL_ERROR "Bundled SDL3 MinGW import library is missing: ${SDL3_ROOT}/lib/libSDL3.dll.a")
    endif()
    add_library(SDL3::SDL3 SHARED IMPORTED GLOBAL)
    set_target_properties(SDL3::SDL3 PROPERTIES
        IMPORTED_IMPLIB "${SDL3_ROOT}/lib/libSDL3.dll.a"
        IMPORTED_LOCATION "${SDL3_ROOT}/lib/SDL3.dll"
        INTERFACE_INCLUDE_DIRECTORIES "${SDL3_ROOT}/include")

    set(IMGUI_SOURCES
        "${imgui_SOURCE_DIR}/imgui.cpp"
        "${imgui_SOURCE_DIR}/imgui_draw.cpp"
        "${imgui_SOURCE_DIR}/imgui_tables.cpp"
        "${imgui_SOURCE_DIR}/imgui_widgets.cpp"
        "${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp"
        "${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp")

    add_library(imgui STATIC ${IMGUI_SOURCES})
    target_include_directories(imgui PUBLIC "${imgui_SOURCE_DIR}" "${imgui_SOURCE_DIR}/backends")
    target_link_libraries(imgui PUBLIC SDL3::SDL3)

    add_library(engine STATIC
        engine/src/animation/animation.cpp
        engine/src/assets/asset_manager.cpp
        engine/src/core/game_context.cpp
        engine/src/networking/network_manager.cpp
        engine/src/rendering/renderer.cpp
        engine/src/rendering/ui.cpp
        engine/src/world/camera.cpp
        engine/src/world/player.cpp
        engine/src/world/world.cpp)
    target_include_directories(engine PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/engine/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/libraries/json")
    target_link_libraries(engine PUBLIC SDL3::SDL3 imgui OpenGL::GL ws2_32)
    add_executable(networked_2d_game game/src/main.cpp)
    target_link_libraries(networked_2d_game PRIVATE engine)
    target_compile_options(engine PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(networked_2d_game PRIVATE -Wall -Wextra -Wpedantic)

    add_custom_command(TARGET networked_2d_game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/config"
            "$<TARGET_FILE_DIR:networked_2d_game>/config")
    add_custom_command(TARGET networked_2d_game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:networked_2d_game>/assets")
    add_custom_command(TARGET networked_2d_game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SDL3_ROOT}/lib/SDL3.dll"
            "$<TARGET_FILE_DIR:networked_2d_game>/SDL3.dll")
else()
    message(STATUS "The original desktop client currently targets Windows/WinSock. Portable spatial tests are enabled on this platform.")
endif()
