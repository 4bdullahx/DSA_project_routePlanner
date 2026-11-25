cmake_minimum_required(VERSION 3.19)

# The project is named after the GUI target so Qt Creator treats it as the main program.
project(lahoreplanner VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# core: plain C++ library (no Qt). Shared by the GUI, the console and the tests.
# ---------------------------------------------------------------------------
set(CORE_SOURCES
    core/DynArray.h core/LinkedList.h core/Stack.h core/Queue.h
    core/MinHeap.h core/MinHeap.cpp
    core/AVLTree.h core/AVLTree.cpp
    core/TextUtils.h core/TextUtils.cpp
    core/Place.h core/Place.cpp
    core/CityMap.h core/CityMap.cpp
    core/Dijkstra.h core/Dijkstra.cpp
    core/NearbyGraph.h core/NearbyGraph.cpp
    core/FuelModel.h core/FuelModel.cpp
    core/StopSelection.h core/StopSelection.cpp
    core/RoutePlanner.h core/RoutePlanner.cpp
    core/Sorting.h core/Sorting.cpp
    core/Searching.h core/Searching.cpp
    core/Benchmark.h core/Benchmark.cpp
    core/Report.h core/Report.cpp
)
add_library(lahore_core STATIC ${CORE_SOURCES})
target_include_directories(lahore_core PUBLIC core)
# Fallback location of the map file if it is not found next to the program.
target_compile_definitions(lahore_core PRIVATE LAHORE_MAP_FILE="${CMAKE_CURRENT_SOURCE_DIR}/data/lahore_map.txt")
if(MSVC)
    target_compile_options(lahore_core PRIVATE /W4)
else()
    target_compile_options(lahore_core PRIVATE -Wall -Wextra)
endif()

# Copy the map next to the programs (build/data/lahore_map.txt). Re-copied when it changes.
configure_file(data/lahore_map.txt ${CMAKE_CURRENT_BINARY_DIR}/data/lahore_map.txt COPYONLY)

# ---------------------------------------------------------------------------
# lahoreplanner: Qt 6 Widgets GUI. DEFINED FIRST and marked "qtc_runnable" so it is
# the default run target in Qt Creator (Qt Creator only auto-creates run
# configurations for targets in the qtc_runnable folder when any exist).
# ---------------------------------------------------------------------------
find_package(Qt6 6.5 COMPONENTS Widgets)
if(Qt6_FOUND)
    qt_add_executable(lahoreplanner
        gui/main.cpp
        gui/MainWindow.h gui/MainWindow.cpp
        gui/MapWidget.h gui/MapWidget.cpp
    )
    set_target_properties(lahoreplanner PROPERTIES
        AUTOMOC ON
        WIN32_EXECUTABLE ON
        FOLDER "qtc_runnable"
    )
    target_link_libraries(lahoreplanner PRIVATE lahore_core Qt6::Widgets)
    set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT lahoreplanner)
else()
    message(WARNING "Qt 6 Widgets not found: building only lahoreplanner_console and core_tests.")
endif()

# ---------------------------------------------------------------------------
# lahoreplanner_console: text menu (no Qt).
# ---------------------------------------------------------------------------
add_executable(lahoreplanner_console
    console/main.cpp
    console/ConsoleMenu.h console/ConsoleMenu.cpp
)
target_link_libraries(lahoreplanner_console PRIVATE lahore_core)

# ---------------------------------------------------------------------------
# core_tests: plain console tests for core/ (no framework). Run directly or with ctest.
# ---------------------------------------------------------------------------
add_executable(core_tests tests/core_tests.cpp)
target_link_libraries(core_tests PRIVATE lahore_core)

# MinGW: put the C++ runtime inside the two console programs so they also run from a plain
# terminal where another libstdc++-6.dll (from Git, MSYS2, ...) may come first on PATH.
# (The GUI keeps the shared runtime because the Qt DLLs use it too.)
if(MINGW)
    target_link_options(lahoreplanner_console PRIVATE -static)
    target_link_options(core_tests PRIVATE -static)
endif()

enable_testing()
add_test(NAME core_tests COMMAND core_tests ${CMAKE_CURRENT_SOURCE_DIR}/data/lahore_map.txt)
