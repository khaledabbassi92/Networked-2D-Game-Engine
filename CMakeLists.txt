cmake_minimum_required(VERSION 3.20)
project(Networked2DGameEngine VERSION 1.0.0 LANGUAGES CXX)

option(ENGINE_BUILD_GAME "Build the SDL3/OpenGL game client (Windows MinGW bundle)" OFF)
option(ENGINE_BUILD_SPATIAL_DEMO "Build the spatial partitioning demo" ON)
option(ENGINE_ENABLE_WARNINGS "Enable strict compiler warnings" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(ENGINE_ENABLE_WARNINGS)
    if(MSVC)
        add_compile_options(/W4 /permissive-)
    else()
        add_compile_options(-Wall -Wextra -Wpedantic)
    endif()
endif()

if(ENGINE_BUILD_SPATIAL_DEMO)
    add_executable(spatial_demo tools/spatial.cpp)
    target_include_directories(spatial_demo PRIVATE engine/include)
endif()

if(ENGINE_BUILD_GAME)
    if(NOT WIN32 OR NOT MINGW)
        message(FATAL_ERROR "The bundled SDL3 import library and current networking backend target Windows MinGW. Use the MSYS2 MinGW64 toolchain.")
    endif()

    find_package(OpenGL REQUIRED)
    set(SDL_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/libraries/SDL3")
    set(SDL_IMPORT_LIB "${SDL_ROOT}/lib/libSDL3.dll.a")
    if(NOT EXISTS "${SDL_IMPORT_LIB}")
        message(FATAL_ERROR "Missing bundled SDL3 MinGW import library: ${SDL_IMPORT_LIB}")
    endif()

    add_library(SDL3::SDL3 SHARED IMPORTED GLOBAL)
    set_target_properties(SDL3::SDL3 PROPERTIES
        IMPORTED_IMPLIB "${SDL_IMPORT_LIB}"
        IMPORTED_LOCATION "${SDL_ROOT}/lib/SDL3.dll"
        INTERFACE_INCLUDE_DIRECTORIES "${SDL_ROOT}/include"
    )

    include(FetchContent)
    FetchContent_Declare(imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG v1.91.9b
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(imgui)

    add_library(imgui STATIC
        "${imgui_SOURCE_DIR}/imgui.cpp"
        "${imgui_SOURCE_DIR}/imgui_draw.cpp"
        "${imgui_SOURCE_DIR}/imgui_tables.cpp"
        "${imgui_SOURCE_DIR}/imgui_widgets.cpp"
        "${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp"
        "${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp"
    )
    target_include_directories(imgui PUBLIC "${imgui_SOURCE_DIR}" "${imgui_SOURCE_DIR}/backends")
    target_link_libraries(imgui PUBLIC SDL3::SDL3 OpenGL::GL)

    file(GLOB GAME_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/game/*.cpp")
    add_executable(game_client ${GAME_SOURCES})
    target_include_directories(game_client PRIVATE
        game
        libraries/json
        "${imgui_SOURCE_DIR}"
        "${imgui_SOURCE_DIR}/backends"
    )
    target_link_libraries(game_client PRIVATE SDL3::SDL3 imgui OpenGL::GL ws2_32)
    add_custom_command(TARGET game_client POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SDL_ROOT}/lib/SDL3.dll"
            "$<TARGET_FILE_DIR:game_client>/SDL3.dll"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:game_client>/assets"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/animations.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/worldstaticassets.json"
            "$<TARGET_FILE_DIR:game_client>"
    )
endif()

enable_testing()
if(ENGINE_BUILD_SPATIAL_DEMO)
    add_executable(spatial_tests tests/cpp/spatial_tests.cpp)
    target_include_directories(spatial_tests PRIVATE engine/include)
    add_test(NAME spatial_unit_tests COMMAND spatial_tests)
endif()
