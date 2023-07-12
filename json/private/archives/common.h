//!
//! @file   archives/common.h
//! @author KanjiMachine
//! @brief  Implementation details shared by JSON archives.
//!

#pragma once

// km.common
#include <km/string_view.h>

namespace km::serialization::json_archive_constants
{

//! @brief The prefix used to identify blob data stored as base64-encoded string.
constexpr const_string_view base64_blob_prefix = "base64:"_sv;

}
