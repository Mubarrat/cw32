cmake_minimum_required(VERSION 3.25)

project(cw32
	VERSION 0.2.0
	LANGUAGES CXX
)

if(NOT WIN32)
	message(FATAL_ERROR "cw32 supports Windows only.")
endif()

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC"
	AND NOT (CMAKE_CXX_COMPILER_ID STREQUAL "Clang"
		AND CMAKE_CXX_SIMULATE_ID STREQUAL "MSVC"))
	message(FATAL_ERROR "cw32 requires MSVC cl.exe or clang-cl in MSVC-compatible mode.")
endif()

if(PROJECT_IS_TOP_LEVEL)
	set(CW32_DEFAULT_BUILD_TESTS ON)
else()
	set(CW32_DEFAULT_BUILD_TESTS OFF)
endif()

add_library(cw32 INTERFACE)
add_library(cw32::cw32 ALIAS cw32)

target_compile_features(cw32 INTERFACE cxx_std_23)

if(MSVC OR CMAKE_CXX_SIMULATE_ID STREQUAL "MSVC")
	target_compile_options(cw32 INTERFACE /W4 /WX)
endif()

target_include_directories(cw32 INTERFACE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
	$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

option(CW32_BUILD_TESTS "Build compile-time interface tests" ${CW32_DEFAULT_BUILD_TESTS})

if(CW32_BUILD_TESTS)
	enable_testing()

	add_executable(cw32_compile_tests tests/compile.cpp)
	target_link_libraries(cw32_compile_tests PRIVATE cw32::cw32)
	add_test(NAME cw32_compile_tests COMMAND cw32_compile_tests)

	add_executable(cw32_private_object_tests tests/private-object.cpp)
	target_link_libraries(cw32_private_object_tests PRIVATE cw32::cw32)
	add_test(NAME cw32_private_object_tests COMMAND cw32_private_object_tests)

	add_executable(cw32_marshal_tests tests/marshal.cpp)
	target_link_libraries(cw32_marshal_tests PRIVATE cw32::cw32)
	add_test(NAME cw32_marshal_tests COMMAND cw32_marshal_tests)

	add_executable(cw32_test_virtual_wnd tests/test_virtual_wnd.cpp)
	target_link_libraries(cw32_test_virtual_wnd PRIVATE cw32::cw32)
	add_test(NAME cw32_test_virtual_wnd COMMAND cw32_test_virtual_wnd)

	add_executable(cw32_test_wnd_impl tests/test_wnd_impl.cpp)
	target_link_libraries(cw32_test_wnd_impl PRIVATE cw32::cw32)
	add_test(NAME cw32_test_wnd_impl COMMAND cw32_test_wnd_impl)

	add_executable(cw32_test_routed_and_zorder tests/test_routed_and_zorder.cpp)
	target_link_libraries(cw32_test_routed_and_zorder PRIVATE cw32::cw32)
	add_test(NAME cw32_test_routed_and_zorder COMMAND cw32_test_routed_and_zorder)

	add_executable(cw32_test_layouts tests/test_layouts.cpp)
	target_link_libraries(cw32_test_layouts PRIVATE cw32::cw32)
	add_test(NAME cw32_test_layouts COMMAND cw32_test_layouts)

	add_executable(cw32_test_mvvm_di_themer tests/test_mvvm_di_themer.cpp)
	target_link_libraries(cw32_test_mvvm_di_themer PRIVATE cw32::cw32)
	add_test(NAME cw32_test_mvvm_di_themer COMMAND cw32_test_mvvm_di_themer)

	add_executable(cw32_test_wnd_props_wbem tests/test_wnd_props_wbem.cpp)
	target_link_libraries(cw32_test_wnd_props_wbem PRIVATE cw32::cw32)
	add_test(NAME cw32_test_wnd_props_wbem COMMAND cw32_test_wnd_props_wbem)

	add_executable(cw32_test_sdk_coverage tests/sdk_coverage.cpp)
	target_link_libraries(cw32_test_sdk_coverage PRIVATE cw32::cw32)
	add_test(NAME cw32_test_sdk_coverage COMMAND cw32_test_sdk_coverage)
endif()

include(GNUInstallDirs)

install(TARGETS cw32 EXPORT cw32Targets)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(EXPORT cw32Targets
	NAMESPACE cw32::
	DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cw32
)

add_custom_target(cw32_check_public_headers
	COMMAND ${CMAKE_COMMAND}
		-DCW32_ROOT=${CMAKE_CURRENT_SOURCE_DIR}
		-P ${CMAKE_CURRENT_SOURCE_DIR}/tools/check-public-headers.cmake
	VERBATIM
)

set(CW32_SDK_INCLUDE_DIR "" CACHE PATH "Selected Windows SDK Include/<version> directory")

if(CW32_SDK_INCLUDE_DIR)
	add_custom_target(cw32_sdk_header_inventory
		COMMAND ${CMAKE_COMMAND}
			-DCW32_SDK_INCLUDE_DIR=${CW32_SDK_INCLUDE_DIR}
			-P ${CMAKE_CURRENT_SOURCE_DIR}/tools/scan-sdk-headers.cmake
		WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
		VERBATIM
	)
endif()
