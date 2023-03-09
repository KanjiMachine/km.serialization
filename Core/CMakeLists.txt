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
	"ArchiveFramework.h"
	"Container.h"
	"Container.inl"
	"Context.h"
	"Context.inl"
	"Factory.h"
	"Factory.inl"
	"IArchive.h"
	"IArchive.inl"
	"IString.h"
	"PrimitiveTypes.h"
	"Section.h"
	"Section.inl"
	"Traits.h"
	"Traits.inl"
	# Serialization functions for STL and KM.Common types.
	"Types/StdString.h"
	"Types/StdString.inl"
	"Types/StdVector.h"
	"Types/StdVector.inl"
	"Types/StringView.h"
	"Types/StringView.inl"
)
list(TRANSFORM PUBLIC_SOURCES PREPEND "${PUBLIC_PREFIX}/")

# Private sources.
set(
	PRIVATE_SOURCES
	"Container.cc"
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
