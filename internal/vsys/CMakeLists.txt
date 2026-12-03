add_library(vsys STATIC
    VSysExecutionContext.cpp
    VSysMachine.cpp
    VSysLoadableMachine.cpp
    hardware/VSysExternalIO.cpp
    hardware/VSysExternalNet.cpp
    hardware/VSysExternalHost.cpp
    hardware/VSysExternalDataStore.cpp
    VSysExecutionContext.hpp
    VSysExecutionReturns.hpp
    VSysInstructions.hpp
    VSysLoadableMachine.hpp
    VSysMachine.hpp
    VSysMemory.hpp
    VSysSettings.hpp
    hardware/VSysExternalIf.hpp
    hardware/VSysExternalIO.hpp
    hardware/VSysExternalNet.hpp
    hardware/VSysExternalHost.hpp
    hardware/VSysExternalDataStore.hpp
)
target_include_directories(vsys PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/hardware
    ${JBSL_LIBNABLA_INCLUDE}
)
target_link_libraries(vsys PUBLIC util endian sockets)

if(VM_DEBUG_OUTPUT)
    target_compile_definitions(vsys PRIVATE NABLA_VIRTUAL_MACHINE_DEBUG_OUTPUT)
endif()
