# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.20)
project(wxl-modern-wmo LANGUAGES CXX)

find_package(WarcraftXL 1.2 CONFIG REQUIRED)

file(GLOB_RECURSE WXL_MODERN_WMO_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
# The generated baselines are what the native copies started from and are tested against: not in the DLL.
list(FILTER WXL_MODERN_WMO_SRC EXCLUDE REGEX "/src/gen/")

# The readers alone (no client code): linked by the DLL and by the tests.
file(GLOB_RECURSE WXL_MODERN_WMO_FORMAT CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/format/*.cpp")
add_library(wxl-modern-wmo-format STATIC ${WXL_MODERN_WMO_FORMAT})
set_target_properties(wxl-modern-wmo-format PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
target_include_directories(wxl-modern-wmo-format PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(wxl-modern-wmo-format PUBLIC WarcraftXL::sdk)
list(REMOVE_ITEM WXL_MODERN_WMO_SRC ${WXL_MODERN_WMO_FORMAT})

wxl_add_extension(wxl-modern-wmo
    SOURCES ${WXL_MODERN_WMO_SRC}
    MANIFEST wxl.json
    SETTINGS src/native/NativeSettings.hpp
             src/lod/LodSettings.hpp
             src/draw/DrawSettings.hpp
             src/draw/DiagnosticsSettings.hpp
             src/draw/MapLightSettings.hpp
             src/occlusion/OcclusionSettings.hpp
             src/minimap/MinimapSettings.hpp
    LINK WarcraftXL::offsets wxl-modern-wmo-format)
target_include_directories(wxl-modern-wmo PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")

# Our map object programs: the HLSL of programs/ embedded as text (MapObjCommon.hlsl.hpp and the others, constants
# kMapObjCommonHlsl and the others) and compiled when the extension starts (src/draw/ProgramBuild.cpp). Every target that
# builds that file embeds them.
function(wxl_modern_wmo_embed_programs target)
    foreach(name Common Vertex Pixel)
        wxl_embed_text(${target} "MapObj${name}.hlsl.hpp" "kMapObj${name}Hlsl" "${PROJECT_SOURCE_DIR}/programs/MapObj${name}.hlsl")
    endforeach()
endfunction()
wxl_modern_wmo_embed_programs(wxl-modern-wmo)

enable_testing()
wxl_add_load_test(wxl-modern-wmo)
wxl_add_baseline_check(wxl-modern-wmo SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/src")
add_subdirectory(tests)
