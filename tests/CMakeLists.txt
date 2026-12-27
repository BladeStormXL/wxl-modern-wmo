# SPDX-License-Identifier: GPL-3.0-or-later
# ctest: the readers on made-up files, over a corpus of real ones (WXL_CORPUS_DIR, skipped without), and the native
# functions against Wow.exe's own (WXL_WOW_EXE, skipped without; WXL_STOCK_WMO adds every stock file).

wxl_add_unit_test(wxl-modern-wmo-readers SOURCES FormatTest.cpp LINK wxl-modern-wmo-format)
# The LOD level rule, device-free.
wxl_add_unit_test(wxl-modern-wmo-lod-select SOURCES LodSelectTest.cpp "${PROJECT_SOURCE_DIR}/src/lod/Select.cpp"
                  "${PROJECT_SOURCE_DIR}/src/lod/Fade.cpp" INCLUDE "${PROJECT_SOURCE_DIR}/src")
# The shadow pass's runs of batches drawn as one, device-free.
wxl_add_unit_test(wxl-modern-wmo-shadow-merge SOURCES ShadowMergeTest.cpp INCLUDE "${PROJECT_SOURCE_DIR}/src")
# A batch's own box from the vertices it draws (newer batches carry none), device-free.
# A group's blended batches drawn after its others, device-free.
wxl_add_unit_test(wxl-modern-wmo-blend-order SOURCES BlendOrderTest.cpp INCLUDE "${PROJECT_SOURCE_DIR}/src")
# A group's map lights from wxl.maplight, device-free, against a fake table: the rows placed in the group's space and kept while
# the service's Generation and ColourStamp stay.
wxl_add_unit_test(wxl-modern-wmo-map-light-rows SOURCES MapLightRowsTest.cpp "${PROJECT_SOURCE_DIR}/src/draw/MapLightRows.cpp"
                  INCLUDE "${PROJECT_SOURCE_DIR}/src" LINK WarcraftXL::sdk)
# Split groups (a parent and children without portals), on Floodgate's dam: the families and the viewer's starts.
wxl_add_unit_test(wxl-modern-wmo-split-groups SOURCES SplitGroupsTest.cpp "${PROJECT_SOURCE_DIR}/src/bind/SplitGroups.cpp"
                  INCLUDE "${PROJECT_SOURCE_DIR}/src" LINK WarcraftXL::sdk)

# Our map object programs: the families, the container's form of a compiled program, the cache on disk, and every program
# compiled through the SDK's helper (skipped without d3dcompiler_47.dll).
wxl_add_unit_test(wxl-modern-wmo-programs SOURCES ProgramsTest.cpp
                  "${PROJECT_SOURCE_DIR}/src/draw/ProgramBuild.cpp" "${PROJECT_SOURCE_DIR}/src/draw/ProgramCache.cpp"
                  "${PROJECT_SOURCE_DIR}/src/draw/ProgramCode.cpp" "${PROJECT_SOURCE_DIR}/src/draw/ProgramFamilies.cpp"
                  INCLUDE "${PROJECT_SOURCE_DIR}/src" LINK WarcraftXL::sdk)
wxl_modern_wmo_embed_programs(wxl-modern-wmo-programs)
set_tests_properties(wxl-modern-wmo-programs PROPERTIES SKIP_RETURN_CODE 77)

add_executable(wxl-modern-wmo-corpus CorpusCoverage.cpp)
set_target_properties(wxl-modern-wmo-corpus PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
target_compile_definitions(wxl-modern-wmo-corpus PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_link_libraries(wxl-modern-wmo-corpus PRIVATE wxl-modern-wmo-format)
set(WXL_CORPUS_DIR "$ENV{WXL_CORPUS_DIR}" CACHE STRING "Folders of map object files (';' between them) for the corpus test")
add_test(NAME wxl-modern-wmo-corpus COMMAND wxl-modern-wmo-corpus "${WXL_CORPUS_DIR}")
set_tests_properties(wxl-modern-wmo-corpus PROPERTIES SKIP_RETURN_CODE 77 LABELS corpus)

set(WXL_STOCK_WMO "$ENV{WXL_STOCK_WMO}" CACHE PATH "A folder of the client's own map object files for the stock test")
# The native functions beside Wow.exe's own, and Wow.exe's BSP ray query over what they fill (skipped without
# $WXL_WOW_EXE; WXL_STOCK_WMO adds every stock file).
file(GLOB WXL_MODERN_WMO_NATIVE CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/src/native/*.cpp" "${PROJECT_SOURCE_DIR}/src/bind/*.cpp"
     "${PROJECT_SOURCE_DIR}/src/draw/*.cpp" "${PROJECT_SOURCE_DIR}/src/lod/*.cpp" "${PROJECT_SOURCE_DIR}/src/building/*.cpp")
list(FILTER WXL_MODERN_WMO_NATIVE EXCLUDE REGEX "/Install(Draw|Traversal)?.cpp$")
wxl_add_stock_test(wxl-modern-wmo-native SOURCES NativeStockTest.cpp BuildingRealRules.cpp ${WXL_MODERN_WMO_NATIVE}
                   LINK WarcraftXL::sdk)
target_include_directories(wxl-modern-wmo-native PRIVATE "${PROJECT_SOURCE_DIR}/src")
wxl_modern_wmo_embed_programs(wxl-modern-wmo-native)
set_tests_properties(wxl-modern-wmo-native PROPERTIES ENVIRONMENT "WXL_STOCK_WMO=${WXL_STOCK_WMO}")
# Every root of a corpus and its groups through the native load and Wow.exe's BSP ray query (WXL_CORPUS_DIR, and
# WXL_LISTFILE for names by FileDataID; skipped without).
wxl_add_stock_test(wxl-modern-wmo-retail-corpus SOURCES RetailCorpus.cpp ${WXL_MODERN_WMO_NATIVE}
                   LINK WarcraftXL::sdk wxl-modern-wmo-format)
target_include_directories(wxl-modern-wmo-retail-corpus PRIVATE "${PROJECT_SOURCE_DIR}/src")
wxl_modern_wmo_embed_programs(wxl-modern-wmo-retail-corpus)
set(WXL_LISTFILE "$ENV{WXL_LISTFILE}" CACHE FILEPATH "A listfile (id;path) naming the corpus' files by FileDataID")
set(WXL_CORPUS_FILES "$ENV{WXL_CORPUS_FILES}" CACHE STRING "Folders whose files the client also sees (textures, models), ';' between them")
# A list of folders keeps its ';' inside the one variable (ENVIRONMENT splits on unescaped ones).
string(REPLACE ";" "\\;" WXL_CORPUS_DIRS "${WXL_CORPUS_DIR}")
string(REPLACE ";" "\\;" WXL_CORPUS_FILE_DIRS "${WXL_CORPUS_FILES}")
set_tests_properties(wxl-modern-wmo-retail-corpus PROPERTIES LABELS corpus
                     ENVIRONMENT "WXL_CORPUS_DIR=${WXL_CORPUS_DIRS};WXL_LISTFILE=${WXL_LISTFILE};WXL_CORPUS_FILES=${WXL_CORPUS_FILE_DIRS}")

# The classic path's interior, exterior and colour draws and the unified draw beside Wow.exe's own, a newer root's batches
# drawn through the client's stock families and by our programs (compiled by the test; that part skipped without
# d3dcompiler_47.dll), and the outdoor gate's rule over stock groups (skipped without $WXL_WOW_EXE; WXL_STOCK_WMO adds every
# stock group).
wxl_add_stock_test(wxl-modern-wmo-draw SOURCES DrawTest.cpp ${WXL_MODERN_WMO_NATIVE}
                   LINK WarcraftXL::sdk)
target_include_directories(wxl-modern-wmo-draw PRIVATE "${PROJECT_SOURCE_DIR}/src")
wxl_modern_wmo_embed_programs(wxl-modern-wmo-draw)
set_tests_properties(wxl-modern-wmo-draw PROPERTIES ENVIRONMENT "WXL_STOCK_WMO=${WXL_STOCK_WMO}")

# A placement's scale on its instance through Wow.exe's own matrix, ray, prepare and doodad code (skipped without
# $WXL_WOW_EXE).
wxl_add_stock_test(wxl-modern-wmo-placement-scale SOURCES PlacementScaleTest.cpp "${PROJECT_SOURCE_DIR}/src/bind/Placement.cpp"
                   LINK WarcraftXL::sdk)
target_include_directories(wxl-modern-wmo-placement-scale PRIVATE "${PROJECT_SOURCE_DIR}/src")

# The horizon budget this extension sets on the scene's table in a fake core, and the terrain extension beside it reading it
# (WXL_ADT_DLL: its built DLL; skipped without).
wxl_add_unit_test(wxl-modern-wmo-horizon-budget SOURCES HorizonBudgetTest.cpp INCLUDE "${PROJECT_SOURCE_DIR}/src" "${_WXL_FAKE_HOST_DIR}"
                  ARGS "$<TARGET_FILE:wxl-modern-wmo>")
add_dependencies(wxl-modern-wmo-horizon-budget wxl-modern-wmo)
set(WXL_ADT_DLL "$ENV{WXL_ADT_DLL}" CACHE FILEPATH "The terrain extension's DLL for the horizon budget pair")
set_tests_properties(wxl-modern-wmo-horizon-budget PROPERTIES ENVIRONMENT "WXL_ADT_DLL=${WXL_ADT_DLL}")

# Real level groups (_lodN.wmo) of an exported folder with their roots: materials, textures named by the listfile through the
# SDK's FileDataID index, lighting inputs (WXL_DEPLOYMENT_DIR: the folder holding world\wmo; WXL_LISTFILE: the listfile of that
# content; skipped without the folder, the texture checks left out without the listfile).
add_executable(wxl-modern-wmo-lod-deployment LodDeployment.cpp)
set_target_properties(wxl-modern-wmo-lod-deployment PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
target_compile_definitions(wxl-modern-wmo-lod-deployment PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_link_libraries(wxl-modern-wmo-lod-deployment PRIVATE WarcraftXL::sdk)
set(WXL_DEPLOYMENT_DIR "$ENV{WXL_DEPLOYMENT_DIR}" CACHE PATH "An exported content folder (holding world/wmo) for the level group test")
add_test(NAME wxl-modern-wmo-lod-deployment COMMAND wxl-modern-wmo-lod-deployment "${WXL_DEPLOYMENT_DIR}" "${WXL_LISTFILE}")
set_tests_properties(wxl-modern-wmo-lod-deployment PROPERTIES SKIP_RETURN_CODE 77 LABELS corpus)

# The materials of an exported folder's roots: every shader id has a draw path, every texture slot they set resolves
# (unresolved ones are listed; WXL_STRICT_TEXTURES=ON makes them fail: an export defect). Needs Python.
find_program(WXL_PYTHON NAMES python python3)
if(WXL_PYTHON AND WXL_DEPLOYMENT_DIR AND WXL_LISTFILE)
    set(WXL_STRICT_TEXTURES OFF CACHE BOOL "Fail the inventory test on textures the export left unresolved")
    add_test(NAME wxl-modern-wmo-inventory
             COMMAND "${WXL_PYTHON}" -I "${PROJECT_SOURCE_DIR}/tools/audit/textures.py" "${WXL_DEPLOYMENT_DIR}" "${WXL_LISTFILE}"
                     $<IF:$<BOOL:${WXL_STRICT_TEXTURES}>,strict,lenient>)
    set_tests_properties(wxl-modern-wmo-inventory PROPERTIES LABELS corpus)
endif()

# The z-fighting decals of a warehouse floor are blended batches the decal depth bias covers (needs Python; skipped without the
# content).
if(WXL_PYTHON AND WXL_DEPLOYMENT_DIR)
    add_test(NAME wxl-modern-wmo-decal-bias
             COMMAND "${WXL_PYTHON}" -I "${CMAKE_CURRENT_SOURCE_DIR}/decal_check.py" "${WXL_DEPLOYMENT_DIR}")
    set_tests_properties(wxl-modern-wmo-decal-bias PROPERTIES SKIP_RETURN_CODE 77 LABELS corpus)
endif()

# The batches drawn with a depth bias (draw/Decals.hpp): made-up geometry, and the warehouse's groups of a content folder (the
# bias must reach no batch that does not lie on another's surface; skipped on the made-up part alone passing without the folder).
wxl_add_unit_test(wxl-modern-wmo-decals SOURCES DecalTest.cpp "${PROJECT_SOURCE_DIR}/src/draw/Decals.cpp"
                  INCLUDE "${PROJECT_SOURCE_DIR}/src" ARGS "${WXL_DEPLOYMENT_DIR}")
set_tests_properties(wxl-modern-wmo-decals PROPERTIES SKIP_RETURN_CODE 77)

# The four-layer shader's layers whose coordinate hardly moves (the blocky pale door frames): found in the goblin buildings
# (needs Python; skipped without the content and its listfile).
if(WXL_PYTHON AND WXL_DEPLOYMENT_DIR AND WXL_LISTFILE)
    add_test(NAME wxl-modern-wmo-layer-uv
             COMMAND "${WXL_PYTHON}" -I "${CMAKE_CURRENT_SOURCE_DIR}/layer_uv_check.py" "${WXL_DEPLOYMENT_DIR}" "${WXL_LISTFILE}")
    set_tests_properties(wxl-modern-wmo-layer-uv PROPERTIES SKIP_RETURN_CODE 77 LABELS corpus)
endif()

# What a renderer that draws the buildings from their files is told (wxl.gxbuilding), through the native loads with Wow.exe's own
# changes of the files' memory (skipped without $WXL_WOW_EXE). The answers are the header's rules; with WXL_GXBUILDING_SOURCES (a
# renderer's protocol folder, holding include and src, then the include folder of its transport) its own checks are asked beside.
set(WXL_GXBUILDING_SOURCES "$ENV{WXL_GXBUILDING_SOURCES}" CACHE STRING "A renderer's wxl.gxbuilding checks: protocol folder;transport include folder")
function(wxl_modern_wmo_building_rules target)
    target_include_directories(${target} PRIVATE "${PROJECT_SOURCE_DIR}/src")
    wxl_modern_wmo_embed_programs(${target})
    if(WXL_GXBUILDING_SOURCES)
        list(GET WXL_GXBUILDING_SOURCES 0 protocol)
        list(GET WXL_GXBUILDING_SOURCES 1 transport)
        target_sources(${target} PRIVATE "${protocol}/src/building/Caller.cpp" "${protocol}/src/building/Messages.cpp"
                                         "${protocol}/src/building/Told.cpp" "${protocol}/src/ground/Messages.cpp")
        target_include_directories(${target} PRIVATE "${protocol}/include" "${protocol}/src" "${transport}")
        target_compile_definitions(${target} PRIVATE WXL_GXBUILDING_SOURCES)
    endif()
endfunction()
wxl_add_stock_test(wxl-modern-wmo-building SOURCES BuildingTest.cpp BuildingRealRules.cpp ${WXL_MODERN_WMO_NATIVE} LINK WarcraftXL::sdk)
wxl_modern_wmo_building_rules(wxl-modern-wmo-building)
# Those the renderer draws left out of the client's pass: Wow.exe's own pass and draw of a group, hooked as the installer does.
wxl_add_stock_test(wxl-modern-wmo-building-draw SOURCES BuildingDrawTest.cpp BuildingRealRules.cpp ${WXL_MODERN_WMO_NATIVE}
                   "${PROJECT_SOURCE_DIR}/src/native/InstallDraw.cpp" LINK WarcraftXL::sdk)
wxl_modern_wmo_building_rules(wxl-modern-wmo-building-draw)
# The same over every root of a corpus (WXL_CORPUS_DIR and WXL_LISTFILE; skipped without them).
wxl_add_stock_test(wxl-modern-wmo-building-corpus SOURCES BuildingCorpus.cpp BuildingRealRules.cpp ${WXL_MODERN_WMO_NATIVE} LINK WarcraftXL::sdk)
wxl_modern_wmo_building_rules(wxl-modern-wmo-building-corpus)
set_tests_properties(wxl-modern-wmo-building-corpus PROPERTIES LABELS corpus
                     ENVIRONMENT "WXL_CORPUS_DIR=${WXL_CORPUS_DIRS};WXL_LISTFILE=${WXL_LISTFILE}")
# The buildings' lamps told to a renderer that lights with them (wxl.gxlamps), over made-up files read by the native loads (skipped
# without $WXL_WOW_EXE), and over houses of a content folder (WXL_DEPLOYMENT_DIR; that part skipped without it).
wxl_add_stock_test(wxl-modern-wmo-lamps SOURCES LampsTest.cpp ${WXL_MODERN_WMO_NATIVE} LINK WarcraftXL::sdk)
target_include_directories(wxl-modern-wmo-lamps PRIVATE "${PROJECT_SOURCE_DIR}/src")
wxl_modern_wmo_embed_programs(wxl-modern-wmo-lamps)
set_tests_properties(wxl-modern-wmo-lamps PROPERTIES ENVIRONMENT "WXL_DEPLOYMENT_DIR=${WXL_DEPLOYMENT_DIR}")
