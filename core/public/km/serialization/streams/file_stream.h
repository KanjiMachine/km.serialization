//!
//! \file   km/serialization/streams/file_stream.h
//! \author KanjiMachine
//! \brief  Serialization stream using a file system file as backing storage.
//!

#pragma once

// km.common
#include <km/string_view.h>

#include "../stream.h"

namespace km::serialization
{

//! \brief Open mode for file_stream.
enum class file_stream_mode
{
	//! \brief Open the file as read-only.
	//! \details In order to open the file successfully, the file must exist, and read access must be granted.
	//! The stream will be an input stream.
	read_only = 0,
	//! \brief Open the file as write-only.
	//! \details In order to open the file successfully, the file is not required to exist; if the file exists, then write access must be granted.
	//! The file's original content will be lost (truncated).
	//! The stream will be an output stream.
	write_only = 1,
	//! \brief Open the file as read-write.
	//! \details In order to open the file successfully, the file must exist, and read and write access must be granted.
	//! The stream will be an input and output stream.
	read_write = 2,
	//! \brief Hint the stream to avoid buffering read/write operations.
	//! \details If this option is not specified, then the stream will try to buffer read/write operations (if supported).
	//! Whether I/O buffering will be actually disabled by this option is implementation-defined.
	unbuffered = 4
};

constexpr file_stream_mode operator|(file_stream_mode t_left, file_stream_mode t_right) noexcept;
constexpr file_stream_mode operator&(file_stream_mode t_left, file_stream_mode t_right) noexcept;
constexpr file_stream_mode operator~(file_stream_mode t_value) noexcept;
constexpr file_stream_mode& operator|=(file_stream_mode& t_left, file_stream_mode t_right) noexcept;
constexpr file_stream_mode& operator&=(file_stream_mode& t_left, file_stream_mode t_right) noexcept;

//! \brief Serialization stream using a file system file as backing storage.
//! \details Whether the file stream is seekable or mappable depends on the file type and whether the implementation supports those operations;
//! Streams created with file_stream_mode::write_only cannot be mappable due to stream_capability::map implying stream_capability::input.
//! \warning No guarantees of correct behavior are given if there's a race condition on the file.
class file_stream final : public stream
{
	struct info;

public:
	//! \brief Create a file stream.
	//! \param t_file_path Path to the file to open.
	//! \param file_stream_mode The file open mode.
	KM_SERIALIZATION_API explicit file_stream(const_string_view t_file_path, file_stream_mode t_mode);

	file_stream(file_stream const&) = delete;
	file_stream(file_stream&&) noexcept = delete;
	KM_SERIALIZATION_API ~file_stream();

	//! \brief Check if the stream encountered an error (e.g. failed to open file, I/O error etc.).
	//! \details The error state is never reset.
	//! \return true if the stream encountered an error; false otherwise.
	KM_SERIALIZATION_API bool has_error() const;

	//! \brief Get the file's size in bytes.
	//! \details Whether this information is available or not depends on the file type and the stream's implementation; it has no relationship with the seekable capability of the stream.
	//! If I/O is buffered, then this value might not match the size of the actual file on disk.
	//! The value returned by this method might be different than the position obtained after seeking to the end of the file (if supported).
	//! \return The file's size (a non-negative number) if the information is available; -1 otherwise.
	KM_SERIALIZATION_API stream_size get_size() const;

	// stream
	KM_SERIALIZATION_API virtual stream_size read(span<std::byte> t_buffer) override;
	KM_SERIALIZATION_API virtual stream_size write(span<std::byte const> t_buffer) override;
	KM_SERIALIZATION_API virtual stream_size tell() const override;
	KM_SERIALIZATION_API virtual stream_size seek(stream_size t_offset, seek_mode t_mode) override;
	KM_SERIALIZATION_API virtual span<std::byte> map(stream_size t_offset, stream_size t_length) override;
	KM_SERIALIZATION_API virtual span<std::byte const> map_read_only(stream_size t_offset, stream_size t_length) override;
	KM_SERIALIZATION_API virtual bool unmap(span<std::byte const> t_buffer) override;
	KM_SERIALIZATION_API virtual bool flush() override;
	// ~stream

	file_stream& operator=(file_stream const&) = delete;
	file_stream& operator=(file_stream&&) noexcept = delete;

private:
	file_stream(info t_info);

	static info open(const_string_view t_file_path, file_stream_mode t_mode);

private:
	void* m_file;
};

}

#include "file_stream.inl"
