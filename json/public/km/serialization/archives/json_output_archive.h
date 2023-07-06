//!
//! @file   km/serialization/archives/json_output_archive.h
//! @author KanjiMachine
//! @brief  Output archive based on the JSON standard.
//!

#pragma once

// KM.Serialization
#include <km/serialization/archive.h>
#include <km/serialization/stream.h>

// C++
#include <memory>

namespace km::serialization
{
//! @brief Output archive implementation that serializes data as JSON.
//! It's an RAII archive class, and as such, data is fully written into the stream only on destruction.
//! This class follows the design pattern of the KM.Serialization library (that is, it throws exceptions of appropriate type in case of errors).
//! Since data is finalized during destruction, it's possible that the destructor throws.
class KM_SERIALIZATION_JSON_API JsonOutputArchive final : public IArchive
{
	struct State;

public:
	//! @brief Create an archive.
	//! @param t_outputStream The stream where the JSON output will be written.
	//! @param t_indent How many characters to use for indentation (pretty printing). A negative value disables indentation, and the output will be written in the most compact way possible.
	//! @param t_indentWithTabs If t_indent >= 0, then it determines whether to use tabs instead of spaces for indentation.
	JsonOutputArchive(IStream& t_outputStream, int t_indent = -1, bool t_indentWithTabs = false);
	JsonOutputArchive(JsonOutputArchive const&) = delete;
	JsonOutputArchive(JsonOutputArchive&&) noexcept;
	~JsonOutputArchive() noexcept(false);

	JsonOutputArchive& operator=(JsonOutputArchive const&) = delete;
	JsonOutputArchive& operator=(JsonOutputArchive&&) = delete;

protected:
	// IArchive
	virtual bool Process(void* t_pObject, TypeId t_typeId) override;
	virtual void EnterSection(char const* t_szName) override;
	virtual void ExitSection() override;
	// ~IArchive

private:
	//! @brief The archive's internal state.
	std::unique_ptr<State> m_pState;
};
}
