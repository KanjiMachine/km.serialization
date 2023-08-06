//!
//! @file   km/serialization/streams/file_stream.inl
//! @author KanjiMachine
//! @brief  Serialization stream backed up by a file in the file system.
//!

#pragma once

#include "file_stream.h"

namespace km::serialization
{

constexpr file_stream_mode operator|(file_stream_mode t_left, file_stream_mode t_right) noexcept
{
	return static_cast<file_stream_mode>(static_cast<int>(t_left) | static_cast<int>(t_right));
}

constexpr file_stream_mode operator&(file_stream_mode t_left, file_stream_mode t_right) noexcept
{
	return static_cast<file_stream_mode>(static_cast<int>(t_left) & static_cast<int>(t_right));
}

constexpr file_stream_mode operator~(file_stream_mode t_value) noexcept
{
	return static_cast<file_stream_mode>(~static_cast<int>(t_value));
}

}
