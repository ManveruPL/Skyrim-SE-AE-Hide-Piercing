cmake_minimum_required(VERSION 3.21)

project(
    HidePiercing
    VERSION 1.0.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENABLE_SKSE_MENU "Enable SKSE Menu Framework integration." ON)

set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SKSE_SUPPORT_XBYAK OFF CACHE BOOL "" FORCE)

add_subdirectory(extern/CommonLibSSE-NG)
include(extern/CommonLibSSE-NG/cmake/CommonLibSSE.cmake)
find_package(SimpleIni CONFIG REQUIRED)

add_commonlibsse_plugin(
    ${PROJECT_NAME}
    SOURCES
        src/main.cpp
        src/Config.cpp
        src/SlotHider.cpp
        src/Events.cpp
        src/Menu.cpp
)

target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_compile_definitions(${PROJECT_NAME} PRIVATE NOMINMAX)
if(NOT ENABLE_SKSE_MENU)
    target_compile_definitions(${PROJECT_NAME} PRIVATE DISABLE_SKSE_MENU_FRAMEWORK)
endif()
target_precompile_headers(${PROJECT_NAME} PRIVATE src/PCH.h)
target_include_directories(${PROJECT_NAME} PRIVATE src extern/SKSEMenuFramework)
target_link_libraries(${PROJECT_NAME} PRIVATE SimpleIni::SimpleIni)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE
        /W4
        /permissive-
        /Zc:preprocessor
        /utf-8
    )
endif()
