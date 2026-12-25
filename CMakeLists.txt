cmake_minimum_required(VERSION 3.24)

project(
    Spellwright
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)

include(FetchContent)

find_package(nlohmann_json CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)

# CommonLibSSE-NG supports SE 1.5.97, AE 1.6.x, and VR from a single DLL via Address Library
# BUILD_TESTS defaults to ON in CommonLibSSE-NG and requires Catch2, which this plugin does not use.
set(BUILD_TESTS OFF CACHE BOOL "Disable CommonLibSSE unit tests" FORCE)
FetchContent_Declare(
    CommonLibSSE
    GIT_REPOSITORY https://github.com/CharmedBaryon/CommonLibSSE-NG.git
    GIT_TAG        v3.7.0
)
FetchContent_MakeAvailable(CommonLibSSE)
include(${commonlibsse_SOURCE_DIR}/cmake/CommonLibSSE.cmake)

set(SOURCES
    src/main.cpp
    src/SpecLoader.cpp
    src/SpellBuilder.cpp
    src/CastVisualHook.cpp
    src/Serialization.cpp
    src/PapyrusBridge.cpp
)

set(HEADERS
    src/PCH.h
    src/SpecLoader.h
    src/SpellBuilder.h
    src/CastVisualHook.h
    src/Serialization.h
    src/PapyrusBridge.h
)

add_commonlibsse_plugin(
    ${PROJECT_NAME}
    AUTHOR "Jesse Curtis / Spellwright Team"
    SOURCES ${SOURCES} ${HEADERS}
)

target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_precompile_headers(${PROJECT_NAME} PRIVATE src/PCH.h)

target_link_libraries(
    ${PROJECT_NAME}
    PRIVATE
        nlohmann_json::nlohmann_json
        spdlog::spdlog
)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /permissive- /Zc:__cplusplus /utf-8)
endif()
