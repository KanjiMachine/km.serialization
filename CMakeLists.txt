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

include(km-cmake OPTIONAL)
if(NOT COMMAND km_cmake_check_version)
	message(FATAL_ERROR "Failed to include the km-cmake module. Make sure that it has been installed correctly or that KM_CMAKE_PATH points to the directory containing the km.cmake modules.")
endif()
km_cmake_check_version(1.2)

km_sources_use_utf8_by_default(CXX)
km_narrow_literals_use_utf8(CXX)

# User-configurable settings.

# OPTION_SERIALIZATION_JSON
set(OPTION_KM_SERIALIZATION_JSON "IGNORE" CACHE STRING "Enable building the JSON archive implementation based on RapidJSON.")
set_property(
	CACHE OPTION_KM_SERIALIZATION_JSON
	PROPERTY STRINGS
		"IGNORE" # Don't build it.
		"AUTO" # Build it according to the default settings for libraries (BUILD_SHARED_LIBS).
		"SHARED" # Build it as shared library.
		"STATIC" # Build it as static library.
)

# General C++ settings.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)

include(CTest)

add_subdirectory("core")
add_subdirectory("modules")

km_generate_package_config()
