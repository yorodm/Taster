cmake_minimum_required(VERSION 3.25)
project(Taster VERSION 1.0.0)

set(IPLUG2_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../iPlug2 CACHE PATH "iPlug2 root directory")
include(${IPLUG2_DIR}/iPlug2.cmake)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
FetchContent_Declare(
  dr_libs
  GIT_REPOSITORY https://github.com/mackron/dr_libs.git
  GIT_TAG        3a7644aacd8fb1f1dafb6201c581234a80ede120
)
FetchContent_MakeAvailable(dr_libs)

find_package(iPlug2 REQUIRED)

iplug_add_plugin(${PROJECT_NAME}
  SOURCES
    Taster.cpp
    Taster.h
    SampleLoader.cpp
    SampleLoader.h
    SampleData.h
    WaveControl.h
    resources/resource.h
    RectSplitter.h
  RESOURCES
    resources/fonts/Roboto-Regular.ttf
  FORMATS
    MINIMAL_PLUGINS APP
)

target_include_directories(${PROJECT_NAME}-app PRIVATE ${dr_libs_SOURCE_DIR})
target_include_directories(${PROJECT_NAME}-vst3 PRIVATE ${dr_libs_SOURCE_DIR})
target_include_directories(${PROJECT_NAME}-au PRIVATE ${dr_libs_SOURCE_DIR})
target_include_directories(${PROJECT_NAME}-clap PRIVATE ${dr_libs_SOURCE_DIR})
