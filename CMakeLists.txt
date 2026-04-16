cmake_minimum_required(VERSION 3.16)

project(QCGIHttpServer LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
  message(FATAL_ERROR
    "In-source builds are not supported.\nCreate a separate build/ directory and run:\n"
    "  cmake ..\n  cmake --build .")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# This finds *.cmake (recipe/metadata) "package" config files (from e.g. /usr/lib/x86_64-linux-gnu/cmake/Qt6HttpServer/)
# for the Qt6 package/components.
find_package(Qt6 REQUIRED COMPONENTS Core Sql Network HttpServer)
# Build the perister based on *.cpp, *.h (implies creation of libqstoredvariant.a ?)
add_library(qstoredvariant STATIC qstoredvariant.cpp qstoredvariant.h)
# Include path (-I...) for persister, make it transitive (PUBLIC) for dependenceies.
target_include_directories(qstoredvariant PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# Deps for persister
target_link_libraries(qstoredvariant PUBLIC Qt6::Core Qt6::Sql)
# Main entrypoint executable from source httpserver.cpp, link against compile output of crudhdlrs.cpp (header: crudhdlrs.h)
add_executable(httpserver httpserver.cpp crudhdlrs.cpp crudhdlrs.h)
# Include path (-I...) for main executable
target_include_directories(httpserver PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
# Libs to link executable against (-l...)
target_link_libraries(httpserver PRIVATE qstoredvariant Qt6::Core Qt6::Sql Qt6::Network Qt6::HttpServer)
