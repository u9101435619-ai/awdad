cmake_minimum_required(VERSION 3.20)
project(FortniteESP LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

if (WIN32)
    add_executable(fortnite_esp WIN32
        src/main.cpp
        src/memory.cpp
        src/esp.cpp
    )
else()
    add_executable(fortnite_esp
        src/main.cpp
        src/memory.cpp
        src/esp.cpp
    )
endif()

target_include_directories(fortnite_esp PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

if (WIN32)
    target_link_libraries(fortnite_esp PRIVATE user32 gdi32 dwmapi)
    target_compile_definitions(fortnite_esp PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
endif()
