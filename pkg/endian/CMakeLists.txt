add_library(endian INTERFACE)
target_include_directories(endian INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${JBSL_LIBNABLA_INCLUDE}
)

if(COMPILE_TESTS)
    add_subdirectory(tests)
endif()
