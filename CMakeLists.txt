cmake_minimum_required(VERSION 3.21)

########################################################################################################################
## Define project
########################################################################################################################

project(
	InfinityUI
	VERSION 2.1.8
	LANGUAGES CXX RC
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_DEBUG OFF)

if(MSVC)
    add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/Zc:preprocessor>" /utf-8)
endif()

option(INFINITY_BUILD_TESTS "Build the standalone regression tests" OFF)
set(INFINITY_COMMONLIB_SOURCE_DIR "" CACHE PATH "Pinned CommonLibSSE-NG source checkout")
if(INFINITY_COMMONLIB_SOURCE_DIR)
    include(cmake/StandaloneBuild.cmake)
endif()

configure_file(
	${CMAKE_CURRENT_SOURCE_DIR}/cmake/version.rc.in
	${CMAKE_CURRENT_BINARY_DIR}/version.rc
	@ONLY
)

file(GLOB_RECURSE headers "include/*.h")
file(GLOB_RECURSE sources "source/*.cpp")

source_group(
	TREE
		${CMAKE_CURRENT_SOURCE_DIR}
	FILES
		${headers}
		${sources}
)

########################################################################################################################
## Configure target DLL
########################################################################################################################

if(NOT TARGET CommonLibSSE::CommonLibSSE)
    find_package(CommonLibSSE CONFIG REQUIRED)
endif()
find_package(spdlog REQUIRED CONFIG)

add_library(${PROJECT_NAME} SHARED ${headers} ${sources})
add_library("${PROJECT_NAME}::${PROJECT_NAME}" ALIAS "${PROJECT_NAME}")

target_include_directories(
	${PROJECT_NAME}
	PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(
	${PROJECT_NAME}
	PRIVATE
		CommonLibSSE::CommonLibSSE
		spdlog::spdlog
)

target_compile_definitions(
	${PROJECT_NAME}
	PRIVATE
		NOMINMAX
)

target_compile_options(
	${PROJECT_NAME}
	PRIVATE
		/Z7
		/UENABLE_SKYRIM_VR
)

if (MSVC)
	target_link_options(
		${PROJECT_NAME}
		PRIVATE
			/DEBUG:FULL
			/PDBALTPATH:InfinityUI.pdb
			"$<$<CONFIG:DEBUG>:/INCREMENTAL;/OPT:NOREF;/OPT:NOICF>"
			"$<$<CONFIG:RELEASE>:/INCREMENTAL:NO;/OPT:REF;/OPT:ICF>"
	)
endif()

target_precompile_headers(
	${PROJECT_NAME}
	PRIVATE
		include/pch.h
)

if(INFINITY_BUILD_TESTS)
    if(INFINITY_COMMONLIB_SOURCE_DIR)
        add_library(InfinitySdkHeaderProbe OBJECT tests/dependency-probe.cpp)
        target_include_directories(InfinitySdkHeaderProbe PRIVATE $<TARGET_PROPERTY:CommonLibSSE,INCLUDE_DIRECTORIES>)
        target_compile_definitions(InfinitySdkHeaderProbe PRIVATE $<TARGET_PROPERTY:CommonLibSSE,COMPILE_DEFINITIONS>)
        target_link_libraries(InfinitySdkHeaderProbe PRIVATE spdlog::spdlog)
    endif()
    add_executable(InfinityPolicyTests tests/policy-tests.cpp)
    target_include_directories(InfinityPolicyTests PRIVATE include)
    if(NOT TARGET xbyak::xbyak)
        find_package(xbyak CONFIG REQUIRED)
    endif()
    target_link_libraries(InfinityPolicyTests PRIVATE xbyak::xbyak)
    target_compile_features(InfinityPolicyTests PRIVATE cxx_std_23)
    target_compile_definitions(InfinityPolicyTests PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    enable_testing()
    add_test(NAME InfinityPolicyTests COMMAND InfinityPolicyTests)
    add_executable(InfinityValueTests tests/value-tests.cpp source/RE/G/GFxValue.cpp)
    target_include_directories(InfinityValueTests PRIVATE include)
    target_compile_definitions(InfinityValueTests PRIVATE INFINITY_VALUE_TESTS=1 NOMINMAX)
    target_precompile_headers(InfinityValueTests PRIVATE include/pch.h)
    target_link_libraries(InfinityValueTests PRIVATE CommonLibSSE::CommonLibSSE)
    add_test(NAME InfinityValueTests COMMAND InfinityValueTests)
    add_executable(InfinityDependencyProbe tests/dependency-probe.cpp)
    target_link_libraries(InfinityDependencyProbe PRIVATE spdlog::spdlog)
    add_test(NAME InfinityDependencyProbe COMMAND InfinityDependencyProbe)
endif()

target_sources(
	${PROJECT_NAME}
	PRIVATE
		${CMAKE_CURRENT_BINARY_DIR}/version.rc
)
