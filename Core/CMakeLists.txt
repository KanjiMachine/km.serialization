find_package(KM.Common REQUIRED)
find_package(KM.TypeId REQUIRED)

add_library(km_serialization)

km_define_api_macro(km_serialization KM_SERIALIZATION_API)

set_target_properties(
	km_serialization PROPERTIES
	PROJECT_LABEL "Serialization"
	FOLDER "KM"
	OUTPUT_NAME "KM.Serialization"
	EXPORT_NAME "Core"
)

set(PUBLIC_PREFIX "Public/KM/Serialization")
set(PRIVATE_PREFIX "Private")
target_include_directories(
	km_serialization
	INTERFACE
		"$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
		"$<INSTALL_INTERFACE:Public>"
	PRIVATE
		"${PUBLIC_PREFIX}"
		"${PRIVATE_PREFIX}"
)

target_link_libraries(
	km_serialization
	PUBLIC
		KM::Common
		KM::TypeId
)

# Public sources.
set(
	PUBLIC_SOURCES
	# Generic serialization API.
	"Archive.h"
	"Archive.inl"
	"ArchiveFramework.h"
	"Context.h"
	"Context.inl"
	"Error.h"
	"ErrorHelpers.h"
	"ErrorHelpers.inl"
	"PrimitiveTypes.h"
	"Section.h"
	"Section.inl"
	"Stream.h"
	"Stream.inl"
	"Traits.h"
	"Traits.inl"
	"VersionedClass.h"
	"VersionedClass.inl"
	# Serialization contexts.
	"Contexts/Factory.h"
	"Contexts/Factory.inl"
	# Serialization interfaces.
	"Interfaces/Blob.h"
	"Interfaces/Blob.inl"
	"Interfaces/Block.h"
	"Interfaces/Block.inl"
	"Interfaces/Container.h"
	"Interfaces/Container.inl"
	"Interfaces/KeyValuePair.h"
	"Interfaces/KeyValuePair.inl"
	"Interfaces/String.h"
	"Interfaces/String.inl"
	"Interfaces/VersionedData.h"
	"Interfaces/VersionedData.inl"
	# Serialization streams.
	"Streams/BufferStream.h"
	"Streams/BufferViewStream.h"
	"Streams/SizeStream.h"
	# Serialization functions for STL and KM.Common.
	"Types/Array.h"
	"Types/Array.inl"
	"Types/BitMask.h"
	"Types/BitMask.inl"
	"Types/Enum.h"
	"Types/Enum.inl"
	"Types/MacAddress.h"
	"Types/Span.h"
	"Types/Span.inl"
	"Types/StdArray.h"
	"Types/StdArray.inl"
	"Types/StdMap.h"
	"Types/StdMap.inl"
	"Types/StdSet.h"
	"Types/StdSet.inl"
	"Types/StdString.h"
	"Types/StdString.inl"
	"Types/StdUnorderedMap.h"
	"Types/StdUnorderedMap.inl"
	"Types/StdUnorderedSet.h"
	"Types/StdUnorderedSet.inl"
	"Types/StdVector.h"
	"Types/StdVector.inl"
	"Types/StringView.h"
	"Types/StringView.inl"
	"Types/Uuid.h"
)
list(TRANSFORM PUBLIC_SOURCES PREPEND "${PUBLIC_PREFIX}/")

# Private sources.
set(
	PRIVATE_SOURCES
	# Generic serialization API.
	"Error.cc"
	# Serialization interfaces.
	"Interfaces/Container.cc"
	"Interfaces/KeyValuePair.cc"
	"Interfaces/VersionedData.cc"
	# Serialization streams.
	"Streams/BufferStream.cc"
	"Streams/BufferViewStream.cc"
	"Streams/Common.h"
	"Streams/Common.inl"
	"Streams/SizeStream.cc"
	# Serialization functions for STL and KM.Common.
	"Types/Enum.cc"
	"Types/MacAddress.cc"
	"Types/Uuid.cc"
)
list(TRANSFORM PRIVATE_SOURCES PREPEND "${PRIVATE_PREFIX}/")

target_sources(
	km_serialization
	PUBLIC FILE_SET HEADERS
		BASE_DIRS "Public"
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

km_install_target(km_serialization)

add_dependencies(
	km_serialization
	km_cmake
)
