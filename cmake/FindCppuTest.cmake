# Resolve CppUTest for the test suites.
#
# CPPUTEST_HOME is used only when that tree actually contains the framework.
# A stale path (for example an old Homebrew prefix) falls through to
# pkg-config, which is how a normal install is found.

set(_jbsl_cpputest_from_home FALSE)
if(DEFINED ENV{CPPUTEST_HOME} AND NOT "$ENV{CPPUTEST_HOME}" STREQUAL "")
    file(TO_CMAKE_PATH "$ENV{CPPUTEST_HOME}" _jbsl_cpputest_home)
    set(_jbsl_cpputest_header "${_jbsl_cpputest_home}/include/CppUTest/TestHarness.h")
    set(_jbsl_cpputest_libdir "${_jbsl_cpputest_home}/lib")
    if(EXISTS "${_jbsl_cpputest_header}" AND
       (EXISTS "${_jbsl_cpputest_libdir}/libCppUTest.a" OR
        EXISTS "${_jbsl_cpputest_libdir}/libCppUTest.dylib" OR
        EXISTS "${_jbsl_cpputest_libdir}/libCppUTest.so"))
        set(_jbsl_cpputest_from_home TRUE)
    else()
        message(STATUS
            "Ignoring CPPUTEST_HOME=${_jbsl_cpputest_home} "
            "(framework not found there); searching with pkg-config")
    endif()
endif()

if(_jbsl_cpputest_from_home)
    message(STATUS "Using CppUTest home: ${_jbsl_cpputest_home}")
    set(CPPUTEST_INCLUDE_DIRS "${_jbsl_cpputest_home}/include")
    set(CPPUTEST_LIBRARY_DIRS "${_jbsl_cpputest_libdir}")
    set(CPPUTEST_LDFLAGS CppUTest CppUTestExt)
else()
    find_package(PkgConfig REQUIRED)
    pkg_search_module(CPPUTEST REQUIRED cpputest>=3.8)
    message(STATUS "Found CppUTest version ${CPPUTEST_VERSION}")
    if(APPLE)
        # cpputest.pc lists -lstdc++, which is not the Apple Clang C++ runtime.
        set(CPPUTEST_LDFLAGS CppUTest CppUTestExt)
    endif()
endif()
