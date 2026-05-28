# ---------------------------------------------------------------------------
# IMLAB
# ---------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.10)
project(imlab)

# ---------------------------------------------------------------------------
# Environment
# ---------------------------------------------------------------------------

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_SOURCE_DIR}/cmake/")
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_FLAGS_RELEASE " -O3 -DNDEBUG")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -O0")

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(CheckCXXCompilerFlag)
CHECK_CXX_COMPILER_FLAG("-march=native" COMPILER_SUPPORTS_MARCH_NATIVE)
if (COMPILER_SUPPORTS_MARCH_NATIVE)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -march=native")
endif ()

# Unfortunately, macOS (<= High Sierra) ships with a too old bison version.
# You need to manually install bison and flex via homebrew.
# (It's a good thing to have homebrew installed anyway)
# https://brew.sh/index_de.html
# - brew update
# - brew install bison flex
#
# As homebrew won't override the system's default bison, we need to tell
# cmake where it should look.
if (APPLE)
    list(APPEND CMAKE_PREFIX_PATH /usr/local/opt/bison)
    list(APPEND CMAKE_PREFIX_PATH /usr/local/opt/flex)
endif (APPLE)

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------

find_package(Threads REQUIRED)
find_package(BISON REQUIRED)
find_package(FLEX REQUIRED)
find_package(TBB REQUIRED)

set(THREADS_PREFER_PTHREAD_FLAG ON)

include("${CMAKE_SOURCE_DIR}/cmake/clang-tidy.cmake")
include("${CMAKE_SOURCE_DIR}/vendor/googletest.cmake")
include("${CMAKE_SOURCE_DIR}/vendor/gflags.cmake")
include("${CMAKE_SOURCE_DIR}/vendor/fmt.cmake")

include("${CMAKE_SOURCE_DIR}/imlab/parser/local.cmake")

# ---------------------------------------------------------------------------
# Includes
# ---------------------------------------------------------------------------

include_directories(
        ${CMAKE_SOURCE_DIR}
        ${FMT_INCLUDE_DIR}
        ${GTEST_INCLUDE_DIR}
        ${GMOCK_INCLUDE_DIR}
        ${GFLAGS_INCLUDE_DIR}
)

# ---------------------------------------------------------------------------
# Sources
# ---------------------------------------------------------------------------

set(INCLUDE_H
        "${CMAKE_SOURCE_DIR}/imlab/algebra/BinaryExpression.h"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/Const.h"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/Expression.h"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/InnerJoin.h"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/IU.h"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/IURef.h"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/Operator.h"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/Print.h"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/Select.h"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/TableScan.h"
        "${CMAKE_SOURCE_DIR}/imlab/infra/Bits.h"
        "${CMAKE_SOURCE_DIR}/imlab/infra/Hash.h"
        "${CMAKE_SOURCE_DIR}/imlab/infra/HashTable.h"
        "${CMAKE_SOURCE_DIR}/imlab/infra/Template.h"
        "${CMAKE_SOURCE_DIR}/imlab/infra/Register.h"
        "${CMAKE_SOURCE_DIR}/imlab/optimizer/OptimizerPass.h"
        "${CMAKE_SOURCE_DIR}/imlab/parser/AST.h"
        "${CMAKE_SOURCE_DIR}/imlab/parser/ParseContext.h"
        "${CMAKE_SOURCE_DIR}/imlab/runtime/RuntimeException.h"
        "${CMAKE_SOURCE_DIR}/imlab/types/Bool.h"
        "${CMAKE_SOURCE_DIR}/imlab/types/Integer.h"
        "${CMAKE_SOURCE_DIR}/imlab/types/Numeric.h"
        "${CMAKE_SOURCE_DIR}/imlab/types/Text.h"
        "${CMAKE_SOURCE_DIR}/imlab/types/Timestamp.h"
        "${CMAKE_SOURCE_DIR}/imlab/Database.h"
        "${CMAKE_SOURCE_DIR}/imlab/semana/SemanticAnalysis.h"
        "${CMAKE_SOURCE_DIR}/imlab/statement/CreateTableStatement.h"
        "${CMAKE_SOURCE_DIR}/imlab/statement/CopyTableStatement.h"
        "${CMAKE_SOURCE_DIR}/imlab/statement/QueryStatement.h"
        "${CMAKE_SOURCE_DIR}/imlab/statement/Statement.h"
        "${CMAKE_SOURCE_DIR}/imlab/Database.h"
        "${CMAKE_SOURCE_DIR}/test/tpcc/Data.h"
        "${CMAKE_SOURCE_DIR}/tools/statictpcc/TPCC.h"
)

set(SRC_CC
        "${CMAKE_SOURCE_DIR}/imlab/algebra/BinaryExpression.cc"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/Const.cc"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/Expression.cc"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/InnerJoin.cc"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/IU.cc"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/IURef.cc"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/Print.cc"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/Select.cc"
        "${CMAKE_SOURCE_DIR}/imlab/algebra/TableScan.cc"
        "${CMAKE_SOURCE_DIR}/imlab/infra/Types.cc"
        "${CMAKE_SOURCE_DIR}/imlab/infra/Register.cc"
        "${CMAKE_SOURCE_DIR}/imlab/parser/AST.cc"
        "${CMAKE_SOURCE_DIR}/imlab/parser/ParseContext.cc"
        "${CMAKE_SOURCE_DIR}/imlab/runtime/RuntimeException.cc"
        "${CMAKE_SOURCE_DIR}/imlab/types/Bool.cc"
        "${CMAKE_SOURCE_DIR}/imlab/types/Integer.cc"
        "${CMAKE_SOURCE_DIR}/imlab/types/Numeric.cc"
        "${CMAKE_SOURCE_DIR}/imlab/types/Text.cc"
        "${CMAKE_SOURCE_DIR}/imlab/types/Timestamp.cc"
        "${CMAKE_SOURCE_DIR}/imlab/semana/SemanticAnalysis.cc"
        "${CMAKE_SOURCE_DIR}/imlab/statement/CreateTableStatement.cc"
        "${CMAKE_SOURCE_DIR}/imlab/statement/CopyTableStatement.cc"
        "${CMAKE_SOURCE_DIR}/imlab/statement/QueryStatement.cc"
        "${CMAKE_SOURCE_DIR}/imlab/statement/Statement.cc"
        "${CMAKE_SOURCE_DIR}/imlab/Database.cc"
)

set(generated_cc
        "${CMAKE_SOURCE_DIR}/imlab/parser/gen/scanner.cc"
        "${CMAKE_SOURCE_DIR}/imlab/parser/gen/parser.cc"
        imlab/infra/Register.h
)

set(TEST_CC
        "${CMAKE_SOURCE_DIR}/test/infra/HashTableTest.cc"
        "${CMAKE_SOURCE_DIR}/test/tpcc/Data.cc"
        "${CMAKE_SOURCE_DIR}/test/tpcc/DatabaseTest.cc"
        "${CMAKE_SOURCE_DIR}/test/types/BoolTest.cc"
        "${CMAKE_SOURCE_DIR}/test/types/IntegerTest.cc"
        "${CMAKE_SOURCE_DIR}/test/types/NumericTest.cc"
        "${CMAKE_SOURCE_DIR}/test/types/TextTest.cc"
        "${CMAKE_SOURCE_DIR}/test/types/TimestampTest.cc"
        "${CMAKE_SOURCE_DIR}/test/optimizer/OptimizerTest.cc"
        "${CMAKE_SOURCE_DIR}/test/parser/QueryParserTest.cc"
        "${CMAKE_SOURCE_DIR}/test/parser/SchemaParserTest.cc"
        "${CMAKE_SOURCE_DIR}/test/semana/SemanticAnalysisTest.cc"
)

set(TPCC_TOOLS_CC
        "${CMAKE_SOURCE_DIR}/tools/statictpcc/TPCC.cc"
)

set(TOOLS_CC
        "${CMAKE_SOURCE_DIR}/tools/imlabdb.cc"
)

# ---------------------------------------------------------------------------
# Targets
# ---------------------------------------------------------------------------

add_library(imlab SHARED ${SRC_CC} ${generated_cc})
add_dependencies(imlab parser)
target_link_libraries(imlab gflags fmt Threads::Threads tbb)

add_executable(imlabdb tools/imlabdb.cc ${TPCC_TOOLS_CC})
target_link_libraries(imlabdb imlab)

# Ensure libimlab.so is visible at runtime for dlopen
set_target_properties(imlabdb PROPERTIES
        BUILD_RPATH "${CMAKE_BINARY_DIR}"
        INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib"
)


# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------

add_executable(tester test/tester.cc ${TEST_CC} ${TPCC_TOOLS_CC})
target_link_libraries(tester imlab gtest gmock Threads::Threads)
enable_testing()
add_test(imlab tester)

# ---------------------------------------------------------------------------
# Linting
# ---------------------------------------------------------------------------

add_clang_tidy_target(src_linting "${SRC_CC}")
add_clang_tidy_target(include_linting "${INCLUDE_H}")
add_clang_tidy_target(tpcc_tools_linting "${TPCC_TOOLS_CC}")
add_clang_tidy_target(tools_linting "${TOOLS_CC}")
add_clang_tidy_target(test_linting "${TEST_CC}")

add_custom_target(lint)
list(APPEND lint_targets include_linting src_linting tpcc_tools_linting tools_linting test_linting)
add_dependencies(lint ${lint_targets})

# ---------------------------------------------------------------------------
# Configuration
# ---------------------------------------------------------------------------

#[[message(STATUS "[IMLAB] settings")
message(STATUS "    GFLAGS_INCLUDE_DIR          = ${GFLAGS_INCLUDE_DIR}")
message(STATUS "    GFLAGS_LIBRARY_PATH         = ${GFLAGS_LIBRARY_PATH}")
message(STATUS "    FMT_INCLUDE_DIR             = ${FMT_INCLUDE_DIR}")
message(STATUS "    FMT_LIBRARY_PATH            = ${FMT_LIBRARY_PATH}")
message(STATUS "[TEST] settings")
message(STATUS "    GTEST_INCLUDE_DIR           = ${GTEST_INCLUDE_DIR}")
message(STATUS "    GTEST_LIBRARY_PATH          = ${GTEST_LIBRARY_PATH}")
message(STATUS "    GMOCK_INCLUDE_DIR           = ${GMOCK_INCLUDE_DIR}")
message(STATUS "    GMOCK_LIBRARY_PATH          = ${GMOCK_LIBRARY_PATH}")]]

# ---------------------------------------------------------------------------
# Build Information
# ---------------------------------------------------------------------------

string(TOUPPER "${CMAKE_BUILD_TYPE}" CMAKE_BUILD_TYPE_UPPER)
message(STATUS "")
message(STATUS "Build Type          : ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Compiler        : ${CMAKE_CXX_COMPILER}")
message(STATUS "C++ Standard        : C++${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler Flags      :${CMAKE_CXX_FLAGS}")
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    message(STATUS "Debug Flags         :${CMAKE_CXX_FLAGS_DEBUG}")
elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
    message(STATUS "Release Flags       :${CMAKE_CXX_FLAGS_RELEASE}")
endif()
message(STATUS "Compiler Invocation : ${CMAKE_CXX_COMPILER}${CMAKE_CXX_FLAGS}${CMAKE_CXX_FLAGS_${CMAKE_BUILD_TYPE_UPPER}}")

message(STATUS "")
