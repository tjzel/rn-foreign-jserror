cmake_minimum_required(VERSION 3.13)

project(appmodules)

include(${REACT_ANDROID_DIR}/cmake-utils/ReactNative-application.cmake)

target_sources(${CMAKE_PROJECT_NAME} PRIVATE
  ../../../../../shared/NativeForeignError.cpp
  ../../../../../shared/ForeignErrorLog.cpp
  ../../../../../shared/StartupVariant.cpp)
target_include_directories(${CMAKE_PROJECT_NAME} PUBLIC ../../../../../shared)

find_package(hermes-engine REQUIRED CONFIG)
target_link_libraries(${CMAKE_PROJECT_NAME} hermes-engine::hermesvm log)
