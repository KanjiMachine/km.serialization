//!
//! @file   archives/common.h
//! @author KanjiMachine
//! @brief  Implementation details shared by JSON archives.
//!

#pragma once

// KM.Common
#include <KM/StringView.h>

namespace km::serialization::json_archive_constants
{
//! @brief The prefix used to identify blob data stored as Base64-encoded string.
constexpr ConstStringView kBase64BlobPrefix = "base64:"_sv;
}
