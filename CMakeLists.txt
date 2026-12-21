cmake_minimum_required(VERSION 3.24)
project(CinematicPaths VERSION 0.0.5 LANGUAGES CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "Gothic is a 32-bit game: build for x86 (-A Win32)")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

include(FetchContent)
FetchContent_Declare(UnionAPI
  URL https://github.com/piotrmacha/union-api.cmake/releases/download/20240603.1019/UnionAPI-v143-windows-2022.zip
  SOURCE_DIR ${CMAKE_BINARY_DIR}/union-api)
FetchContent_MakeAvailable(UnionAPI)
set(UnionAPI_DIR ${CMAKE_BINARY_DIR}/union-api/lib/cmake/UnionAPI)
find_package(UnionAPI CONFIG REQUIRED)

add_library(CinematicPaths SHARED src/Plugin.cpp)
target_include_directories(CinematicPaths BEFORE PRIVATE userapi src)
target_link_libraries(CinematicPaths PRIVATE UnionAPI::UnionAPIStatic UnionAPI::GothicAPI)
target_compile_definitions(CinematicPaths PRIVATE __G2 __G2A)

add_custom_command(TARGET CinematicPaths POST_BUILD
  COMMAND powershell -NoProfile -ExecutionPolicy Bypass -File "${CMAKE_SOURCE_DIR}/vdf/Build-VDF.ps1"
          "$<TARGET_FILE:CinematicPaths>" "${CMAKE_BINARY_DIR}"
  VERBATIM)

target_link_options(CinematicPaths PRIVATE /NODEFAULTLIB:UnionApi.lib)
