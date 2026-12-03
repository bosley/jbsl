add_library(sockets STATIC
    sockets.c
    sockpool.c
    sockets.h
    sockpool.h
)
target_include_directories(sockets PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${JBSL_LIBNABLA_INCLUDE}
)
