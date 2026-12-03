add_library(bytegen STATIC
    bytegen.cpp
    bytegen.hpp
)
target_include_directories(bytegen PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${JBSL_LIBNABLA_INCLUDE}
)
target_link_libraries(bytegen PUBLIC util endian vsys)

if(COMPILE_TESTS)
    add_subdirectory(tests)
endif()
