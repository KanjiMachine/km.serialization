//!
//! @file   km/serialization/archives/binary_input_archive.h
//! @author KanjiMachine
//! @brief  Input serialization archive that deserializes data encoded in a binary format.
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
//! The data format is system-dependent without any guarantee of portability, so it's not suited for sharing data among different systems.
//! This class is the input counterpart of binary_output_archive.
class KM_SERIALIZATION_API binary_input_archive final : public archive
{
public:
	//! @brief Construct a binary input archive.
	//! @param t_input_stream The stream where to read the input data.
	binary_input_archive(stream& t_input_stream);

	binary_input_archive(binary_input_archive const&) = delete;
	binary_input_archive(binary_input_archive&&) noexcept;
	~binary_input_archive();

	binary_input_archive& operator=(binary_input_archive const&) = delete;
	binary_input_archive& operator=(binary_input_archive&&) noexcept = delete;

protected:
	// archive
	virtual bool process(void* t_object, type_id t_type_id) override;
	// ~archive

private:
	stream* m_input_stream;
};

}
