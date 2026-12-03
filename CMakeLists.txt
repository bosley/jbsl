cmake_minimum_required(VERSION 3.16)

project(jbsl LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(COMPILE_TESTS   "Build and run CppUTest suites" OFF)
option(VM_DEBUG_OUTPUT "Enable VM debug output"        OFF)

set(JBSL_LIBNABLA_INCLUDE "${CMAKE_BINARY_DIR}/include")
set(JBSL_PUBLIC_HEADERS
    ${CMAKE_SOURCE_DIR}/pkg/endian/endian.hpp
    ${CMAKE_SOURCE_DIR}/pkg/json/json.hpp
    ${CMAKE_SOURCE_DIR}/pkg/termcolor/termcolor.hpp
    ${CMAKE_SOURCE_DIR}/pkg/sockets/sockets.h
    ${CMAKE_SOURCE_DIR}/pkg/sockets/sockpool.h
    ${CMAKE_SOURCE_DIR}/pkg/util/util.hpp
    ${CMAKE_SOURCE_DIR}/internal/assembler/assembler.hpp
    ${CMAKE_SOURCE_DIR}/internal/bytegen/bytegen.hpp
    ${CMAKE_SOURCE_DIR}/internal/projectfs/projectfs.hpp
    ${CMAKE_SOURCE_DIR}/internal/projectfs/projecttype.hpp
    ${CMAKE_SOURCE_DIR}/internal/projectfs/projectstructure.hpp
    ${CMAKE_SOURCE_DIR}/internal/vsys/VSysInstructions.hpp
    ${CMAKE_SOURCE_DIR}/internal/vsys/VSysExecutionContext.hpp
    ${CMAKE_SOURCE_DIR}/internal/vsys/VSysExecutionReturns.hpp
    ${CMAKE_SOURCE_DIR}/internal/vsys/VSysMachine.hpp
    ${CMAKE_SOURCE_DIR}/internal/vsys/VSysMemory.hpp
    ${CMAKE_SOURCE_DIR}/internal/vsys/VSysSettings.hpp
    ${CMAKE_SOURCE_DIR}/internal/vsys/VSysLoadableMachine.hpp
    ${CMAKE_SOURCE_DIR}/internal/vsys/hardware/VSysExternalIf.hpp
    ${CMAKE_SOURCE_DIR}/internal/vsys/hardware/VSysExternalIO.hpp
    ${CMAKE_SOURCE_DIR}/internal/vsys/hardware/VSysExternalNet.hpp
    ${CMAKE_SOURCE_DIR}/internal/vsys/hardware/VSysExternalHost.hpp
    ${CMAKE_SOURCE_DIR}/internal/vsys/hardware/VSysExternalDataStore.hpp
)

file(MAKE_DIRECTORY "${JBSL_LIBNABLA_INCLUDE}/libnabla")
foreach(header ${JBSL_PUBLIC_HEADERS})
    get_filename_component(header_name "${header}" NAME)
    set(header_link "${JBSL_LIBNABLA_INCLUDE}/libnabla/${header_name}")
    if(EXISTS "${header_link}" OR IS_SYMLINK "${header_link}")
        file(REMOVE "${header_link}")
    endif()
    file(CREATE_LINK "${header}" "${header_link}" SYMBOLIC)
endforeach()

if(COMPILE_TESTS)
    include(${CMAKE_SOURCE_DIR}/cmake/FindCppuTest.cmake)
    include(${CMAKE_SOURCE_DIR}/cmake/Tests.cmake)
endif()

add_subdirectory(pkg/endian)
add_subdirectory(pkg/json)
add_subdirectory(pkg/termcolor)
add_subdirectory(pkg/sockets)
add_subdirectory(pkg/util)
add_subdirectory(internal/vsys)
add_subdirectory(internal/bytegen)
add_subdirectory(internal/assembler)
if(COMPILE_TESTS)
    add_subdirectory(internal/vsys/tests)
endif()
add_subdirectory(internal/projectfs)
add_subdirectory(cmd/jbsl)
