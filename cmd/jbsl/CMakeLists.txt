add_executable(jbsl
    main.cpp
    compile.cpp
    compile.hpp
    exec/NablaExec.cpp
    exec/NablaExec.hpp
)
target_include_directories(jbsl PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/exec
    ${JBSL_LIBNABLA_INCLUDE}
)
target_link_libraries(jbsl PRIVATE vsys assembler json)
target_compile_options(jbsl PRIVATE
    -Wall
    -Wno-deprecated-register
    -Wno-unused-function
)

set(NABLA_VERSION_MAJOR 0)
set(NABLA_VERSION_MINOR 1)
set(NABLA_VERSION_PATCH 0)
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    set(NABLA_BUILD_TYPE "Release")
else()
    set(NABLA_BUILD_TYPE "Debug")
endif()
set(NABLA_VERSION_INFO "${NABLA_VERSION_MAJOR}.${NABLA_VERSION_MINOR}.${NABLA_VERSION_PATCH}-${NABLA_BUILD_TYPE}")

if(WIN32)
    set(NABLA_PLATFORM_STR "Windows")
    target_compile_definitions(jbsl PRIVATE TARGET_PLATFORM_IS_WINDOWS)
elseif(UNIX AND NOT APPLE)
    set(NABLA_PLATFORM_STR "Linux")
    target_compile_definitions(jbsl PRIVATE TARGET_PLATFORM_IS_LINUX)
elseif(APPLE)
    set(NABLA_PLATFORM_STR "Apple")
    target_compile_definitions(jbsl PRIVATE TARGET_PLATFORM_IS_APPLE)
endif()

target_compile_definitions(jbsl PRIVATE
    "NABLA_VERSION_INFO=\"${NABLA_VERSION_INFO}\""
    "TARGET_PLATFORM_STRING=\"${NABLA_PLATFORM_STR}\""
)
