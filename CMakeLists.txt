cmake_minimum_required(VERSION 3.15)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

set(PROJECT_NAME "bserver")
project(${PROJECT_NAME})

set(CMAKE_CXX_STANDARD 20)

find_package(Crow)
add_subdirectory(curlcpp)
add_subdirectory(FTM)

aux_source_directory("src" coresrc)
aux_source_directory("src/dpptgg" shit_i_stole_from_myself_dpptgg_edition)
add_executable(${PROJECT_NAME} ${coresrc} ${shit_i_stole_from_myself_dpptgg_edition})

target_include_directories(${PROJECT_NAME} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ../include
)

target_link_libraries(${PROJECT_NAME}
    Crow::Crow
    curlcpp
    ftml
)
