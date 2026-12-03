add_library(projectfs STATIC
    projectfs.cpp
    projectstructure.cpp
    projectfs.hpp
    projectstructure.hpp
    projecttype.hpp
)
target_include_directories(projectfs PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${JBSL_LIBNABLA_INCLUDE}
)
target_link_libraries(projectfs PUBLIC json)

if(COMPILE_TESTS)
    add_subdirectory(tests)
endif()
