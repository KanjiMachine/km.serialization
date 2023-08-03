//!
//! @file   km/serialization/error_helpers.h
//! @author KanjiMachine
//! @brief  Helper methods to generate predefined error objects for common serialization errors.
//!

#pragma once

#include "error.h"

// C++
#include <cstddef>

namespace km::serialization
{
class archive;
}

namespace km::serialization::error_helpers
{

// Run-time errors.

//! @brief Construct a run-time error object that asserts that we're attempting to serialize more elements than available.
//! @tparam T The container type.
//! @param t_archive The archive used for serialization.
//! @param t_available_size The available number of elements.
//! @return A run-time error object to throw.
template<typename T>
runtime_error too_many_elements(archive const& t_archive, std::size_t t_available_size);

//! @brief Construct a run-time error object that asserts that we're attempting to insert a duplicate element in a index-based container that doesn't support them.
//! @tparam T The index-based container type.
//! @param t_archive The archive used for serialization.
//! @return A run-time error object to throw.
template<typename T>
runtime_error duplicate_element(archive const& t_archive);

//! @brief Construct a run-time error object that asserts that we're attempting to insert a duplicate key in a key-based container that doesn't support them.
//! @tparam T The key-based container type.
//! @param t_archive The archive used for serialization.
//! @return A run-time error object to throw.
template<typename T>
runtime_error duplicate_key(archive const& t_archive);

// Logic errors.

//! @brief Construct a logic error object that asserts that object of const type cannt be restored.
//! @tparam T The object type.
//! @param t_archive The archive used for serialization.
//! @param t_key The key that is associated to the object, if available; it will be included in the error message.
//! @return A logic error object to throw.
template<typename T>
logic_error cannot_restore_const_object(archive const& t_archive, char const* t_key = nullptr);

//! @brief Construct a logic error object that asserts that the object of a given type cannot be resized.
//! @tparam T The resizeable type (e.g. a string or a container).
//! @param t_archive The archive used for serialization.
//! @param t_new_size The new size.
//! @param t_current_size The current size.
//! @return A logic error object to throw.
template<typename T>
logic_error cannot_resize(archive const& t_archive, std::size_t t_new_size, std::size_t t_current_size);

//! @brief Construct a logic error object that asserts that the specific instance of the given resizeable type cannot be resized.
//! @tparam T The resizeable type (e.g. a string or a container).
//! @param t_archive The archive used for serialization.
//! @param t_new_size The new size.
//! @param t_current_size The current size.
//! @return A logic error object to throw.
template<typename T>
logic_error instance_cannot_be_resized(archive const& t_archive, std::size_t t_new_size, std::size_t t_current_size);

//! @brief Construct a logic error object that asserts that the factory context for a type is missing.
//! @tparam T The object type.
//! @param t_archive The archive used for serialization.
//! @return A logic error object to throw.
template<typename T>
logic_error missing_factory_context(archive const& t_archive);

//! @brief Construct a logic error object that asserts that the factory context for a type is invalid.
//! @tparam T The object type.
//! @param t_archive The archive used for serialization.
//! @return A logic error object to throw.
template<typename T>
logic_error invalid_factory_context(archive const& t_archive);

//! @brief Construct a logic error object that asserts that the factory context for elements of a index-based container is missing.
//! @tparam Container The index-based container type.
//! @tparam Element The element type.
//! @param t_archive The archive used for serialization.
//! @return A logic error object to throw.
template<typename Container, typename Element>
logic_error missing_container_element_factory_context(archive const& t_archive);

//! @brief Construct a logic error object that asserts that the factory context for elements of a index-based container is invalid.
//! @tparam Container The index-based container type.
//! @tparam Element The element type.
//! @param t_archive The archive used for serialization.
//! @return A logic error object to throw.
template<typename Container, typename Element>
logic_error invalid_container_element_factory_context(archive const& t_archive);

//! @brief Construct a logic error object that asserts that the factory context for keys of a key-based container is missing.
//! @tparam Container The key-based container type.
//! @tparam Key The key type.
//! @param t_archive The archive used for serialization.
//! @return A logic error object to throw.
template<typename Container, typename Key>
logic_error missing_container_key_factory_context(archive const& t_archive);

//! @brief Construct a logic error object that asserts that the factory context for keys of a key-based container is invalid.
//! @tparam Container The key-based container type.
//! @tparam Key The key type.
//! @param t_archive The archive used for serialization.
//! @return A logic error object to throw.
template<typename Container, typename Key>
logic_error invalid_container_key_factory_context(archive const& t_archive);

//! @brief Construct a logic error object that asserts that the factory context for values of a key-based container is missing.
//! @tparam Container The key-based container type.
//! @tparam Value The value type.
//! @param t_archive The archive used for serialization.
//! @return A logic error object to throw.
template<typename Container, typename Value>
logic_error missing_container_value_factory_context(archive const& t_archive);

//! @brief Construct a logic error object that asserts that the factory context for values of a key-based container is invalid.
//! @tparam Container The key-based container type.
//! @tparam Value The value type.
//! @param t_archive The archive used for serialization.
//! @return A logic error object to throw.
template<typename Container, typename Value>
logic_error invalid_container_value_factory_context(archive const& t_archive);

//! @brief Construct a logic error object that asserts that the specified size of the container on save doesn't match the actual one.
//! This error is usually thrown by decorators that serialize resizable containers without size information.
//! @tparam T The container type.
//! @param t_actual_size The actual size of the container.
//! @param t_expected_size The expected size of the container.
//! @param t_archive The archive used for serialization.
//! @return A logic error object to throw.
template<typename T>
logic_error wrong_size_on_save(archive const& t_archive, std::size_t t_actual_size, std::size_t t_expected_size);

}

#include "error_helpers.inl"
