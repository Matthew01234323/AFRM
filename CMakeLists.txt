cmake_minimum_required(VERSION 3.20)
project(AFRM VERSION 0.7.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(afrm_core STATIC
    src/Aircraft.cpp
    src/FuelSystem.cpp
    src/FuelTank.cpp
    src/FlightPlan.cpp
    src/Route.cpp
    src/Weather.cpp
    src/FuelCalculator.cpp
    src/Fleet.cpp
    src/PlanForm.cpp
    src/PresetStore.cpp
)
target_include_directories(afrm_core PUBLIC include)
target_compile_options(afrm_core PUBLIC -Wall -Wextra -Wpedantic)

if(WIN32)
    add_executable(afrm WIN32 src/gui_main.cpp)
    target_link_libraries(afrm PRIVATE afrm_core user32 gdi32)
endif()

foreach(name unit_tests integration_tests form_tests preset_tests test_runner generate_cases make_graphs results_charts cpu_chart)
    add_executable(afrm_${name} tests/${name}.cpp)
    target_link_libraries(afrm_${name} PRIVATE afrm_core $<$<PLATFORM_ID:Windows>:psapi>)
endforeach()
