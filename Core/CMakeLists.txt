find_package(KM.Common REQUIRED)

add_library(km_serialization INTERFACE)

set_target_properties(
	km_serialization PROPERTIES
	PROJECT_LABEL "Serialization"
	FOLDER "KM"
	OUTPUT_NAME "KM.Serialization"
	EXPORT_NAME "Core"
)

set(PUBLIC_PREFIX "Public/KM/Serialization")
target_include_directories(
	km_serialization
	INTERFACE
		"$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
		"$<INSTALL_INTERFACE:Public>"
)

target_link_libraries(
	km_serialization
	INTERFACE
		KM::Common
)

# Public sources.
set(
	PUBLIC_SOURCES
	"ArchiveFramework.h"
	"Context.h"
	"Context.inl"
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
	"Types/StringView.h"
	"Types/StringView.inl"
)
list(TRANSFORM PUBLIC_SOURCES PREPEND "${PUBLIC_PREFIX}/")

target_sources(
	km_serialization
	PUBLIC FILE_SET HEADERS
		BASE_DIRS "Public"
		FILES ${PUBLIC_SOURCES}
)

# Create IDE filters for source files, based on their path.
source_group(
	TREE "${CMAKE_CURRENT_SOURCE_DIR}/${PUBLIC_PREFIX}"
	PREFIX "Public sources"
	FILES ${PUBLIC_SOURCES}
)

km_install_target(km_serialization)

add_dependencies(
	km_serialization
	km_cmake
)
