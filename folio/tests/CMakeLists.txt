# Added by Folio, 2026-12-19. Build this directory to run the native traversal check.
cmake_minimum_required(VERSION 3.15)
project(FolioTraversalChecks LANGUAGES C CXX)
enable_testing()

# Use Verovio's source list and the same headers and build flags on both sides.
set(BUILD_AS_LIBRARY ON)
add_subdirectory(../../cmake verovio EXCLUDE_FROM_ALL)
add_executable(search-check search-check.cpp)
target_compile_features(search-check PRIVATE cxx_std_20)
target_link_libraries(search-check PRIVATE verovio)
target_include_directories(search-check PRIVATE $<TARGET_PROPERTY:verovio,INCLUDE_DIRECTORIES>)
target_compile_definitions(search-check PRIVATE $<TARGET_PROPERTY:verovio,COMPILE_DEFINITIONS>)
add_test(NAME search-check COMMAND search-check)
