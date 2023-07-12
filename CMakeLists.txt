# FILE_SET requires at least version 3.23.
cmake_minimum_required(VERSION 3.23)

# Enable grouping projects into folders. It also groups CMake targets together.
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Add km.cmake to the module path.
set(KM_CMAKE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../km.cmake" CACHE PATH "Path to the km.cmake modules.")
list(APPEND CMAKE_MODULE_PATH "${KM_CMAKE_PATH}")

project(
	km.serialization
	VERSION 0.1
	DESCRIPTION "C++ data serialization framework."
	LANGUAGES CXX
)

include(km-cmake OPTIONAL RESULT_VARIABLE KM_CMAKE_INCLUDED)
if(NOT KM_CMAKE_INCLUDED)
	message(FATAL_ERROR "Failed to include the km-cmake module. Make sure that it has been installed correctly or that KM_CMAKE_PATH points to the directory containing the km.cmake modules.")
endif()

# User-configurable settings.

# OPTION_SERIALIZATION_JSON
set(OPTION_KM_SERIALIZATION_JSON "SKIP" CACHE STRING "Enable building the JSON archive implementation based on RapidJSON (km.serialization.json).")
set_property(
	CACHE OPTION_KM_SERIALIZATION_JSON
	PROPERTY STRINGS
		"SKIP" # Don't build it.
		"AUTO" # Build it according to the default settings for libraries (BUILD_SHARED_LIBS).
		"SHARED" # Build it as shared library.
		"STATIC" # Build it as static library.
)

# General C++ settings.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)

# Place all the target outputs in a common directory.
# This makes things easier when debugging the projects from the IDE because all
# the built dependencies are in a common place (no need to set PATH for them).
set(KM_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/output/$<CONFIG>")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${KM_OUTPUT_DIRECTORY}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${KM_OUTPUT_DIRECTORY}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${KM_OUTPUT_DIRECTORY}")
set(CMAKE_PDB_OUTPUT_DIRECTORY "${KM_OUTPUT_DIRECTORY}")
# All the exported targets will be prefixed with this namespace.
set(KM_EXPORT_NAMESPACE "km::serialization::")
# The CMake files will be installed under this prefix.
set(KM_CMAKE_INSTALL_PREFIX "lib/cmake/${PROJECT_NAME}")

add_subdirectory("core")

set(OPTION_KM_SERIALIZATION_JSON_VALUES "AUTO;SHARED;STATIC")
if(OPTION_KM_SERIALIZATION_JSON IN_LIST OPTION_KM_SERIALIZATION_JSON_VALUES)
	if(OPTION_KM_SERIALIZATION_JSON STREQUAL "SHARED")
		set(LIBRARY_TYPE_MSG "SHARED library")
	elseif(OPTION_KM_SERIALIZATION_JSON STREQUAL "STATIC")
		set(LIBRARY_TYPE_MSG "STATIC library")
	else()
		set(LIBRARY_TYPE_MSG "library according to BUILD_SHARED_LIBS")
	endif()
	message(STATUS "Building km.serialization.json as ${LIBRARY_TYPE_MSG}.")
	add_subdirectory("json")
endif()
unset(OPTION_KM_SERIALIZATION_JSON_VALUES)

# Configure the package config file.
km_generate_package_config()
