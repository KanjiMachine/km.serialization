//!
//! @file   km/serialization/archives/json_input_archive.h
//! @author KanjiMachine
//! @brief  Input archive based on the JSON standard.
//!

#pragma once

// KM.Serialization
#include <km/serialization/archive.h>
#include <km/serialization/stream.h>

// C++
#include <memory>

namespace km::serialization
{
//! @brief Input archive implementation that serializes data as JSON.
//! It's an RAII archive class, and as such, data is fully processed by the stream only on destruction.
//! This class follows the design pattern of the KM.Serialization library (that is, it throws exceptions of appropriate type in case of errors).
//! Since data is finalized during destruction, it's possible that the destructor throws.
class KM_SERIALIZATION_JSON_API JsonInputArchive final : public IArchive
{
	struct State;

public:
	//! @brief Create an archive.
	//! @param t_inputStream The stream from which JSON input will be read.
	JsonInputArchive(IStream& t_inputStream);
	JsonInputArchive(JsonInputArchive const&) = delete;
	JsonInputArchive(JsonInputArchive&&) noexcept;
	~JsonInputArchive();

protected:
	// IArchive
	virtual bool Process(void* t_pObject, TypeId t_typeId) override;
	virtual void EnterSection(char const* t_szName) override;
	virtual void ExitSection() override;
	// ~IArchive

private:
	std::unique_ptr<State> m_pState;
};
}
