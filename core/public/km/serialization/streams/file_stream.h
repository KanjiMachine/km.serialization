//!
//! @file   km/serialization/streams/file_stream.h
//! @author KanjiMachine
//! @brief  Serialization stream backed up by a file in the file system.
//!

#pragma once

// C++
#include <optional>

// km.common
#include <km/string_view.h>

#include "../stream.h"

namespace km::serialization
{

//! @brief Open mode for file_stream.
enum class file_stream_mode
{
	//! @brief Open the file as read-only.
	//! In order to open the file successfully, the file must exist, and read access must be granted.
	//! The stream will be an input stream.
	read_only = 0,
	//! @brief Open the file as write-only.
	//! In order to open the file successfully, the file is not required to exist; if the file exists, then write access must be granted.
	//! The file's original content will be lost (truncated).
	//! The stream will be an output stream.
	write_only = 1,
	//! @brief Open the file as read-write.
	//! In order to open the file successfully, the file must exist, and read and write access must be granted.
	//! The stream will be an input and output stream.
	read_write = 2,
	//! @brief Hint the stream to avoid buffering read/write operations.
	//! If this option is not specified, then the stream will try to buffer read/write operations (if supported).
	//! Whether I/O buffering will be actually disabled by this option is implementation-defined.
	unbuffered = 4
};

constexpr file_stream_mode operator|(file_stream_mode t_left, file_stream_mode t_right) noexcept;
constexpr file_stream_mode operator&(file_stream_mode t_left, file_stream_mode t_right) noexcept;
constexpr file_stream_mode operator~(file_stream_mode t_value) noexcept;

//! @brief Serialization stream backed up by a file in the file system.
//! A file stream can be input, output, or both, depending on the open mode.
//! Whether the file stream is seekable or mappable depends on the file type and whether the implementation supports those operations;
//! regardless, streams created with file_stream_mode::write_only can't be mappable due to stream_capability::map implying stream_capability::input.
//! @warning If there's a race condition on the file in the file system, then the stream may behave incorrectly or provide wrong results.
class KM_SERIALIZATION_API file_stream final : public stream
{
	struct info;

public:
	//! @brief Create a file stream and open the file.
	//! @param t_file_path Path to the file to open.
	//! @param file_stream_mode The file open mode.
	explicit file_stream(const_string_view t_file_path, file_stream_mode t_mode);

	file_stream(file_stream const&) = delete;
	file_stream(file_stream&&) noexcept = delete;

	//! @brief Flush any pending data in the I/O buffer (if available), then close the file and destroy this file stream.
	~file_stream();

	//! @brief Check if the stream encountered an error (e.g. failed to open file, I/O error etc.).
	//! The error state is never reset.
	//! @return true if the stream encountered an error; false otherwise.
	bool has_error() const;

	//! @brief Get the file's size in bytes.
	//! Whether this information is available or not depends on the file type and the stream's implementation; it has no relationship with the seekable capability of the stream.
	//! If I/O is buffered, then this value might not match the size of the actual file on disk.
	//! The value returned by this method might be different than the position obtained after seeking to the end of the file (if supported).
	//! @return An optional containing the file's size if the information is available; an empty optional otherwise.
	std::optional<std::size_t> get_size() const;

	//! @brief Flush pending output data.
	//! It has no effect if this stream is not a buffered output stream or there's no data to flush.
	//! The I/O buffer is flushed automatically before destroying the stream.
	void flush();

	// stream
	virtual std::size_t read(span<std::byte> t_buffer) override;
	virtual std::size_t write(span<std::byte const> t_buffer) override;
	virtual std::size_t tell() const override;
	virtual std::size_t seek(std::ptrdiff_t t_offset, seek_mode t_mode) override;
	virtual span<std::byte> map(std::size_t t_offset, std::size_t t_length);
	virtual span<std::byte const> map_read_only(std::size_t t_offset, std::size_t t_length);
	virtual bool unmap(span<std::byte const> t_buffer);
	// ~stream

	file_stream& operator=(file_stream const&) = delete;
	file_stream& operator=(file_stream&&) noexcept = delete;

private:
	file_stream(info t_info);

	//! @brief Open a file.
	//! @param t_file_path Path to the file to open.
	//! @param file_stream_mode The file open mode.
	//! @return An implementation-defined struct containing information about the opened file.
	static info open(const_string_view t_file_path, file_stream_mode t_mode);

private:
	void* m_file;
};

}

#include "file_stream.inl"
