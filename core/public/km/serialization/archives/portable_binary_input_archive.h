//!
//! @file   km/serialization/archives/portable_binary_input_archive.h
//! @author KanjiMachine
//! @brief  Input serialization archive that deserializes data encoded in a portable binary format.
//!

#pragma once

#include "../archive.h"

namespace km::serialization
{
class stream;
}

namespace km::serialization
{

//! @brief Raw input serialization archive that deserializes data encoded in a compact binary format.
//! This class can deserialize data produced by portable_binary_output_archive.
//! The same requirements and guidelines specified for portable_binary_output_archive apply to this archive as well.
//! Like with portable_binary_output_archive, some primitive serializable types might not be supported at all (like wchar_t), and some types might be conditionally supported (usually depending on the platform).
//! @see portable_binary_output_archive.
class KM_SERIALIZATION_API portable_binary_input_archive final : public archive
{
public:
	//! @brief Construct a portable binary input archive.
	//! @param t_input_stream The stream where to read the input data.
	portable_binary_input_archive(stream& t_input_stream);

	portable_binary_input_archive(portable_binary_input_archive const&) = delete;
	portable_binary_input_archive(portable_binary_input_archive&&) noexcept;
	~portable_binary_input_archive();

	portable_binary_input_archive& operator=(portable_binary_input_archive const&) = delete;
	portable_binary_input_archive& operator=(portable_binary_input_archive&&) noexcept = delete;

protected:
	// archive
	virtual bool process(void* t_object, type_id t_type_id) override;
	// ~archive

private:
	//! @brief Read an object from the input stream.
	//! @param t_object The parsed object.
	template<typename T>
	bool read(T& t_object);

private:
	stream* m_input_stream;
};

}
