add_library(util STATIC
    util.cpp
    util.hpp
)
target_include_directories(util PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${JBSL_LIBNABLA_INCLUDE}
)
target_link_libraries(util PUBLIC endian)

if(COMPILE_TESTS)
    add_subdirectory(tests)
endif()
