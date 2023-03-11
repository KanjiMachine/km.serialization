//!
//! @file   KM/Serialization/Interfaces/Container.h
//! @author KanjiMachine
//! @brief  Container serialization.
//!

#pragma once

#include "../Traits.h"

// C++
#include <cstddef>

namespace km::serialization
{
struct IArchive;
}

namespace km::serialization
{
//! @brief Interface for container serialization.
//! Archives MAY implement native support for this interface in order to customize and/or optimize the serialization of containers.
//! This interface must always be serialized as non-const object, because SerializeNextElement() might change the internal state of the decorator (e.g. internal iterators).
struct IContainer
{
public:
	virtual ~IContainer() noexcept {}

	//! @brief Check whether size information should be serialized or not.
	//! @return true if the size should be serialized; false otherwise.
	bool IncludeSize() const noexcept;

	//! @brief Get the container size.
	//! @return The container size.
	virtual std::size_t GetSize() const noexcept = 0;

	//! @brief Resize the container.
	//! This method will be called ONLY during input serialization if size info is included and the restored size doesn't match the current size.
	//! If the container cannot be resized to the specified size (e.g. operation not supported), then the method MUST throw an appropriate serialization exception.
	//! @param t_newSize The new size of the container.
	virtual void Resize(std::size_t t_newSize) = 0;

	//! @brief Serialize the next element in the container.
	//! This method should serialize the next element's data through the archive.
	//! If the next element cannot be serialized, then a serialization exception (RuntimeError or LogicError) is thrown.
	//! @param t_archive The archive that will process the next element; it should be the same archive processing this object.
	virtual void SerializeNextElement(IArchive& t_archive) = 0;

protected:
	//! @brief Initialize the container interface properties.
	//! @param t_includeSize Whether or not size information should be included in the serialized data.
	explicit IContainer(bool t_includeSize) noexcept;

private:
	bool m_includeSize;
};

//! @brief Fallback serialization function used if the archive doesn't handle IContainer.
//! @param t_archive The archive to serialize through.
//! @param t_container The container to serialize.
//! @return true on success; false otherwise.
KM_SERIALIZATION_API void serialize(IArchive& t_archive, IContainer& t_container);
}

KM_SERIALIZATION_DISABLE_CONST(km::serialization::IContainer)

#include "Container.inl"
