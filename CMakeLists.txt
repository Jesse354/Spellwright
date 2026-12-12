cmake_minimum_required(VERSION 3.24)

# ---------------------------------------------------------------------------
# Edit these three lines. The plugin name becomes the DLL name and the log name.
# ---------------------------------------------------------------------------
set(PLUGIN_NAME    "Spellwright")
set(PLUGIN_AUTHOR  "CHANGE ME")
set(PLUGIN_VERSION "0.1.0")

project(${PLUGIN_NAME} VERSION ${PLUGIN_VERSION} LANGUAGES CXX)

if(NOT WIN32)
	message(FATAL_ERROR "This plugin only builds for Windows (MSVC).")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Static libraries, dynamic C runtime: the usual SKSE plugin setup.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

# CommonLibSSE-NG (alandtse fork, pinned by the git submodule) reads the format-5
# Address Library that Skyrim 1.7.x ships. The older colorglass vcpkg port cannot.
set(BUILD_TESTS OFF CACHE BOOL "Do not build CommonLib's own tests" FORCE)
add_subdirectory(lib/commonlibsse-ng CommonLibSSE EXCLUDE_FROM_ALL)

# add_commonlibsse_plugin() creates the DLL and generates the SKSE plugin
# declaration (Address Library, version independent, struct independent).
add_commonlibsse_plugin(${PROJECT_NAME}
	SOURCES
		src/main.cpp
		src/Persistence.cpp
		src/Slots.cpp
	NAME    "${PLUGIN_NAME}"
	AUTHOR  "${PLUGIN_AUTHOR}"
	VERSION "${PLUGIN_VERSION}"
)

# CommonLib's headers expect its precompiled header set. src/PCH.h includes them
# and enables the "..."sv literals that the generated plugin-info file needs.
target_precompile_headers(${PROJECT_NAME}
	PRIVATE
		src/PCH.h
)

# `cmake --install build --prefix dist/Data` produces a ready-to-copy Data folder.
install(TARGETS ${PROJECT_NAME}
	RUNTIME DESTINATION SKSE/Plugins
	LIBRARY DESTINATION SKSE/Plugins
)
