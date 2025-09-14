cmake_minimum_required(VERSION 3.10)
project(DunMaoSSSP C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -O2 -fopenmp")

# Common source files
set(COMMON_SRCS
    ../graph.c
    ../utils.c
    ../duan_mao.c
    ../parallel_sssp.c
    ../parallel_duan_mao_v2.c
    ../tests/graph_loader.c
)

# Include directories
include_directories(..)

# Benchmark executables
add_executable(rome ${COMMON_SRCS} rome.c)
target_link_libraries(rome m)
set_target_properties(rome PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(rome_parallel ${COMMON_SRCS} rome_parallel.c)
target_link_libraries(rome_parallel m)
set_target_properties(rome_parallel PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(livejournal ${COMMON_SRCS} livejournal.c)
target_link_libraries(livejournal m)
set_target_properties(livejournal PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(livejournal_parallel ${COMMON_SRCS} livejournal_parallel.c)
target_link_libraries(livejournal_parallel m)
set_target_properties(livejournal_parallel PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(wiki ${COMMON_SRCS} wiki.c)
target_link_libraries(wiki m)
set_target_properties(wiki PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(wiki_parallel ${COMMON_SRCS} wiki_parallel.c)
target_link_libraries(wiki_parallel m)
set_target_properties(wiki_parallel PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(wiki2 ${COMMON_SRCS} wiki2.c)
target_link_libraries(wiki2 m)
set_target_properties(wiki2 PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(v1_vs_v2 ${COMMON_SRCS} v1_vs_v2.c)
target_link_libraries(v1_vs_v2 m)
set_target_properties(v1_vs_v2 PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})