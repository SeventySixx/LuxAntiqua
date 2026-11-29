# Lux Antiqua's comparison tools: a build of its own, apart from the game's (README.md).
cmake_minimum_required(VERSION 3.21)
project(luxantiqua_tools C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_EXTENSIONS ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "The build type" FORCE)
endif()

get_filename_component(REPO ${CMAKE_CURRENT_SOURCE_DIR}/.. ABSOLUTE)
include(${REPO}/cmake/libchdr.cmake)
kf4_add_libchdr(${REPO})

add_executable(eu-discread discread.c ${REPO}/port/platform/disc_image.c ${REPO}/port/platform/iso9660.c)
target_include_directories(eu-discread PRIVATE ${REPO}/port/include)
target_link_libraries(eu-discread PRIVATE kf4_chdr)
