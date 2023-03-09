//!
//! @file   KM/Serialization/IArchive.h
//! @author KanjiMachine
//! @brief  Serialization archive interface.
//!

#pragma once

#include "Traits.h"

// KM.Common
#include <KM/BitMask.h>

// KM.TypeId
#include <KM/TypeId.h>

// C++
#include <type_traits>

namespace km::serialization
{
class Context;
template<typename T>
class ExclusiveContextAccess;
class Section;
}

//! @brief Macro that can be used when failure of serializing a field should cause the serialization function to fail.
//! @param T_ARCHIVE The archive to serialize through.
//! @param ... The arguments to forward to IArchive::operator().
#define KM_SERIALIZE_OR_FAIL(T_ARCHIVE, ...) KM_SERIALIZE_OR_FAIL_(T_ARCHIVE, __VA_ARGS__)

namespace km::serialization
{
//! @brief Interface for serialization archives.
struct IArchive
{
	friend class Context;
	template<typename T>
	friend class ExclusiveContextAccess;
	friend class Section;

protected:
	//! @brief Archive capabilities.
	enum class ECapability
	{
		//! @brief The archive is an output archive.
		Output = 0,
		//! @brief The archive is an input archive.
		Input = bit(0)
	};
	KM_DEFINE_CLASS_BITMASK_TYPE(Capabilities, ECapability)

	//! @brief The result of a Process() call.
	enum class EProcessResult
	{
		//! @brief The archive didn't handle the type; the serialization function of the type will be invoked.
		Unhandled,
		//! @brief The archive handled the type and the object was serialized successfully.
		Success,
		//! @brief The archive handled the type, but serialization of the object failed.
		Failure
	};

public:
	virtual ~IArchive() noexcept {}

	//! @brief Check whether this archive is an output archive or not.
	//! Output archives are used to save the state of an object into serialized data.
	//! Output archives DON'T modify the object being serialized.
	//! @return true if this archive is an output archive; false otherwise.
	bool IsOutput() const noexcept;

	//! @brief Check whether this archive is an input archive or not.
	//! Input archives are used to restore the state of an object from the serialized data.
	//! Input archives CAN modify the object being serialized.
	//! @return true if this archive is an input archive; false otherwise.
	bool IsInput() const noexcept;

	//! @brief Serialize an object through this archive.
	//! The object's type must be serializable; in order for a type T to be serializable, it must provide ONLY ONE of the following:
	//! - Member serialize function (intrusive serialization) with signature: bool T::Serialize(IArchive&);
	//! - Non-member serialize function (non-intrusive serialization) with signature: bool serialize(IArchive&, T&); the function must be visible via ADL.
	//! Objects of const type can be serialized only by output archives; it will fail on input archives.
	//! @param t_object The object to serialize.
	//! @param t_szKey The key that identifies the scope of the serialized object; if nullptr, then the object is serialized in the current scope.
	//! @return true if the object was serialized successfully; false otherwise.
	template<typename T, typename = std::enable_if_t<traits::kIsSerializable<T>>>
	bool operator()(T&& t_object, char const* t_szKey = nullptr);

	//! @brief Get a context object of a specific type.
	//! @tparam T The type of the context object to get; it cannot be a reference type.
	//! @return The first context object (starting from the most recent context) that is compatible with the given type on success; nullptr otherwise.
	template<typename T, typename = std::enable_if_t<!std::is_reference_v<T>>>
	T* GetContext() const noexcept;

protected:
	//! @brief Constructor that sets the archive's capabilities.
	//! The capabilities cannot be changed after construction.
	//! @param t_capabilities The archive's capabilities.
	explicit IArchive(Capabilities t_capabilities) noexcept;

	//! @brief Process an object.
	//! This method lets the archive handle directly the object being serialized.
	//! If the archive supports the object's type then it can handle its serialization internally and return true.
	//! If the archive doesn't support the object's type or it fails to process it then it should keep its internal state unchanged and return false.
	//! Output archives MUST NOT modify the processed object.
	//! Input archives SHOULD modify the processed value, but only when the function returns true.
	//! @param t_pObject Pointer to the object to process; it is guaranteed to be valid.
	//! @param t_typeId ID of the object's type; it is guaranteed to be valid.
	//! @return A value describing how the archive handled the object.
	virtual EProcessResult Process(void* t_pObject, TypeId t_typeId) = 0;

	//! @brief Create a new section.
	//! Creating a section SHOULD always succeed with output archives.
	//! Input archives MUST refuse to create a section if the section doesn't exist in the serialized data.
	//! @param t_szName The name of the new section; it is guaranteed to be a non-empty string.
	//! @return true if the section was created; false otherwise.
	virtual bool EnterSection(char const* t_szName) = 0;

	//! @brief Close the current section.
	//! This method MUST succeed regardless of the archive type.
	virtual void ExitSection() = 0;

private:
	template<typename T>
	bool ProcessObject(T& t_object);

	Context* FindContext(CvrTypeId t_typeId) const noexcept;

private:
	Capabilities m_capabilities;
	Context* m_pFirstContext;
};
}

#include "IArchive.inl"
