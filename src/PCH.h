#pragma once

// Precompiled header. It is force-included into every source file, including the
// plugin-info file that CMake generates, which uses the "..."sv string literal at
// global scope. CommonLib only enables those literals inside its own namespaces,
// so the using-directive below is required here.

#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>

using namespace std::literals;
