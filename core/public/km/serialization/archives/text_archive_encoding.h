//!
//! \file   km/serialization/archives/text_archive_encoding.h
//! \author KanjiMachine
//! \brief  Encoding settings shared by text archives.
//!

#pragma once

namespace km::serialization
{

//! \brief The encoding of the text generated and/or parsed by text archives.
enum class text_archive_encoding
{
	//! \brief UTF-8.
	utf8,
	//! \brief UTF-16, little endian.
	utf16le,
	//! \brief UTF-16, big endian.
	utf16be,
	//! \brief UTF-32, little endian.
	utf32le,
	//! \brief UTF-32, big endian.
	utf32be
};

}
