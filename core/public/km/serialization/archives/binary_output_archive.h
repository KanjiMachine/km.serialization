//!
//! \file   km/serialization/archives/binary_output_archive.h
//! \author KanjiMachine
//! \brief  Output serialization archive that serializes data in a flat binary format.
//!

#pragma once

// C++
#include <cstddef>

// km.common
#include <km/span.h>

#include "../archive.h"

namespace km::serialization
{
class stream;
}

namespace km::serialization
{

//! \brief Flat output serialization archive that serializes data in a compact binary format.
//! \details The data format is system-dependent without any guarantee of portability, so it's not suited for sharing data among different systems.
//! \sa binary_input_archive.
class binary_output_archive final : public archive
{
public:
	//! \brief Construct a binary output archive.
	//! \param t_output_stream The stream where to write the output data.
	KM_SERIALIZATION_API explicit binary_output_archive(stream& t_output_stream);

	binary_output_archive(binary_output_archive const&) = delete;
	binary_output_archive(binary_output_archive&&) noexcept = delete;
	KM_SERIALIZATION_API ~binary_output_archive();

	binary_output_archive& operator=(binary_output_archive const&) = delete;
	binary_output_archive& operator=(binary_output_archive&&) noexcept = delete;

protected:
	// archive
	virtual bool process(void* t_object, type_id t_type_id) override;
	// ~archive

private:
	//! \brief Write data.
	//! \param t_data The buffer containing the data to write; its length determines how many bytes to write.
	void write(span<std::byte const> t_data);

private:
	stream& m_output_stream;
};

}
