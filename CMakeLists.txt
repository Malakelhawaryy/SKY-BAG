cmake_minimum_required(VERSION 3.20)
project(SkyBag VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Core library containing all 5 design patterns (Factory, Strategy, Decorator, Observer, Singleton)
add_library(skybag_core STATIC
    src/core/Bag.cpp
    src/core/BagFactory.cpp
    src/core/BagDecorator.cpp
    src/core/RoutingStrategy.cpp
    src/core/Observer.cpp
    src/core/BaggageControlSystem.cpp
)

target_include_directories(skybag_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(MSVC)
    target_compile_options(skybag_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(skybag_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Console application
add_executable(SkyBagCLI
    src/cli/main_cli.cpp
)
target_link_libraries(SkyBagCLI PRIVATE skybag_core)
if(MSVC)
    target_compile_options(SkyBagCLI PRIVATE /W4 /utf-8)
endif()

# Embedded C++ Web Server serving the interactive animated Web App GUI
if(WIN32)
    add_executable(SkyBagWebServer
        src/web/main_web.cpp
        src/web/WebServer.cpp
    )
    target_link_libraries(SkyBagWebServer PRIVATE
        skybag_core
        ws2_32
        shell32
    )
    target_compile_definitions(SkyBagWebServer PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    if(MSVC)
        target_compile_options(SkyBagWebServer PRIVATE /W4 /utf-8)
    endif()
endif()
