# FILE_SET requires at least version 3.23.
cmake_minimum_required(VERSION 3.23)

# Enable grouping projects into folders. It also groups CMake targets together.
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# KM-CMake is found via CMAKE_MODULE_PATH.
set(CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/KM.CMake" CACHE STRING "Additional search paths for CMake modules.")

project(
	KM.Serialization
	VERSION 0.1
	DESCRIPTION "C++ data serialization framework."
	LANGUAGES CXX
)

include(KM-CMake OPTIONAL RESULT_VARIABLE KM_CMAKE_INCLUDED)
if(NOT KM_CMAKE_INCLUDED)
	message(FATAL_ERROR "Failed to include the KM-CMake module. Make sure that either the KM.CMake modules have been installed or that CMAKE_MODULE_PATH points to the KM.CMake repository root.")
endif()

# User-configurable settings.

# OPTION_SERIALIZATION_JSON
set(
	OPTION_SERIALIZATION_JSON
       "SKIP"
       CACHE STRING
       "Enable building the JSON archive implementation based on RapidJSON (KM.Serialization.Json)."
)
set_property(
       CACHE OPTION_SERIALIZATION_JSON
       PROPERTY STRINGS
               "SKIP" # Don't build it.
               "DEFAULT" # Build it according to the default settings for libraries (BUILD_SHARED_LIBS).
               "SHARED" # Build it as shared library.
               "STATIC" # Build it as static library.
)

# C++ standard settings.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)

# Place all the target outputs in a common directory.
# This makes things easier when debugging the projects from the IDE because all
# the built dependencies are in a common place (no need to set PATH for them).
set(KM_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/Output/$<CONFIG>")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${KM_OUTPUT_DIRECTORY}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${KM_OUTPUT_DIRECTORY}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${KM_OUTPUT_DIRECTORY}")
set(CMAKE_PDB_OUTPUT_DIRECTORY "${KM_OUTPUT_DIRECTORY}")
# All the exported targets will be prefixed with this namespace.
set(KM_EXPORT_NAMESPACE "KM::Serialization::")
# The CMake files will be installed under this prefix.
set(KM_CMAKE_INSTALL_PREFIX "lib/cmake/${PROJECT_NAME}")

add_subdirectory("core")
if(NOT OPTION_SERIALIZATION_JSON STREQUAL "SKIP")
       if(OPTION_SERIALIZATION_JSON STREQUAL "DEFAULT")
               set(LIBRARY_TYPE_MSG "library according to BUILD_SHARED_LIBS")
       elseif(OPTION_SERIALIZATION_JSON STREQUAL "SHARED")
               set(LIBRARY_TYPE_MSG "SHARED library")
       elseif(OPTION_SERIALIZATION_JSON STREQUAL "STATIC")
               set(LIBRARY_TYPE_MSG "STATIC library")
       else()
               message(FATAL_ERROR "Invalid value for OPTION_SERIALIZATION_JSON: '${OPTION_SERIALIZATION_JSON}'")
       endif()
       message(STATUS "Building KM.Serialization.JSON as ${LIBRARY_TYPE_MSG}.")
       add_subdirectory("json")
endif()

# Configure the package config file.
km_generate_package_config()
