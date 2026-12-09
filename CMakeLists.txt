cmake_minimum_required(VERSION 3.22)
project(supermercado C)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

set(RAYLIB_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/raylib")
if(NOT EXISTS "${RAYLIB_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "Raylib is missing. Clone the project with submodules or run: "
        "git submodule update --init --recursive"
    )
endif()

add_subdirectory("${RAYLIB_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/raylib")

set(RAYGUI_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/raygui/src")
if(NOT EXISTS "${RAYGUI_INCLUDE_DIR}/raygui.h")
    message(FATAL_ERROR
        "Raygui is missing. Clone the project with submodules or run: "
        "git submodule update --init --recursive"
    )
endif()

add_executable(supermercado
    main.c
    fila.c
    mercado.c
    pilha.c
    lista.c
)

target_include_directories(supermercado PRIVATE "${RAYGUI_INCLUDE_DIR}")
target_link_libraries(supermercado PRIVATE raylib)

set_target_properties(supermercado PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

foreach(config DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    set_target_properties(supermercado PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${config} "${CMAKE_BINARY_DIR}/bin"
    )
endforeach()
