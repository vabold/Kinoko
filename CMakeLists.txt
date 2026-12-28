cmake_minimum_required(VERSION 3.21)
project(Kinoko CXX)

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_VERSION VERSION_LESS 13.1)
    message(FATAL_ERROR
        "Kinoko requires GCC 13.1 or newer, but found ${CMAKE_CXX_COMPILER_ID} "
        "${CMAKE_CXX_COMPILER_VERSION} (${CMAKE_CXX_COMPILER}). "
        "Point CXX at GCC 13.1 or newer (e.g. CXX=g++-14), and use a fresh build directory.")
endif()

# Default to Release, but leave the build type alone when another project includes Kinoko
if(PROJECT_IS_TOP_LEVEL AND NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Compiler and flags
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Common flags
set(COMMON_CXX_FLAGS
    -DREVOLUTION
    -ffp-contract=off
    -fno-asynchronous-unwind-tables
    -fno-exceptions
    -fshort-wchar
    -Wall
    -Wdouble-promotion
    -Werror
    -Wextra
    -Wno-delete-non-virtual-dtor
    -Wno-packed-bitfield-compat
    -Wreorder
    -Wsuggest-override
)

option(KINOKO_BUILD_PYTHON "Build the _kinoko Python module" OFF)

# RTTI is on by default so projects linking libkinoko can use dynamic_cast and typeid on its types.
# nanobind needs RTTI for polymorphic objects that are returned to Python.
# The kinoko executable doesn't need it.
if(PROJECT_IS_TOP_LEVEL AND NOT KINOKO_BUILD_PYTHON)
    set(KINOKO_USE_RTTI_DEFAULT OFF)
else()
    set(KINOKO_USE_RTTI_DEFAULT ON)
endif()
include(CMakeDependentOption)
cmake_dependent_option(KINOKO_USE_RTTI "Enable RTTI (disable -fno-rtti)" ${KINOKO_USE_RTTI_DEFAULT}
    "NOT KINOKO_BUILD_PYTHON" ON)
if(NOT KINOKO_USE_RTTI)
    list(APPEND COMMON_CXX_FLAGS -fno-rtti)
endif()

# Release flags
set(TARGET_CXX_FLAGS
    -O3
    -ffat-lto-objects
    -flto
    -fno-math-errno
    -fno-trapping-math
    "SHELL:--param inline-unit-growth=1000"
)

# Explicitly mark the stack and data as non-executable. macOS does this by default.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(COMMON_LD_FLAGS -Wl,-z,noexecstack)
elseif(WIN32)
    set(COMMON_LD_FLAGS -Wl,--nxcompat)
endif()

set(TARGET_LD_FLAGS
    -flto
    -flto-partition=one
)

# Debug flags
set(DEBUG_CXX_FLAGS
    -O0
    -ggdb
    -fcheck-new
    -fsignaling-nans
    -fstack-protector-strong
)

list(APPEND COMMON_CXX_FLAGS
    "$<IF:$<CONFIG:Debug>,${DEBUG_CXX_FLAGS},${TARGET_CXX_FLAGS}>"
)

set(RK_INCLUDE_DIRS
    include
    source
)

# Source files
file(GLOB_RECURSE SOURCE_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/source/*.cc)
list(FILTER SOURCE_FILES EXCLUDE REGEX ".*/host/main\\.cc$")

add_library(libkinoko ${SOURCE_FILES})
set_target_properties(libkinoko PROPERTIES OUTPUT_NAME kinoko)
target_include_directories(libkinoko SYSTEM
    PUBLIC ${RK_INCLUDE_DIRS}
)
target_compile_options(libkinoko PRIVATE ${COMMON_CXX_FLAGS})
target_compile_features(libkinoko PUBLIC cxx_std_23)

target_compile_definitions(libkinoko PUBLIC $<$<CONFIG:Debug>:BUILD_DEBUG>)

# Skips making saved Context heaps read-only, for faster savestates at the cost of safety
option(KINOKO_FAST_SAVESTATE "Don't lock saved Context memory" OFF)
if(KINOKO_FAST_SAVESTATE)
    target_compile_definitions(libkinoko PRIVATE FAST_SAVESTATE)
endif()
target_compile_options(libkinoko INTERFACE -ffp-contract=off)

if(KINOKO_BUILD_PYTHON)
    set_target_properties(libkinoko PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()

# Only the executable, test suite, and bindings rely on Python, so a project that just links the
# library doesn't need it
if(PROJECT_IS_TOP_LEVEL OR KINOKO_BUILD_PYTHON)
    set(PYTHON_COMPONENTS Interpreter)
    if(KINOKO_BUILD_PYTHON)
        list(APPEND PYTHON_COMPONENTS Development.Module)
    endif()
    find_package(Python 3.10 REQUIRED COMPONENTS ${PYTHON_COMPONENTS})
endif()

# The executable and test suite are only built when Kinoko is the main project. A project using
# add_subdirectory just needs the library and none of these target names
if(PROJECT_IS_TOP_LEVEL AND NOT KINOKO_BUILD_PYTHON)
    set(VERSION_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
    set(VERSION_HEADER ${VERSION_DIR}/Version.hh)
    set(VERSION_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_version.py)
    add_custom_target(GenerateVersion
        COMMAND ${Python_EXECUTABLE} ${VERSION_SCRIPT} ${VERSION_HEADER}
        BYPRODUCTS ${VERSION_HEADER}
        COMMENT "Generating Version.hh"
        VERBATIM
    )

    add_executable(kinoko source/host/main.cc)
    add_dependencies(kinoko GenerateVersion)
    target_include_directories(kinoko SYSTEM PRIVATE ${VERSION_DIR})
    target_link_libraries(kinoko libkinoko)
    target_compile_options(kinoko PRIVATE ${COMMON_CXX_FLAGS})
    target_link_options(kinoko PRIVATE ${COMMON_LD_FLAGS}
        "$<$<NOT:$<CONFIG:Debug>>:${TARGET_LD_FLAGS}>")

    # Add a custom target to generate testCases.json
    set(TEST_JSON ${CMAKE_CURRENT_SOURCE_DIR}/testCases.json)
    set(TEST_BIN ${CMAKE_CURRENT_BINARY_DIR}/testCases.bin)
    set(TEST_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_tests.py)
    add_custom_command(
        OUTPUT ${TEST_BIN}  # The file generated by this rule
        DEPENDS ${TEST_JSON} ${TEST_SCRIPT} # Dependency
        COMMAND ${Python_EXECUTABLE} ${TEST_SCRIPT} ${TEST_JSON} ${TEST_BIN}
        COMMENT "Running generate_tests.py to create test cases"
        VERBATIM
    )
    add_custom_target(
        GenerateTestCases
        ALL
        DEPENDS ${TEST_BIN}  # Ensures this target depends on the generated file
    )
endif()

if(KINOKO_BUILD_PYTHON)
    include(FetchContent)
    FetchContent_Declare(nanobind
        GIT_REPOSITORY https://github.com/wjakob/nanobind.git
        GIT_TAG v3.1.0
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(nanobind)

    file(GLOB_RECURSE BINDING_FILES CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/bindings/python/*.cc)
    nanobind_add_module(_kinoko ${BINDING_FILES})
    target_include_directories(_kinoko PRIVATE bindings/python)
    target_link_libraries(_kinoko PRIVATE libkinoko)
    target_link_options(_kinoko PRIVATE ${COMMON_LD_FLAGS}
        "$<$<NOT:$<CONFIG:Debug>>:${TARGET_LD_FLAGS}>")

    set(KINOKO_PACKAGE_SRC ${CMAKE_CURRENT_SOURCE_DIR}/bindings/python/kinoko)
    set(KINOKO_PACKAGE_DIR ${CMAKE_CURRENT_BINARY_DIR}/kinoko)
    set_target_properties(_kinoko PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${KINOKO_PACKAGE_DIR})
    configure_file(${KINOKO_PACKAGE_SRC}/__init__.py ${KINOKO_PACKAGE_DIR}/__init__.py COPYONLY)
    configure_file(${KINOKO_PACKAGE_SRC}/py.typed ${KINOKO_PACKAGE_DIR}/py.typed COPYONLY)

    # Windows and macOS have no system GCC runtime: embed it rather than depend on MSYS2's DLLs
    # or Homebrew's dylibs being found at import time.
    if(MINGW OR APPLE)
        target_link_options(_kinoko PRIVATE -static-libstdc++ -static-libgcc)
    endif()

    # winpthread needs --whole-archive: GCC appends its own dynamic -lpthread
    # after everything else, which would otherwise win.
    if(MINGW)
        target_link_libraries(_kinoko PRIVATE -Wl,-Bstatic,--whole-archive -lwinpthread -Wl,--no-whole-archive,-Bdynamic)
    endif()

    set(KINOKO_STUB_DIR ${KINOKO_PACKAGE_DIR}/_kinoko)
    set(KINOKO_STUBS
        ${KINOKO_STUB_DIR}/__init__.pyi
        ${KINOKO_STUB_DIR}/field.pyi
        ${KINOKO_STUB_DIR}/host.pyi
        ${KINOKO_STUB_DIR}/item.pyi
        ${KINOKO_STUB_DIR}/kart.pyi
        ${KINOKO_STUB_DIR}/system.pyi
    )
    nanobind_add_stub(_kinoko_stub
        MODULE kinoko._kinoko
        RECURSIVE
        OUTPUT_PATH ${KINOKO_PACKAGE_DIR}
        OUTPUT ${KINOKO_STUBS}
        PYTHON_PATH ${CMAKE_CURRENT_BINARY_DIR}
        DEPENDS _kinoko ${KINOKO_PACKAGE_DIR}/__init__.py
    )
endif()
