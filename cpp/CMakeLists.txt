cmake_minimum_required(VERSION 3.16)
project(defectvis CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    add_compile_options(/W3 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -O2)
endif()

find_package(OpenCV REQUIRED)

# Static library (internal use)
add_library(defectvis_core STATIC
    src/classical_detector.cpp
    src/dimension_measure.cpp
)
target_include_directories(defectvis_core PUBLIC include)
target_link_libraries(defectvis_core PUBLIC ${OpenCV_LIBS})

# Shared library exposed via C ABI for C# P/Invoke
add_library(defectvis SHARED
    src/c_api.cpp
)
target_link_libraries(defectvis PRIVATE defectvis_core)
set_target_properties(defectvis PROPERTIES OUTPUT_NAME "defectvis")

# CLI executable for batch processing / benchmark
add_executable(defect_cli app/main.cpp)
target_link_libraries(defect_cli PRIVATE defectvis_core)

install(TARGETS defectvis RUNTIME DESTINATION bin LIBRARY DESTINATION lib)
install(TARGETS defect_cli RUNTIME DESTINATION bin)
