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
	# Serialization contexts.
	"contexts/factory.h"
	"contexts/factory.inl"
	# Serialization interfaces.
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
	"archives/portable_binary_archives_common.h"
	"archives/portable_binary_input_archive.cc"
	"archives/portable_binary_output_archive.cc"
	# Serialization interfaces.
	"interfaces/bit_set.cc"
	"interfaces/blob.cc"
	"interfaces/container.cc"
	"interfaces/key_value_pair.cc"
	"interfaces/optional.cc"
	"interfaces/versioned_data.cc"
	# Serialization streams.
	"streams/buffer_stream.cc"
	"streams/buffer_view_stream.cc"
	"streams/common.h"
	"streams/common.inl"
	"streams/file_stream.cc"
	"streams/multiplex_stream.cc"
	"streams/size_stream.cc"
	"streams/tee_stream.cc"
	# Serialization functions for STL and KM.Common.
	"types/enum.cc"
	"types/km_mac_address.cc"
	"types/km_uuid.cc"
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
