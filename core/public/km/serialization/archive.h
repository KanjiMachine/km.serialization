//!
//! \file   km/serialization/archive.h
//! \author KanjiMachine
//! \brief  Serialization archive interface.
//!

#pragma once

// C++
#include <string>
#include <type_traits>

// km.common
#include <km/bit_mask.h>

// km.type_id
#include <km/type_id.h>

#include "traits.h"

namespace km::serialization
{
class context;
template<typename T>
class exclusive_context_access;
class section;
class stack_frame;
}

namespace km::serialization
{

//! \brief Archive capabilities.
enum class archive_capability
{
	//! \brief The archive is an output archive.
	output = bit(0),
	//! \brief The archive is an input archive.
	input = bit(1),
	//! \brief The archive is a stream archive.
	stream = bit(2),
	//! \brief The archive is a flat archive.
	//! \note 'archive::enter_section()' and 'archive::exit_section()' is never called for such archives, even if a named section is created explicitly.
	//! Flat archives are also stream archives.
	flat = stream | bit(3),
	//! \brief The archive is a binary archive.
	//! \note If this capability is absent, then the archive is a text archive.
	binary = bit(4)
};
KM_DEFINE_BIT_MASK_TYPE(archive_capabilities, (archive_capability))

//! \brief Interface for serialization archives.
//! \details An archive object is responsible for HOW the data is stored (the format).
//! Archives can be either output archives (they receive data from objects) or input archives (they feed data to objects).
//! When serializing objects through archives, named sections can be created to organize the data in a hierarchical way. Inside a section, the order in which sub-sections are
//! serialized doesn't matter, as long as the names are unique within the same section and they match between input and output serialization.
//! Archives can either handle data types directly or delegate to the serialize function for the data type.
//! Archives can be optionally stream-based, where order of sections actually matters. Such archives are suitable for non-seekable stream-oriented channels like network sockets.
//! Archives can be optionally flat archives, where sections are ignored completely, organizing the data in a flat structure.
//! Archives are either text archives or binary archives; some types can use this information to decide whether to serialize using a text format or a binary format.
//! Usually, archive implementations aren't responsible of WHERE the data is stored, and they delegate such responsibility to the associated stream object.
class archive
{
	friend class context;
	template<typename T>
	friend class exclusive_context_access;
	friend class section;
	friend class stack_frame;

public:
	virtual ~archive() noexcept(false);

	//! \brief Check whether this archive is an output archive or not.
	//! \details Output archives are used to save the state of an object into serialized data.
	//! Output archives DON'T modify the object being serialized, with some limited exceptions like decorators and serialization interfaces.
	//! \return true if this archive is an output archive; false otherwise.
	bool is_output() const noexcept;

	//! \brief Check whether this archive is an input archive or not.
	//! \details Input archives are used to restore the state of an object from the serialized data.
	//! Input archives CAN modify the object being serialized.
	//! \return true if this archive is an input archive; false otherwise.
	bool is_input() const noexcept;

	//! \brief Check whether this archive is a stream archive or not.
	//! \details Stream archives requires data to be serialized in the exact same order between input and output (that is, the order of sections and values must match); re-arranging fields is not possible.
	//! \return true if this archive is a stream archive; false otherwise.
	bool is_stream() const noexcept;

	//! \brief Check whether this archive is a flat archive or not.
	//! \details Flat archives are stream archives that flatten the data hierarchy, ignoring section names.
	//! \return true if this archive is a flat archive; false otherwise.
	bool is_flat() const noexcept;

	//! \brief Check whether this archive is a binary archive or not.
	//! \details Serialization functions can use this info to decide whether to serialize as binary data or text data.
	//! \note This info is purely a hint, and serialization functions are not required to behave differently based on this information.
	//! \return true if this archive is a binary archive; false if it's a text archive.
	bool is_binary() const noexcept;

	//! \brief Serialize an object through this archive, inside the current section.
	//! \details Objects of const type can be serialized only by output archives; with input archives it will fail with an exception of type km::serialization::logic_error.
	//! Any exception thrown by process() or the serialize function of the type will pass through this method; if an exception is thrown (regardless of the type),
	//! then the logic cannot be recovered and the current serialization flow must be aborted; for this reason, serialization functions MUST NEVER catch exceptions
	//! thrown by this method.
	//! \param t_object The object to serialize.
	template<typename T, std::enable_if_t<traits::is_serializable_v<T>>* = nullptr>
	void operator()(T&& t_object);

	//! \brief Serialize an object through this archive, inside a named section.
	//! \details This method is equivalent to creating a named section followed by operator() with a single argument.
	//! \sa km::serialization::section
	//! \param t_object The object to serialize.
	//! \param t_key The name of the named section where the object will be serialized, encoded in UTF-8; if nullptr, then the object is serialized in the current scope (same as operator() with a single argument).
	template<typename T, std::enable_if_t<traits::is_serializable_v<T>>* = nullptr>
	void operator()(T&& t_object, char const* t_key);

	//! \brief Find a context object of a specific type.
	//! \tparam T The type of the context object to get; it cannot be a reference type.
	//! \return The first context object (starting from the most recent context) that is compatible with the given type on success; nullptr otherwise.
	template<typename T, std::enable_if_t<!std::is_reference_v<T>>* = nullptr>
	T* find_context() const noexcept;

protected:
	//! \brief Constructor that sets the archive's capabilities.
	//! \details The capabilities cannot be changed after construction.
	//! \param t_capabilities The archive's capabilities; if they're invalid (e.g. both 'input' and 'output' set), then an exception is thrown.
	explicit archive(archive_capabilities t_capabilities);

	//! \brief process an object.
	//! \details This method lets the archive handle directly the object being serialized.
	//! If the archive supports the object's type then it can handle its serialization internally and return true.
	//! If the archive doesn't support the object's type or it fails to process it, then the object and the internal state of the archive MUST remain unchanged, and this method MUST return false.
	//! If the archive encounters a fatal error while processing the object, then it MUST throw an exception of type km::serialization::runtime_error to make the serialization fail.
	//! Output archives MUST NOT modify the processed object, with the only exceptions being decorators and interfaces but only to the extent allowed by the decorator or interface class itself.
	//! \param t_object Pointer to the object to process; it is guaranteed to be valid.
	//! \param t_type_id ID of the object's type; it is guaranteed to be valid.
	//! \return true if the value was processed by the archive; false otherwise.
	virtual bool process(void* t_object, type_id t_type_id) = 0;

	//! \brief Create a new section.
	//! \details If the archive cannot create the section (e.g. an input archive doesn't find the matching data), then it MUST throw an exception of type km::serialization::runtime_error to make the serialization fail.
	//! This method is NEVER called for raw archives, so there's no need to reimplement it in such case.
	//! \param t_name The name of the new section; it is guaranteed to be a non-empty string.
	virtual void enter_section(char const* t_name);

	//! \brief Close the current section.
	//! \details If the archive cannot finalize the current section (e.g. IO error), then it MUST throw an exception of type km::serialization::runtime_error to make the serialization fail.
	//! This method is NEVER called if the serialization code inside the section throws an exception; in such case, the serialization logic cannot be recovered.
	//! This method is NEVER called for raw archives, so there's no need to reimplement it in such case.
	virtual void exit_section();

private:
	archive(archive const&) = delete;
	archive(archive&&) noexcept = delete;

	//! \brief Process an object with this archive, either directly or through its serialize function.
	//! \details Any exception thrown by process() or the serialize function of the type will pass through this method.
	//! \param t_object The object to process.
	template<typename T>
	void process_object(T& t_object);

	//! \brief Find a context of a given type.
	//! \param t_type_id The type identifier of the context to look for.
	//! \return A pointer to the first context of the given type on success; nullptr otherwise.
	context* find_context(cvr_type_id t_type_id) const noexcept;

	archive& operator=(archive const&) = delete;
	archive& operator=(archive&&) noexcept = delete;

private:
	archive_capabilities m_capabilities;
	context* m_context_list_head;
	stack_frame* m_stack_frame_list_head;
};

}

#include "archive.inl"
