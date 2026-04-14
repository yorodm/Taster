cmake_minimum_required(VERSION 3.25)
project(Taster VERSION 1.0.0)

set(IPLUG2_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../iPlug2 CACHE PATH "iPlug2 root directory")
include(${IPLUG2_DIR}/iPlug2.cmake)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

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
  RESOURCES
    resources/fonts/Roboto-Regular.ttf
  FORMATS
    MINIMAL_PLUGINS APP
)
