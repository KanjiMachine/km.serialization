//!
//! @file   streams/file_stream.cc
//! @author KanjiMachine
//! @brief  Serialization stream backed up by a file in the file system.
//!

#include "streams/file_stream.h"

// C++
#include <cstdio>
#include <memory>
#include <string>

// km.common
#include <km/string_view_utils.h>

namespace km::serialization
{

namespace detail_file_stream
{

//! @brief Deleter class used with std::unique_ptr of std::FILE that takes care of closing the file.
class file_deleter
{
public:
	void operator()(std::FILE* t_file) const
	{
		std::fclose(t_file);
	}
};

//! @brief Extract the file open mode.
//! @param t_mode The mode parameter passed to file_stream's constructor.
//! @return The file open mode, without extra flags.
static file_stream_mode get_file_mode(file_stream_mode t_mode) noexcept
{
	// The file mode is stored in the first 2 bits.
	static_assert(static_cast<int>(file_stream_mode::read_only) < 4);
	static_assert(static_cast<int>(file_stream_mode::write_only) < 4);
	static_assert(static_cast<int>(file_stream_mode::read_write) < 4);
	static_assert(static_cast<int>(file_stream_mode::unbuffered) >= 4);
	return t_mode & file_stream_mode(3);
}

//! @brief Implementation-dependent file open.
//! @param t_file_path Path to the file to open.
//! @param t_mode The mode parameter passed to file_stream's constructor.
//! @param t_file Output parameter where to store an implementation-dependent file handle on success.
//! @param t_capabilities Output parameter where to store the stream's computed capabilities on success.
//! @return true if the file was opened successfully; false otherwise.
static bool open(const_string_view t_file_path, file_stream_mode t_mode, void*& t_file, stream_capabilities& t_capabilities)
{
	char const* open_mode;
	switch (get_file_mode(t_mode))
	{
	case file_stream_mode::read_only:
		t_capabilities.add(stream_capability::input);
		open_mode = "rb";
		break;

	case file_stream_mode::write_only:
		t_capabilities.add(stream_capability::output);
		open_mode = "wb";
		break;

	case file_stream_mode::read_write:
		t_capabilities.add(stream_capability::input | stream_capability::output);
		open_mode = "r+b";
		break;

	default:
		// Invalid mode. Don't open the file.
		return false;
	}

	std::string const file_path = to_std_string(t_file_path);
	std::unique_ptr<std::FILE, file_deleter> file{ std::fopen(file_path.c_str(), open_mode) };
	if (file == nullptr)
	{
		return false;
	}

	if (int(t_mode & file_stream_mode::unbuffered))
	{
		// Disable I/O buffering.
		if (std::setvbuf(file.get(), nullptr, _IONBF, 0) != 0)
		{
			return false;
		}
	}

	// File opened successfully.
	t_capabilities.add(stream_capability::seek);
	t_file = file.release();
	return true;
}

//! @brief Implementation-dependent file close.
//! @param t_file The implementation-dependent file handle.
static void close(void* t_file)
{
	auto const file = reinterpret_cast<std::FILE*>(t_file);
	std::fclose(file);
}

//! @brief Implementation-dependent file error state check.
//! @param t_file The implementation-dependent file handle.
//! @return true if the file has errors; false otherwise.
static bool has_error(void* t_file)
{
	auto const file = reinterpret_cast<std::FILE*>(t_file);
	return std::ferror(file) != 0;
}

//! @brief Implementation-dependent file size retrieval.
//! @param t_file The implementation-dependent file handle.
//! @return The file's size on success; 0 otherwise.
static std::size_t get_size(void* t_file)
{
	auto const file = reinterpret_cast<std::FILE*>(t_file);
	long const current_offset = std::ftell(file);
	if (std::fseek(file, 0, SEEK_END) != 0)
	{
		// std::fseek() failed.
		return 0;
	}
	std::size_t const file_size = std::ftell(file);
	std::fseek(file, current_offset, SEEK_SET);
	return file_size;
}

//! @brief Implementation-dependent file read.
//! @param t_file The implementation-dependent file handle.
//! @param t_buffer The input buffer where to store the data being read.
//! @return How many bytes have been read on success; 0 otherwise.
static std::size_t read(void* t_file, span<std::byte> t_buffer)
{
	auto const file = reinterpret_cast<std::FILE*>(t_file);
	return std::fread(t_buffer.get_data(), 1, t_buffer.get_size(), file);
}

//! @brief Implementation-dependent file write.
//! @param t_file The implementation-dependent file handle.
//! @param t_buffer The output buffer that contains the data to write.
//! @return How many bytes have been written on success; 0 otherwise.
static std::size_t write(void* t_file, span<std::byte const> t_buffer)
{
	auto const file = reinterpret_cast<std::FILE*>(t_file);
	return std::fwrite(t_buffer.get_data(), 1, t_buffer.get_size(), file);
}

//! @brief Implementation-dependent file flush.
//! @param t_file The implementation-dependent file handle.
static void flush(void* t_file)
{
	auto const file = reinterpret_cast<std::FILE*>(t_file);
	std::fflush(file);
}

//! @brief Implementation-dependent file cursor position retrieval.
//! @param t_file The implementation-dependent file handle.
//! @return The cursor's current position on success; 0 otherwise.
static std::size_t tell(void* t_file)
{
	auto const file = reinterpret_cast<std::FILE*>(t_file);
	return static_cast<std::size_t>(std::ftell(file));
}

//! @brief Implementation-dependent file cursor position change.
//! @param t_file The implementation-dependent file handle.
//! @param t_offset The offset to apply after the cursor's position has been manipulated according to the seek mode.
//! @param t_mode How to manipulate the cursor's position before applying the offset.
//! @return The new cursor's position on success; 0 otherwise.
static std::size_t seek(void* t_file, std::ptrdiff_t t_offset, seek_mode t_mode)
{
	int origin;
	switch (t_mode)
	{
	case seek_mode::offset:
		origin = SEEK_CUR;
		break;

	case seek_mode::start:
		origin = SEEK_SET;
		break;

	case seek_mode::end:
		origin = SEEK_END;
		break;

	default:
		// Invalid seek mode.
		return 0;
	}

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	if (std::fseek(file, static_cast<long>(t_offset), origin) != 0)
	{
		// std::fseek() failed.
		return 0;
	}

	return static_cast<std::size_t>(std::ftell(file));
}

}

//! @brief Struct used to forward the result of file_stream::open() to another constructor.
struct file_stream::info
{
	//! @brief Implementation-dependent file handle associated to the opened file.
	void* file = nullptr;

	//! @brief The computed stream capabilities.
	stream_capabilities capabilities;
};

file_stream::file_stream(const_string_view t_file_path, file_stream_mode t_mode) :
	file_stream{ open(t_file_path, t_mode) }
{
}

file_stream::file_stream(info t_info) :
	stream{ t_info.capabilities },
	m_file{ t_info.file }
{
}

file_stream::~file_stream()
{
	if (m_file)
	{
		detail_file_stream::close(m_file);
	}
}

bool file_stream::has_error() const
{
	if (m_file)
	{
		return detail_file_stream::has_error(m_file);
	}

	// File not opened is an error condition.
	return true;
}

std::size_t file_stream::get_size() const
{
	if (m_file)
	{
		return detail_file_stream::get_size(m_file);
	}

	return 0;
}

void file_stream::flush()
{
	if (m_file && is_output())
	{
		detail_file_stream::flush(m_file);
	}
}

std::size_t file_stream::read(span<std::byte> t_buffer)
{
	if (m_file && is_input())
	{
		return detail_file_stream::read(m_file, t_buffer);
	}

	return stream::read(t_buffer);
}

std::size_t file_stream::write(span<std::byte const> t_buffer)
{
	if (m_file && is_output())
	{
		return detail_file_stream::write(m_file, t_buffer);
	}

	return stream::write(t_buffer);
}

std::size_t file_stream::tell() const
{
	if (m_file && is_seekable())
	{
		return detail_file_stream::tell(m_file);
	}

	return stream::tell();
}

std::size_t file_stream::seek(std::ptrdiff_t t_offset, seek_mode t_mode)
{
	if (m_file && is_seekable())
	{
		return detail_file_stream::seek(m_file, t_offset, t_mode);
	}

	return stream::seek(t_offset, t_mode);
}

file_stream::info file_stream::open(const_string_view t_file_path, file_stream_mode t_mode)
{
	info stream_info;
	if (detail_file_stream::open(t_file_path, t_mode, stream_info.file, stream_info.capabilities))
	{
		return stream_info;
	}

	return {};
}

}
