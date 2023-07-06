//!
//! @file   km/serialization/error_helpers.h
//! @author KanjiMachine
//! @brief  Helper methods to generate predefined error objects for common serialization errors.
//!

#pragma once

#include "error.h"

// C++
#include <cstddef>

namespace km::serialization::error_helpers
{
// Run-time errors //

//! @brief Construct a run-time error object that asserts that we're attempting to serialize more elements than available.
//! @tparam TContainer The container type.
//! @param t_availableSize The available number of elements.
//! @return A run-time error object to throw.
template<typename TContainer>
RuntimeError tooManyElements(std::size_t t_availableSize);

//! @brief Construct a run-time error object that asserts that we're attempting to insert a duplicate element in a index-based container that doesn't support them.
//! @tparam TContainer The index-based container type.
//! @return A run-time error object to throw.
template<typename TContainer>
RuntimeError duplicateElement();

//! @brief Construct a run-time error object that asserts that we're attempting to insert a duplicate key in a key-based container that doesn't support them.
//! @tparam TContainer The key-based container type.
//! @return A run-time error object to throw.
template<typename TContainer>
RuntimeError duplicateKey();

// Logic errors //

//! @brief Construct a logic error object that asserts that object of const type cannt be restored.
//! @tparam T The object type.
//! @param t_szKey The key that is associated to the object, if available; it will be included in the error message.
//! @return A logic error object to throw.
template<typename T>
LogicError cannotRestoreConstObject(char const* t_szKey = nullptr);

//! @brief Construct a logic error object that asserts that the object of a given resizeable type cannot be resized.
//! @tparam TResizeable The resizeable type (e.g. a string or a container).
//! @return A logic error object to throw.
template<typename TResizeable>
LogicError cannotResize();

//! @brief Construct a logic error object that asserts that the specific instance of the given resizeable type cannot be resized.
//! @tparam TResizeable The resizeable type (e.g. a string or a container).
//! @return A logic error object to throw.
template<typename TResizeable>
LogicError instanceCannotBeResized();

//! @brief Construct a logic error object that asserts that the factory context for elements of a index-based container is missing.
//! @tparam TContainer The index-based container type.
//! @tparam TElement The element type.
//! @return A logic error object to throw.
template<typename TContainer, typename TElement>
LogicError missingContainerElementFactoryContext();

//! @brief Construct a logic error object that asserts that the factory context for elements of a index-based container is invalid.
//! @tparam TContainer The index-based container type.
//! @tparam TElement The element type.
//! @return A logic error object to throw.
template<typename TContainer, typename TElement>
LogicError invalidContainerElementFactoryContext();

//! @brief Construct a logic error object that asserts that the factory context for keys of a key-based container is missing.
//! @tparam TContainer The key-based container type.
//! @tparam TKey The key type.
//! @return A logic error object to throw.
template<typename TContainer, typename TKey>
LogicError missingContainerKeyFactoryContext();

//! @brief Construct a logic error object that asserts that the factory context for keys of a key-based container is invalid.
//! @tparam TContainer The key-based container type.
//! @tparam TKey The key type.
//! @return A logic error object to throw.
template<typename TContainer, typename TKey>
LogicError invalidContainerKeyFactoryContext();

//! @brief Construct a logic error object that asserts that the factory context for values of a key-based container is missing.
//! @tparam TContainer The key-based container type.
//! @tparam TValue The value type.
//! @return A logic error object to throw.
template<typename TContainer, typename TValue>
LogicError missingContainerValueFactoryContext();

//! @brief Construct a logic error object that asserts that the factory context for values of a key-based container is invalid.
//! @tparam TContainer The key-based container type.
//! @tparam TValue The value type.
//! @return A logic error object to throw.
template<typename TContainer, typename TValue>
LogicError invalidContainerValueFactoryContext();

//! @brief Construct a logic error object that asserts that the specified size of the container on save doesn't match the actual one.
//! This error is usually thrown by decorators that serialize resizable containers without size information.
//! @tparam TContainer The container type.
//! @param t_actualSize The actual size of the container.
//! @param t_expectedSize The expected size of the container.
//! @return A logic error object to throw.
template<typename TContainer>
LogicError wrongSizeOnSave(std::size_t t_actualSize, std::size_t t_expectedSize);
}

#include "error_helpers.inl"
