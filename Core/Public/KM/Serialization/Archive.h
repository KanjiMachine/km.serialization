//!
//! @file   KM/Serialization/Archive.h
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

namespace km::serialization
{
//! @brief Interface for serialization archives.
//! An archive object is responsible for HOW the data is stored (the format).
//! Archives can be either output archives (they receive data from objects) or input archives (they feed data to objects).
//! When serializing objects through archives, named sections can be created to organize the data in a hierarchical way. Inside a section, the order in which sub-sections are
//! serialized doesn't matter, as long as the names are unique within the same section and they match between input and output serialization.
//! Archives can either handle data types directly or delegate to the serialize function for the data type.
//! Archives can be optionally stream-based, where order of sections actually matters. Such archives are suitable for non-seekable stream-oriented channels like network sockets.
//! Archives can be optionally raw archives, where sections are ignored completely, organizing the data in a flat structure. Such archives usually define compact binary formats.
//! Usually, archive implementations aren't responsible of WHERE the data is stored, and they delegate such responsibility to the associated stream object.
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
		Input = bit(0),
		//! @brief The archive is a stream archive.
		Stream = bit(1),
		//! @brief The archive is a raw archive.
		//! EnterSection() and ExitSection() are never called for such archives.
		Raw = bit(2)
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
	virtual ~IArchive() noexcept(false);

	//! @brief Check whether this archive is an output archive or not.
	//! Output archives are used to save the state of an object into serialized data.
	//! Output archives DON'T modify the object being serialized, with some limited exceptions like decorators and serialization interfaces.
	//! @return true if this archive is an output archive; false otherwise.
	bool IsOutput() const noexcept;

	//! @brief Check whether this archive is an input archive or not.
	//! Input archives are used to restore the state of an object from the serialized data.
	//! Input archives CAN modify the object being serialized.
	//! @return true if this archive is an input archive; false otherwise.
	bool IsInput() const noexcept;

	//! @brief Check whether this archive is a stream archive or not.
	//! Stream archives requires data to be serialized in the exact same order between input
	//! and output (that is, the order of sections and values must match), so re-arranging
	//! fields is not possible.
	//! @return true if this archive is a stream archive; false otherwise.
	bool IsStream() const noexcept;

	//! @brief Check whether this archive is a raw archive or not.
	//! Row archives are almost identical to stream archives, with the only difference that
	//! sections are completely ignored (they have no effect).
	//! @return true if this archive is a raw archive; false otherwise.
	bool IsRaw() const noexcept;

	//! @brief Serialize an object through this archive.
	//! The object's type must be serializable; in order for a type T to be serializable, it must provide ONLY ONE of the following:
	//! - Member serialize function (intrusive serialization) with signature: bool T::Serialize(IArchive&);
	//! - Non-member serialize function (non-intrusive serialization) with signature: bool serialize(IArchive&, T&); the function must be visible via ADL.
	//! Objects of const type can be serialized only by output archives; with input archives it will fail with an exception of type km::serialization::LogicError.
	//! Any exception thrown by Process() or the serialize function of the type will pass through this method; if an exception is thrown (regardless of the type),
	//! then the logic cannot be recovered and the current serialization flow must be aborted; for this reason, serialization functions MUST NEVER catch exceptions
	//! thrown by this method.
	//! @param t_object The object to serialize.
	//! @param t_szKey The key that identifies the scope of the serialized object; if nullptr, then the object is serialized in the current scope.
	template<typename T, typename = std::enable_if_t<traits::kIsSerializable<T>>>
	void operator()(T&& t_object, char const* t_szKey = nullptr);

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
	//! If the archive doesn't support the object's type or it fails to process it, then the object and the internal state of the archive MUST remain unchanged, and this method MUST return false.
	//! If the archive encounters a fatal error while processing the object, then it MUST throw an exception of type km::serialization::RuntimeError to make the serialization fail.
	//! Output archives MUST NOT modify the processed object, with the only exceptions being decorators and interfaces but only to the extent allowed by the decorator or interface class itself.
	//! @param t_pObject Pointer to the object to process; it is guaranteed to be valid.
	//! @param t_typeId ID of the object's type; it is guaranteed to be valid.
	//! @return true if the value was processed by the archive; false otherwise.
	virtual bool Process(void* t_pObject, TypeId t_typeId) = 0;

	//! @brief Create a new section.
	//! If the archive cannot create the section (e.g. an input archive doesn't find the matching data), then it MUST throw an exception of type km::serialization::RuntimeError to make the serialization fail.
	//! This method is NEVER called for raw archives, so there's no need to reimplement it in such case.
	//! @param t_szName The name of the new section; it is guaranteed to be a non-empty string.
	virtual void EnterSection(char const* t_szName);

	//! @brief Close the current section.
	//! If the archive cannot finalize the current section (e.g. IO error), then it MUST throw an exception of type km::serialization::RuntimeError to make the serialization fail.
	//! This method is NEVER called if the serialization code inside the section throws an exception; in such case, the serialization logic cannot be recovered.
	//! This method is NEVER called for raw archives, so there's no need to reimplement it in such case.
	virtual void ExitSection();

private:
	//! @brief Process an object with this archive, either directly or through its serialize function.
	//! Any exception thrown by Process() or the serialize function of the type will pass through this method.
	//! @param t_object The object to process.
	template<typename T>
	void ProcessObject(T& t_object);

	//! @brief Find a context of a given type.
	//! @param t_typeId The type identifier of the context to look for.
	//! @return A pointer to the first context of the given type on success; nullptr otherwise.
	Context* FindContext(CvrTypeId t_typeId) const noexcept;

private:
	Capabilities m_capabilities;
	Context* m_pFirstContext;
};
}

#include "Archive.inl"
