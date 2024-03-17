find_package(km.common REQUIRED)
find_package(km.type_id REQUIRED)
find_package(RapidJSON REQUIRED)

set(LIBRARY_MODE "")
if(OPTION_KM_SERIALIZATION_JSON STREQUAL "STATIC")
	set(LIBRARY_MODE "STATIC")
elseif(OPTION_KM_SERIALIZATION_JSON STREQUAL "SHARED")
	set(LIBRARY_MODE "SHARED")
endif()

add_library(km_serialization_json ${LIBRARY_MODE})

km_define_api_macro(km_serialization_json KM_SERIALIZATION_JSON_API)

set_target_properties(
	km_serialization_json PROPERTIES
	PROJECT_LABEL "json"
	FOLDER "km/serialization"
	OUTPUT_NAME "km.serialization.json"
)

set(PUBLIC_PREFIX "public/km/serialization")
set(PRIVATE_PREFIX "private")
target_include_directories(
	km_serialization_json
	INTERFACE
		"$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/public>"
		"$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
	PRIVATE
		"${PUBLIC_PREFIX}"
		"${PRIVATE_PREFIX}"
)
# RapidJSON package config doesn't define an imported target.
# We use the old way of including dependencies.
target_include_directories(
	km_serialization_json SYSTEM
	PRIVATE
		"${RAPIDJSON_INCLUDE_DIRS}"
)

target_link_libraries(
	km_serialization_json
	PUBLIC
		km::common
		km::type_id
		km::serialization::core
)

# Public sources.
set(
	PUBLIC_SOURCES
	"archives/json_input_archive.h"
	"archives/json_output_archive.h"
)
list(TRANSFORM PUBLIC_SOURCES PREPEND "${PUBLIC_PREFIX}/")

# Private sources.
set(
	PRIVATE_SOURCES
	"archives/common.h"
	"archives/json_input_archive.cc"
	"archives/json_output_archive.cc"
)
list(TRANSFORM PRIVATE_SOURCES PREPEND "${PRIVATE_PREFIX}/")

target_sources(
	km_serialization_json
	PUBLIC FILE_SET HEADERS
		BASE_DIRS "public"
		FILES ${PUBLIC_SOURCES}
	PRIVATE
		${PRIVATE_SOURCES}
)

# Create IDE filters for source files, based on their path.
source_group(
	TREE "${CMAKE_CURRENT_SOURCE_DIR}/${PUBLIC_PREFIX}"
	PREFIX "Public sources"
	FILES ${PUBLIC_SOURCES}
)
source_group(
	TREE "${CMAKE_CURRENT_SOURCE_DIR}/${PRIVATE_PREFIX}"
	PREFIX "Private sources"
	FILES ${PRIVATE_SOURCES}
)

km_install_target(
	km_serialization_json
	EXPORT_NAME km::serialization::json
	COMPONENT json
)

if(BUILD_TESTING)

	find_package(
		km.test REQUIRED
		OPTIONAL_COMPONENTS console_runner
	)
	get_target_property(_DEFAULT_UNIT_TESTS_DIRECTORY_NAME km::test KM_TEST_DEFAULT_UNIT_TESTS_DIRECTORY_NAME)

	add_library(km_serialization_json_unit_tests MODULE)

	set_target_properties(
		km_serialization_json_unit_tests PROPERTIES
		PROJECT_LABEL "km.serialization.json unit tests"
		FOLDER "km/unit tests"
		OUTPUT_NAME "km.serialization.json.unit_tests"
		LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
		PDB_OUTPUT_DIRECTORY "${CMAKE_PDB_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
		# Build this module as part of the default build process.
		EXCLUDE_FROM_ALL FALSE
	)

	# Make project headers accessible by specifying their path from the source directory.
	set(TEST_PREFIX "test")
	target_include_directories(
		km_serialization_json_unit_tests
		PRIVATE
			"${TEST_PREFIX}"
	)

	target_link_libraries(
		km_serialization_json_unit_tests
		PRIVATE
			km::serialization::json
			km::serialization::core
			km::test
	)

	# Private sources.
	set(
		TEST_SOURCES
		"archives/json_archives.cc"
		# Utilities.
		"utils/common.cc"
		"utils/common.h"
	)
	list(TRANSFORM TEST_SOURCES PREPEND "${TEST_PREFIX}/")

	target_sources(
		km_serialization_json_unit_tests
		PRIVATE
			${TEST_SOURCES}
	)

	# Create IDE filters for source files, based on their path.
	source_group(
		TREE "${CMAKE_CURRENT_SOURCE_DIR}/${TEST_PREFIX}"
		PREFIX "Unit tests sources"
		FILES ${TEST_SOURCES}
	)

	if(TARGET km::tools::test_console_runner)
		km_add_console_runner_test("km.serialization.json.unit_tests" km_serialization_json_unit_tests)
	endif()

endif()
