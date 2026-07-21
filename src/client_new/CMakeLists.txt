cmake_minimum_required(VERSION 3.8)
project(ChatClientNew)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g")

set(PROJECT_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
include_directories(${PROJECT_ROOT}/include)
include_directories(${PROJECT_ROOT}/include/server)
include_directories(${PROJECT_ROOT}/include/server/model)
include_directories(${PROJECT_ROOT}/thirdparty)

aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR} SRC_LIST)

add_executable(ChatClientNew ${SRC_LIST})
target_link_libraries(ChatClientNew pthread)

set_target_properties(ChatClientNew PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_ROOT}/bin"
)