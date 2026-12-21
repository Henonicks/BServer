cmake_minimum_required(VERSION 3.15)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

set(PROJECT_NAME "bserver")
project(${PROJECT_NAME})

set(CMAKE_CXX_STANDARD 20)

add_subdirectory(Henifig)
find_package(Crow)

aux_source_directory("src" coresrc)
add_executable(${PROJECT_NAME} ${coresrc})

target_include_directories(${PROJECT_NAME} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ../include
)

target_link_libraries(${PROJECT_NAME}
    henifig
    Crow::Crow
)
