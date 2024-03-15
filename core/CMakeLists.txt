find_package(km.common REQUIRED)
find_package(km.type_id REQUIRED)

add_library(km_serialization)

km_define_api_macro(km_serialization KM_SERIALIZATION_API)

set_target_properties(
	km_serialization PROPERTIES
	PROJECT_LABEL "serialization"
	FOLDER "km"
	OUTPUT_NAME "km.serialization"
)

set(PUBLIC_PREFIX "public/km/serialization")
set(PRIVATE_PREFIX "private")
target_include_directories(
	km_serialization
	INTERFACE
		"$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/public>"
		"$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
	PRIVATE
		"${PUBLIC_PREFIX}"
		"${PRIVATE_PREFIX}"
)

target_link_libraries(
	km_serialization
	PUBLIC
		km::common
		km::type_id
)

# Determine how to implement km::serialization::file_stream.
set(_FILE_STREAM_IMPLEMENTATIONS "ISO-C")
set(_FILE_STREAM_PREFERRED_IMPLEMENTATION "ISO-C")

include(CheckIncludeFileCXX)
check_include_file_cxx("unistd.h" _HAS_UNISTD_H)
if(_HAS_UNISTD_H)
	# POSIX API is available.
	list(APPEND _FILE_STREAM_IMPLEMENTATIONS "POSIX")
	set(_FILE_STREAM_PREFERRED_IMPLEMENTATION "POSIX")
endif()
unset(_HAS_UNISTD_H)
check_include_file_cxx("Windows.h" _HAS_WINDOWS_H)
if(_HAS_WINDOWS_H)
	# Windows API is available.
	list(APPEND _FILE_STREAM_IMPLEMENTATIONS "WINDOWS")
	# Windows API can be used in Cygwin, but it bypasses the POSIX emulation layer. It might open some special files incorrectly or fail to open them at all.
	if(NOT "${CMAKE_SYSTEM_NAME}" STREQUAL "Cygwin")
		set(_FILE_STREAM_PREFERRED_IMPLEMENTATION "WINDOWS")
	endif()
endif()
unset(_HAS_WINDOWS_H)

# Let the user choose the implementation.
set(
	OPTION_KM_SERIALIZATION_FILE_STREAM_IMPLEMENTATION
	"${_FILE_STREAM_PREFERRED_IMPLEMENTATION}"
	CACHE STRING
	"Which implementation to use for km::serialization::file_stream. The list of available implementations is determined based on what the target platform offers."
)
set_property(
	CACHE OPTION_KM_SERIALIZATION_FILE_STREAM_IMPLEMENTATION
	PROPERTY STRINGS "${_FILE_STREAM_IMPLEMENTATIONS}"
)
# Limit the choice to what has been discovered.
if(NOT "${OPTION_KM_SERIALIZATION_FILE_STREAM_IMPLEMENTATION}" IN_LIST _FILE_STREAM_IMPLEMENTATIONS)
	message(FATAL_ERROR "KM_SERIALIZATION_FILE_STREAM_IMPLEMENTATION: Value '${OPTION_KM_SERIALIZATION_FILE_STREAM_IMPLEMENTATION}' is not a valid value for the current target platform.")
endif()
unset(_FILE_STREAM_PREFERRED_IMPLEMENTATION)
unset(_FILE_STREAM_IMPLEMENTATIONS)

if ("${OPTION_KM_SERIALIZATION_FILE_STREAM_IMPLEMENTATION}" STREQUAL "ISO-C")
	target_compile_definitions(km_serialization PRIVATE "KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API=1")
	message(STATUS "km::serialization::file_stream: Using generic ISO-C implementation.")
elseif(${OPTION_KM_SERIALIZATION_FILE_STREAM_IMPLEMENTATION} STREQUAL "POSIX")
	target_compile_definitions(km_serialization PRIVATE "KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API=1")
	message(STATUS "km::serialization::file_stream: Using POSIX implementation.")
elseif(${OPTION_KM_SERIALIZATION_FILE_STREAM_IMPLEMENTATION} STREQUAL "WINDOWS")
	target_compile_definitions(km_serialization PRIVATE "KM_SERIALIZATION_FILE_STREAM_USE_WINDOWS_API=1")
	message(STATUS "km::serialization::file_stream: Using Windows implementation.")
else()
	message(FATAL_ERROR "KM_SERIALIZATION_FILE_STREAM_IMPLEMENTATION: Value '${OPTION_KM_SERIALIZATION_FILE_STREAM_IMPLEMENTATION}' is not a valid value.")
endif()

# Public sources.
set(
	PUBLIC_SOURCES
	# Generic serialization API.
	"archive.h"
	"archive.inl"
	"context.h"
	"context.inl"
	"error.h"
	"error.inl"
	"error_helpers.h"
	"error_helpers.inl"
	"narrow_cast.h"
	"narrow_cast.inl"
	"primitive_types.h"
	"section.h"
	"section.inl"
	"stack_frame.h"
	"stack_frame.inl"
	"stream.h"
	"stream.inl"
	"traits.h"
	"traits.inl"
	"versioned_class.h"
	"versioned_class.inl"
	# Serialization archives.
	"archives/binary_input_archive.h"
	"archives/binary_output_archive.h"
	"archives/portable_binary_input_archive.h"
	"archives/portable_binary_output_archive.h"
	"archives/text_archive_encoding.h"
	"archives/text_input_archive.h"
	"archives/text_output_archive.h"
	# Serialization contexts.
	"contexts/factory.h"
	"contexts/factory.inl"
	# Serialization interfaces.
	"interfaces/any.h"
	"interfaces/bit_set.h"
	"interfaces/bit_set.inl"
	"interfaces/blob.h"
	"interfaces/blob.inl"
	"interfaces/container.h"
	"interfaces/container.inl"
	"interfaces/key_value_pair.h"
	"interfaces/key_value_pair.inl"
	"interfaces/optional.h"
	"interfaces/string.h"
	"interfaces/string.inl"
	"interfaces/versioned_data.h"
	"interfaces/versioned_data.inl"
	# Serialization streams.
	"streams/buffer_stream.h"
	"streams/buffer_view_stream.h"
	"streams/file_stream.h"
	"streams/file_stream.inl"
	"streams/hash_stream.h"
	"streams/hash_stream.inl"
	"streams/multiplex_stream.h"
	"streams/range_stream.h"
	"streams/size_stream.h"
	"streams/tee_stream.h"
	# Serialization functions for STL and KM.Common.
	"types/array.h"
	"types/array.inl"
	"types/enum.h"
	"types/enum.inl"
	"types/km_bit_mask.h"
	"types/km_bit_mask.inl"
	"types/km_id.h"
	"types/km_id.inl"
	"types/km_mac_address.h"
	"types/km_span.h"
	"types/km_span.inl"
	"types/km_string_view.h"
	"types/km_string_view.inl"
	"types/km_uuid.h"
	"types/std_array.h"
	"types/std_array.inl"
	"types/std_bitset.h"
	"types/std_bitset.inl"
	"types/std_map.h"
	"types/std_map.inl"
	"types/std_optional.h"
	"types/std_optional.inl"
	"types/std_set.h"
	"types/std_set.inl"
	"types/std_string.h"
	"types/std_string.inl"
	"types/std_unordered_map.h"
	"types/std_unordered_map.inl"
	"types/std_unordered_set.h"
	"types/std_unordered_set.inl"
	"types/std_variant.h"
	"types/std_variant.inl"
	"types/std_vector.h"
	"types/std_vector.inl"
)
list(TRANSFORM PUBLIC_SOURCES PREPEND "${PUBLIC_PREFIX}/")

# Private sources.
set(
	PRIVATE_SOURCES
	# Generic serialization API.
	"error.cc"
	"stack_frame.cc"
	# Serialization archives.
	"archives/binary_input_archive.cc"
	"archives/binary_output_archive.cc"
	"archives/portable_binary_archives.h"
	"archives/portable_binary_input_archive.cc"
	"archives/portable_binary_output_archive.cc"
	"archives/text_archives.h"
	"archives/text_input_archive.cc"
	"archives/text_output_archive.cc"
	# Serialization interfaces.
	"interfaces/any.cc"
	"interfaces/bit_set.cc"
	"interfaces/blob.cc"
	"interfaces/container.cc"
	"interfaces/key_value_pair.cc"
	"interfaces/optional.cc"
	"interfaces/versioned_data.cc"
	# Serialization streams.
	"streams/buffer_stream.cc"
	"streams/buffer_view_stream.cc"
	"streams/buffered_file.h"
	"streams/buffered_file.inl"
	"streams/file_stream.cc"
	"streams/multiplex_stream.cc"
	"streams/range_stream.cc"
	"streams/size_stream.cc"
	"streams/tee_stream.cc"
	# Serialization functions for STL and KM.Common.
	"types/enum.cc"
	"types/km_mac_address.cc"
	"types/km_uuid.cc"
	# Generic utilities.
	"utils/container_element_frame.cc"
	"utils/container_element_frame.h"
)
list(TRANSFORM PRIVATE_SOURCES PREPEND "${PRIVATE_PREFIX}/")

target_sources(
	km_serialization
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

add_dependencies(
	km_serialization
	km_cmake
)

km_install_target(
	km_serialization
	EXPORT_NAME km::serialization::core
)

if(BUILD_TESTING)

	find_package(
		km.test REQUIRED
		OPTIONAL_COMPONENTS console_runner
	)
	get_target_property(_DEFAULT_UNIT_TESTS_DIRECTORY_NAME km::test KM_TEST_DEFAULT_UNIT_TESTS_DIRECTORY_NAME)

	add_library(km_serialization_unit_tests MODULE)

	set_target_properties(
		km_serialization_unit_tests PROPERTIES
		PROJECT_LABEL "km.serialization unit tests"
		FOLDER "km/unit tests"
		OUTPUT_NAME "km.serialization.unit_tests"
		LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
		PDB_OUTPUT_DIRECTORY "${CMAKE_PDB_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
		# Build this module as part of the default build process.
		EXCLUDE_FROM_ALL FALSE
	)

	# Make project headers accessible by specifying their path from the source directory.
	set(PRIVATE_PREFIX "test")
	target_include_directories(
		km_serialization_unit_tests
		PRIVATE
			"${PRIVATE_PREFIX}"
	)

	target_link_libraries(
		km_serialization_unit_tests
		PRIVATE
			km::serialization::core
			km::test
	)

	# Private sources.
	set(
		PRIVATE_SOURCES
		"archives/binary_archive.cc"
		"archives/portable_binary_archive.cc"
		"archives/text_archive.cc"
		"streams/buffer_stream.cc"
		"streams/buffer_view_stream.cc"
		"streams/file_stream.cc"
		"types/km_uuid.cc"
		# Utilities.
		"utils/common.cc"
		"utils/common.h"
	)
	list(TRANSFORM PRIVATE_SOURCES PREPEND "${PRIVATE_PREFIX}/")

	target_sources(
		km_serialization_unit_tests
		PRIVATE
			${PRIVATE_SOURCES}
	)

	# Create IDE filters for source files, based on their path.
	source_group(
		TREE "${CMAKE_CURRENT_SOURCE_DIR}/${PRIVATE_PREFIX}"
		PREFIX "Unit tests sources"
		FILES ${PRIVATE_SOURCES}
	)

	if(TARGET km::tools::test_console_runner)
		km_add_console_runner_test("km.serialization.unit_tests" km_serialization_unit_tests)
	endif()

endif()
