add_library(assembler STATIC
    assembler.cpp
    assembler.hpp
)
target_include_directories(assembler PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${JBSL_LIBNABLA_INCLUDE}
)
target_link_libraries(assembler PUBLIC bytegen)
