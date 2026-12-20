cmake_minimum_required(VERSION 3.24)
project(Shiverglass VERSION 0.1.0)
include(${IPLUG2_DIR}/iPlug2.cmake)
find_package(iPlug2 REQUIRED)
iplug_add_plugin(Shiverglass
  SOURCES Shiverglass.cpp Shiverglass.h resources/resource.h
  RESOURCES resources/fonts/Roboto-Regular.ttf
  FORMATS VST3
  LINK sg_plugin_core sg_engine)
