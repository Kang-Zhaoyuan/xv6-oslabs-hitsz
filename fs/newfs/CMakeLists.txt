cmake_minimum_required(VERSION 3.12 FATAL_ERROR)
project(newfs VERSION 0.0.1 LANGUAGES C)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -D_FILE_OFFSET_BITS=64 -no-pie")
set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -Wall --pedantic -g")
set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/CMake" ${CMAKE_MODULE_PATH})
# set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
# set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
# set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

set(CMAKE_EXPORT_COMPILE_COMMANDS 1)

set(LAB5_DISK_MB 4 CACHE STRING "Teaching disk size in MiB (4 or 80)")
if(NOT LAB5_DISK_MB STREQUAL "4" AND NOT LAB5_DISK_MB STREQUAL "80")
    message(FATAL_ERROR "LAB5_DISK_MB must be 4 or 80")
endif()
add_compile_definitions(LAB5_DISK_MB=${LAB5_DISK_MB})
add_library(lab5_ddriver STATIC ../../driver/user_ddriver/ddriver.c)
math(EXPR LAB5_DISK_BYTES "${LAB5_DISK_MB}*1024*1024")
target_compile_definitions(lab5_ddriver PRIVATE CONFIG_DISK_SZ=${LAB5_DISK_BYTES})
target_include_directories(lab5_ddriver PRIVATE ../../driver/user_ddriver)
find_package(FUSE REQUIRED)
include_directories(${FUSE_INCLUDE_DIR} ./include ./bonus/include)
aux_source_directory(./src DIR_SRCS)
add_executable(newfs ${DIR_SRCS}
    bonus/src/bonus.c
    bonus/src/path.c
    bonus/src/checkpoint_support.c
    bonus/src/vector_support.c)
target_compile_features(newfs PRIVATE c_std_11)
message("FUSE_INCLUDE_DIR ${FUSE_INCLUDE_DIR}")
message("FUSE_LIBRARIES ${FUSE_LIBRARIES}")
message("DIR_SRCS ${DIR_SRCS}")
message("!!!!!**CMAKE_GENERATOR** ${CMAKE_GENERATOR}")
target_link_libraries(newfs ${FUSE_LIBRARIES} lab5_ddriver m)
