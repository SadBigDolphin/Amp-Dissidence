cmake_minimum_required(VERSION 3.22)
project(DissidenceProject VERSION 0.1.0 LANGUAGES C CXX)

set(JUCE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JUCE" CACHE PATH "Path to a JUCE source checkout")
if(EXISTS "${JUCE_SOURCE_DIR}/CMakeLists.txt")
    add_subdirectory("${JUCE_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    # JUCE 9.0.7
    FetchContent_Declare(JUCE
        URL https://github.com/juce-framework/JUCE/archive/ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a.zip)
    FetchContent_MakeAvailable(JUCE)
endif()

add_subdirectory(effect_plugins/Dissidence)
