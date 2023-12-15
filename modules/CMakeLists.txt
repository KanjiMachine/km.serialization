# OPTION_KM_SERIALIZATION_JSON
set(OPTION_KM_SERIALIZATION_JSON "IGNORE" CACHE STRING "Build the optional module 'km.serialization.json' (JSON archives library).")
set_property(
	CACHE OPTION_KM_SERIALIZATION_JSON
	PROPERTY STRINGS
		"IGNORE" # Don't build it.
		"AUTO" # Build it according to the default settings for libraries (BUILD_SHARED_LIBS).
		"SHARED" # Build it as shared library.
		"STATIC" # Build it as static library.
)

# AUTO, TRUE and ON are considered equivalent.
set(_OPTION_KM_SERIALIZATION_JSON_VALUES "AUTO;SHARED;STATIC;TRUE;ON")
if(OPTION_KM_SERIALIZATION_JSON IN_LIST _OPTION_KM_SERIALIZATION_JSON_VALUES)
	if(OPTION_KM_SERIALIZATION_JSON STREQUAL "SHARED")
		set(_LIBRARY_TYPE_MSG "SHARED library")
	elseif(OPTION_KM_SERIALIZATION_JSON STREQUAL "STATIC")
		set(_LIBRARY_TYPE_MSG "STATIC library")
	else()
		set(_LIBRARY_TYPE_MSG "library according to BUILD_SHARED_LIBS")
	endif()
	message(STATUS "Building 'km.serialization.json' as ${_LIBRARY_TYPE_MSG}.")
	add_subdirectory("json")
endif()
