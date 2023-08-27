//!
//! @file   streams/file_stream.cc
//! @author KanjiMachine
//! @brief  Serialization stream using a file system file as backing storage.
//!

#include "streams/file_stream.h"

// C++
#include <cstdio>
#include <memory>
#include <string>

// km.common
#include <km/string_view_utils.h>

// Implementation-specific
#if KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

// C++
#include <vector>

// Platform
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

// km.common
#include <km/math_utils.h>

#include "buffered_file.h"

#if defined(_XOPEN_UNIX) || defined(_POSIX_SHARED_MEMORY_OBJECTS)
//! @brief km::serialization::stream_capability::map is supported.
#define KM_SERIALIZATION_FILE_STREAM_CAN_MAP 1
#endif

#elif KM_SERIALIZATION_FILE_STREAM_USE_WINDOWS_API

// Platform
#include <Windows.h>
// Windows API defines min() and max() as macros, which causes a compiler error when calling std::min() and std::max() (in buffered_file.inl).
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

// km.common
#include <km/math_utils.h>
#include <km/platform.h>

#include "buffered_file.h"

#if KM_PLATFORM_CYGWIN
// Platform
#include <sys/cygwin.h>
#endif

#endif

namespace km::serialization
{

namespace detail_file_stream
{

#if KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

//! @brief Deleter class used with std::unique_ptr of std::FILE that takes care of closing the file.
class file_deleter
{
public:
	void operator()(std::FILE* t_file) const
	{
		std::fclose(t_file);
	}
};

#elif KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

//! @brief Low-level file I/O implementation via POSIX API.
class posix_file : public streams_utils::buffered_file<posix_file>
{
	using _base = streams_utils::buffered_file<posix_file>;
	friend class streams_utils::buffered_file<posix_file>;

public:
	posix_file(int t_fd) :
		_base{},
		m_fd{ t_fd }
	{
	}

	~posix_file()
	{
		cleanup();
		// Close the file descriptor.
		::close(m_fd);
	}

private:
	//! @brief Read implementation for buffered_file.
	//! @param t_input_buffer Pointer to the input buffer.
	//! @param t_amount Length of the input buffer.
	//! @return The amount of bytes read on success; 0 otherwise (m_has_error must be set).
	std::size_t do_read(std::byte* t_input_buffer, std::size_t t_amount)
	{
		::ssize_t const bytes_read = ::read(m_fd, t_input_buffer, t_amount);
		if (bytes_read < 0)
		{
			// ::read() failed.
			set_error();
			return 0;
		}

		return static_cast<std::size_t>(bytes_read);
	}

	//! @brief Write implementation for buffered_file.
	//! @param t_output_buffer Pointer to the output buffer.
	//! @param t_amount Length of the output buffer.
	//! @return The amount of bytes written on success; 0 otherwise (m_has_error must be set).
	std::size_t do_write(std::byte const* t_output_buffer, std::size_t t_amount)
	{
		::ssize_t const bytes_written = ::write(m_fd, t_output_buffer, t_amount);
		if (bytes_written < 0)
		{
			// ::write() failed.
			set_error();
			return 0;
		}

		return static_cast<std::size_t>(bytes_written);
	}

	//! @brief Seek implementation for buffered_file.
	//! @param t_offset The seek offset.
	//! @param t_mode The seek mode.
	//! @return The new offset on success; 0 otherwise (m_has_error must be set).
	std::size_t do_seek(std::ptrdiff_t t_offset, seek_mode t_mode)
	{
		int whence;
		switch (t_mode)
		{
		case seek_mode::offset:
			whence = SEEK_CUR;
			break;

		case seek_mode::start:
			whence = SEEK_SET;
			break;

		case seek_mode::end:
			whence = SEEK_END;
			break;

		default:
			// Invalid seek mode.
			set_error();
			return 0;
		}

		::off_t const new_position = ::lseek(m_fd, static_cast<::off_t>(t_offset), whence);
		if (new_position == static_cast<::off_t>(-1))
		{
			// ::lseek() failed.
			set_error();
			return 0;
		}

		return static_cast<std::size_t>(new_position);
	}

	//! @brief Stream flush implementation for buffered_file.
	//! @return true if the operation succeeded; false otherwise.
	bool do_flush_stream()
	{
		return ::syncfs(m_fd) == 0;
	}

	//! @brief Map implementation for buffered_file.
	//! @param t_offset The offset from the beginning of the file where the mapping should start.
	//! @param t_length The length of the area to map.
	//! @param t_can_write Whether the mapped region should be writable.
	//! @return A pointer to the beginning of the memory-mapped region on success; nullptr otherwise.
	void* do_map(std::size_t t_offset, std::size_t t_length, bool t_can_write)
	{
		void* const mapped_address = ::mmap(nullptr, t_length, PROT_READ | (t_can_write * PROT_WRITE), MAP_SHARED, m_fd, static_cast<::off_t>(t_offset));
		if (mapped_address == MAP_FAILED)
		{
			// ::mmap() failed.
			return nullptr;
		}

		return mapped_address;
	}

	//! @brief Unmap implementation for buffered_file.
	//! @param t_address Pointer to the beginning of the range to unmap.
	//! @param t_length Length of the range to unmap.
	//! @return true if the range was unmapped successfully, even if the mapping didn't exist; false if an error occurred.
	bool do_unmap(void* t_address, std::size_t t_length)
	{
		return ::munmap(t_address, t_length) == 0;
	}

	//! @brief Memory-mapped I/O flush implementation for buffered_file.
	//! @param t_address Pointer to the beginning of the range to flush.
	//! @param t_length Length of the range to flush.
	//! @return true if the operation succeeded; false otherwise.
	bool do_flush_mmio(void* t_address, std::size_t t_length)
	{
		return ::msync(t_address, t_length, MS_SYNC | MS_INVALIDATE) == 0;
	}

	//! @brief Get the alignment requirements for offsets of memory-mapped regions.
	//! @return The alignment value.
	static std::uintptr_t get_map_alignment() noexcept
	{
		// This value doesn't change for the entire lifetime of the program, so we can cache it.
		static std::uintptr_t map_alignment = static_cast<std::uintptr_t>(::sysconf(_SC_PAGESIZE));
		return map_alignment;
	}

private:
	//! @brief The file descriptor.
	int m_fd;
};

#elif KM_SERIALIZATION_FILE_STREAM_USE_WINDOWS_API

//! @brief Struct representing an open Windows file.
class windows_file : public streams_utils::buffered_file<windows_file>
{
	using _base = streams_utils::buffered_file<windows_file>;
	friend class streams_utils::buffered_file<windows_file>;

public:
	windows_file(::HANDLE t_handle) :
		_base{},
		m_handle{ t_handle },
		m_file_mapping_handle{ INVALID_HANDLE_VALUE }
	{
	}

	~windows_file()
	{
		cleanup();
		if (m_file_mapping_handle != INVALID_HANDLE_VALUE)
		{
			// Close the file mapping handle.
			::CloseHandle(m_file_mapping_handle);
		}
		// Close the file handle.
		::CloseHandle(m_handle);
	}

private:
	//! @brief Read implementation for buffered_file.
	//! @param t_input_buffer Pointer to the input buffer.
	//! @param t_amount Length of the input buffer.
	//! @return The amount of bytes read on success; 0 otherwise (m_has_error must be set).
	std::size_t do_read(std::byte* t_input_buffer, std::size_t t_amount)
	{
		::DWORD bytes_read;
		if ((::ReadFile(m_handle, t_input_buffer, static_cast<::DWORD>(t_amount), &bytes_read, NULL) == FALSE) && (::GetLastError() != NO_ERROR))
		{
			// ::ReadFile() failed.
			set_error();
			return 0;
		}

		return static_cast<std::size_t>(bytes_read);
	}

	//! @brief Write implementation for buffered_file.
	//! @param t_output_buffer Pointer to the output buffer.
	//! @param t_amount Length of the output buffer.
	//! @return The amount of bytes written on success; 0 otherwise (m_has_error must be set).
	std::size_t do_write(std::byte const* t_output_buffer, std::size_t t_amount)
	{
		::DWORD bytes_written;
		if ((::WriteFile(m_handle, t_output_buffer, static_cast<::DWORD>(t_amount), &bytes_written, NULL) == FALSE) && (::GetLastError() != NO_ERROR))
		{
			// ::WriteFile() failed.
			set_error();
			return 0;
		}

		return static_cast<std::size_t>(bytes_written);
	}

	//! @brief Seek implementation for buffered_file.
	//! @param t_offset The seek offset.
	//! @param t_mode The seek mode.
	//! @return The new offset on success; 0 otherwise (m_has_error must be set).
	std::size_t do_seek(std::ptrdiff_t t_offset, seek_mode t_mode)
	{
		::DWORD move_method;
		switch (t_mode)
		{
		case seek_mode::offset:
			move_method = FILE_CURRENT;
			break;

		case seek_mode::start:
			move_method = FILE_BEGIN;
			break;

		case seek_mode::end:
			move_method = FILE_END;
			break;

		default:
			// Invalid mode.
			set_error();
			return 0;
		}

		if constexpr (sizeof(std::ptrdiff_t) > sizeof(::LONG))
		{
			// This is Windows-specific code, so portability is not a concern.
			::LARGE_INTEGER offset;
			offset.QuadPart = static_cast<::LONGLONG>(t_offset);
			offset.LowPart = ::SetFilePointer(m_handle, offset.LowPart, &offset.HighPart, move_method);
			if ((offset.LowPart == INVALID_SET_FILE_POINTER) && (::GetLastError() != NO_ERROR))
			{
				// ::SetFilePointer() failed.
				set_error();
				return 0;
			}

			return static_cast<std::size_t>(offset.QuadPart);
		}
		else
		{
			::DWORD const new_offset = ::SetFilePointer(m_handle, static_cast<::LONG>(t_offset), NULL, move_method);
			if ((new_offset == INVALID_SET_FILE_POINTER) && (::GetLastError() != NO_ERROR))
			{
				// ::SetFilePointer() failed.
				set_error();
				return 0;
			}

			return static_cast<std::size_t>(new_offset);
		}

		auto offset_high = static_cast<::DWORD>(t_offset);
	}

	//! @brief Stream flush implementation for buffered_file.
	//! @return true if the operation succeeded; false otherwise.
	bool do_flush_stream()
	{
		return ::FlushFileBuffers(m_handle) != FALSE;
	}

	//! @brief Map implementation for buffered_file.
	//! @param t_offset The offset from the beginning of the file where the mapping should start.
	//! @param t_length The length of the area to map.
	//! @param t_can_write Whether the mapped region should be writable.
	//! @return A pointer to the beginning of the memory-mapped region on success; nullptr otherwise.
	void* do_map(std::size_t t_offset, std::size_t t_length, bool t_can_write)
	{
		if (m_file_mapping_handle == INVALID_HANDLE_VALUE)
		{
			// Create the file mapping (only the first time).
			m_file_mapping_handle = ::CreateFileMappingA(
				m_handle,
				NULL,
				t_can_write ? PAGE_READWRITE : PAGE_READONLY,
				0,
				0,
				NULL);
			if (m_file_mapping_handle == NULL)
			{
				// ::CreateFileMappingA() failed.
				m_file_mapping_handle = INVALID_HANDLE_VALUE;
				return nullptr;
			}
		}

		::ULARGE_INTEGER offset;
		offset.QuadPart = static_cast<::ULONGLONG>(t_offset);
		return ::MapViewOfFile(
			m_file_mapping_handle,
			FILE_MAP_READ | (FILE_MAP_WRITE * t_can_write),
			offset.HighPart,
			offset.LowPart,
			static_cast<::SIZE_T>(t_length)
		);
	}

	//! @brief Unmap implementation for buffered_file.
	//! @param t_address Pointer to the beginning of the range to unmap.
	//! @param t_length Length of the range to unmap.
	//! @return true if the range was unmapped successfully, even if the mapping didn't exist; false if an error occurred.
	bool do_unmap(void* t_address, std::size_t /*t_length*/)
	{
		return ::UnmapViewOfFile(t_address) != FALSE;
	}

	//! @brief Memory-mapped I/O flush implementation for buffered_file.
	//! @param t_address Pointer to the beginning of the range to flush.
	//! @param t_length Length of the range to flush.
	//! @return true if the operation succeeded; false otherwise.
	bool do_flush_mmio(void* t_address, std::size_t t_length)
	{
		return ::FlushViewOfFile(t_address, static_cast<::SIZE_T>(t_length)) != FALSE;
	}

	//! @brief Get the alignment requirements for offsets of memory-mapped regions.
	//! @return The alignment value.
	static std::uintptr_t get_map_alignment() noexcept
	{
		// This value doesn't change for the entire lifetime of the program, so we can cache it.
		static auto map_alignment = (
			[]
			{
				::SYSTEM_INFO system_info;
				::GetSystemInfo(&system_info);
				return static_cast<std::uintptr_t>(system_info.dwAllocationGranularity);
			}
		)();
		return map_alignment;
	}

private:
	//! @brief The file handle.
	::HANDLE m_handle;

	//! @brief The handle for the file mapping.
	::HANDLE m_file_mapping_handle;
};

#endif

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
#if KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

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

#elif KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

#if KM_SERIALIZATION_FILE_STREAM_CAN_MAP
	bool can_map_if_supported = true;
#endif
	bool is_rw = false;
	int open_flags = 0;
	int create_flags = 0;
	switch (get_file_mode(t_mode))
	{
	case file_stream_mode::read_only:
		t_capabilities.add(stream_capability::input);
		open_flags = O_RDONLY;
		break;

	case file_stream_mode::write_only:
#if KM_SERIALIZATION_FILE_STREAM_CAN_MAP
		// stream_capability::map implies stream_capability::input, which we don't want in a write-only stream.
		can_map_if_supported = false;
#endif
		t_capabilities.add(stream_capability::output);
		open_flags = O_WRONLY | O_CREAT | O_TRUNC;
		create_flags = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH;
		break;

	case file_stream_mode::read_write:
		t_capabilities.add(stream_capability::input | stream_capability::output);
		is_rw = true;
		open_flags = O_RDWR;
		break;

	default:
		// Invalid mode. Don't open the file.
		return false;
	}

	std::string const file_path = to_std_string(t_file_path);
	int fd = ::open(file_path.c_str(), open_flags, create_flags);
	if (fd < 0)
	{
		return false;
	}

	auto file = std::make_unique<posix_file>(fd);
	if (is_rw)
	{
		file->set_rw();
	}

	// Get some more info via ::fstat().
	struct ::stat file_stat;
	if (::fstat(fd, &file_stat) != 0)
	{
		return false;
	}

	// Determine capabilities and additional info based on file type.
	if (S_ISREG(file_stat.st_mode)
#ifdef _POSIX_SHARED_MEMORY_OBJECTS
		|| S_TYPEISSHM(&file_stat)
#endif
#ifdef _POSIX_TYPED_MEMORY_OBJECTS
		|| S_TYPEISTMO(&file_stat)
#endif
	)
	{
		// Regular files, shared memory objects and typed memory objects can be seeked and memory-mapped safely.
		t_capabilities.add(
			stream_capability::seek
#if KM_SERIALIZATION_FILE_STREAM_CAN_MAP
			| (stream_capability::map * can_map_if_supported)
#endif
		);
		file->set_seekable();
		file->set_file_size(static_cast<std::size_t>(file_stat.st_size));
	}
	else if (S_ISBLK(file_stat.st_mode))
	{
		// Block devices are seekable, but cannot be memory-mapped safely on all POSIX systems (e.g. Linux doesn't allow it).
		t_capabilities.add(stream_capability::seek);
		file->set_seekable();
	}
	else if (S_ISCHR(file_stat.st_mode) || S_ISFIFO(file_stat.st_mode) || S_ISSOCK(file_stat.st_mode))
	{
		// Pipes and sockets can't be seeked nor memory-mapped, they are true "streams".
		// Character devices can't be memory-mapped, and seeking is conditionally supported depending on the device itself.
		// Since there's no way to determine in a generic way if a character device is seekable, we decide to not allow it.
	}
	else
	{
		// File type not supported.
		return false;
	}

	if (int(t_mode & file_stream_mode::unbuffered) == 0)
	{
		// Enable buffered I/O.
		file->setup_io_buffers(static_cast<std::size_t>(file_stat.st_blksize));
	}

	t_file = file.release();
	return true;

#elif KM_SERIALIZATION_FILE_STREAM_USE_WINDOWS_API

	bool is_rw = false;
	bool can_map_if_supported = true;
	::DWORD desired_access = 0;
	::DWORD creation_disposition = 0;
	switch (get_file_mode(t_mode))
	{
	case file_stream_mode::read_only:
		t_capabilities.add(stream_capability::input);
		desired_access = GENERIC_READ;
		creation_disposition = OPEN_EXISTING;
		break;

	case file_stream_mode::write_only:
		// stream_capability::map implies stream_capability::input, which we don't want in a write-only stream.
		can_map_if_supported = false;
		t_capabilities.add(stream_capability::output);
		desired_access = GENERIC_WRITE;
		creation_disposition = CREATE_ALWAYS;
		break;

	case file_stream_mode::read_write:
		t_capabilities.add(stream_capability::input | stream_capability::output);
		is_rw = true;
		desired_access = GENERIC_READ | GENERIC_WRITE;
		creation_disposition = OPEN_EXISTING;
		break;

	default:
		// Invalid mode. Don't open the file.
		return false;
	}

#if KM_PLATFORM_CYGWIN
	// ::CreateFileA() requires a Windows path, but t_file_path is a Cygwin path.
	// Convert it to a Windows path.
	std::string const cygwin_file_path = to_std_string(t_file_path);
	::ssize_t const windows_path_length = ::cygwin_conv_path(CCP_POSIX_TO_WIN_A | CCP_ABSOLUTE, cygwin_file_path.c_str(), nullptr, 0);
	if (windows_path_length < 0)
	{
		// An error occurred.
		return false;
	}

	std::string file_path(static_cast<std::size_t>(windows_path_length), '\0');
	if (::cygwin_conv_path(CCP_POSIX_TO_WIN_A | CCP_ABSOLUTE, cygwin_file_path.c_str(), file_path.data(), file_path.length()) < 0)
	{
		// An error occurred.
		return false;
	}
#else
	std::string const file_path = to_std_string(t_file_path);
#endif
	// Directories won't be opened due to the lack of FILE_FLAG_BACKUP_SEMANTICS.
	::HANDLE const file_handle = ::CreateFileA(
		file_path.c_str(),
		desired_access,
		FILE_SHARE_READ | FILE_SHARE_WRITE,
		NULL,
		creation_disposition,
		FILE_FLAG_SEQUENTIAL_SCAN,
		NULL);
	if ((file_handle == INVALID_HANDLE_VALUE) && (::GetLastError() != NO_ERROR))
	{
		return false;
	}

	auto file = std::make_unique<windows_file>(file_handle);
	if (is_rw)
	{
		file->set_rw();
	}

	// Get basic file information.
	bool is_regular_file_or_device;
	switch (::GetFileType(file_handle))
	{
	case FILE_TYPE_CHAR:
	case FILE_TYPE_PIPE:
		// Character device or named pipe.
		is_regular_file_or_device = false;
		break;

	case FILE_TYPE_DISK:
		// Regular file or device.
		is_regular_file_or_device = true;
		break;

	default:
		// Unknown or unsupported file type.
		return false;
	}

	if (is_regular_file_or_device)
	{
		// Get extended file information.
		// If the call fails, then we assume it's a device.
		::FILE_STANDARD_INFO standard_info;
		if (::GetFileInformationByHandleEx(file_handle, ::FileStandardInfo, &standard_info, sizeof(::FILE_STANDARD_INFO)) != FALSE)
		{
			// Regular file.
			file->set_file_size(static_cast<std::size_t>(standard_info.EndOfFile.QuadPart));
			if (can_map_if_supported)
			{
				t_capabilities.add(stream_capability::map);
			}
		}
		else
		{
			// Device.
			// ::GetFileInformationByHandleEx() might set an error. Clear it to avoid potential confusion with the next WinAPI calls.
			::SetLastError(NO_ERROR);
		}

		file->set_seekable();
		t_capabilities.add(stream_capability::seek);
	}

	if (int(t_mode & file_stream_mode::unbuffered) == 0)
	{
		// Enable buffered I/O.
		if (is_regular_file_or_device)
		{
			// Query the OS for the preferred buffer size.
			// Contrary to the first call, this one works for devices as well.
			::FILE_STORAGE_INFO storage_info;
			if ((::GetFileInformationByHandleEx(file_handle, ::FileStorageInfo, &storage_info, sizeof(::FILE_STORAGE_INFO)) == FALSE) && (::GetLastError() != NO_ERROR))
			{
				return false;
			}

			file->setup_io_buffers(static_cast<std::size_t>(storage_info.PhysicalBytesPerSectorForPerformance));
		}
		else
		{
			// Use a fixed buffer size for pipes.
			file->setup_io_buffers(static_cast<std::size_t>(BUFSIZ));
		}
	}

	// File opened successfully.
	t_file = file.release();
	return true;

#endif
}

//! @brief Implementation-dependent file close.
//! @param t_file The implementation-dependent file handle.
static void close(void* t_file)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	std::fclose(file);

#elif KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	delete file;

#elif KM_SERIALIZATION_FILE_STREAM_USE_WINDOWS_API

	auto const file = reinterpret_cast<windows_file*>(t_file);
	delete file;

#endif
}

//! @brief Implementation-dependent file error state check.
//! @param t_file The implementation-dependent file handle.
//! @return true if the file has errors; false otherwise.
static bool has_error(void* t_file)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	return std::ferror(file) != 0;

#elif KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->has_error();

#elif KM_SERIALIZATION_FILE_STREAM_USE_WINDOWS_API

	auto const file = reinterpret_cast<windows_file*>(t_file);
	return file->has_error();

#endif
}

//! @brief Implementation-dependent file size retrieval.
//! @param t_file The implementation-dependent file handle.
//! @return The file's size on success; 0 otherwise.
static std::optional<std::size_t> get_size(void* t_file)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	long const current_offset = std::ftell(file);
	if (std::fseek(file, 0, SEEK_END) != 0)
	{
		// std::fseek() failed.
		return std::nullopt;
	}
	std::size_t const file_size = std::ftell(file);
	std::fseek(file, current_offset, SEEK_SET);
	return std::make_optional(file_size);

#elif KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->get_file_size();

#elif KM_SERIALIZATION_FILE_STREAM_USE_WINDOWS_API

	auto const file = reinterpret_cast<windows_file*>(t_file);
	return file->get_file_size();

#endif
}

//! @brief Implementation-dependent file read.
//! @param t_file The implementation-dependent file handle.
//! @param t_buffer The input buffer where to store the data being read.
//! @return How many bytes have been read on success; 0 otherwise.
static std::size_t read(void* t_file, span<std::byte> t_buffer)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	return std::fread(t_buffer.get_data(), 1, t_buffer.get_size(), file);

#elif KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->read(t_buffer);

#elif KM_SERIALIZATION_FILE_STREAM_USE_WINDOWS_API

	auto const file = reinterpret_cast<windows_file*>(t_file);
	return file->read(t_buffer);

#endif
}

//! @brief Implementation-dependent file write.
//! @param t_file The implementation-dependent file handle.
//! @param t_buffer The output buffer that contains the data to write.
//! @return How many bytes have been written on success; 0 otherwise.
static std::size_t write(void* t_file, span<std::byte const> t_buffer)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	return std::fwrite(t_buffer.get_data(), 1, t_buffer.get_size(), file);

#elif KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->write(t_buffer);

#elif KM_SERIALIZATION_FILE_STREAM_USE_WINDOWS_API

	auto const file = reinterpret_cast<windows_file*>(t_file);
	return file->write(t_buffer);

#endif
}

//! @brief Implementation-dependent file cursor position retrieval.
//! @param t_file The implementation-dependent file handle.
//! @return The cursor's current position on success; 0 otherwise.
static std::size_t tell(void* t_file)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	return static_cast<std::size_t>(std::ftell(file));

#elif KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->get_cursor();

#elif KM_SERIALIZATION_FILE_STREAM_USE_WINDOWS_API

	auto const file = reinterpret_cast<windows_file*>(t_file);
	return file->get_cursor();

#endif
}

//! @brief Implementation-dependent file cursor position change.
//! @param t_file The implementation-dependent file handle.
//! @param t_offset The offset to apply after the cursor's position has been manipulated according to the seek mode.
//! @param t_mode How to manipulate the cursor's position before applying the offset.
//! @return The new cursor's position on success; 0 otherwise.
static std::size_t seek(void* t_file, std::ptrdiff_t t_offset, seek_mode t_mode)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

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

#elif KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	if (!file->move_cursor(t_offset, t_mode))
	{
		// Failed to move cursor.
		return 0;
	}
	return file->get_cursor();

#elif KM_SERIALIZATION_FILE_STREAM_USE_WINDOWS_API

	auto const file = reinterpret_cast<windows_file*>(t_file);
	if (!file->move_cursor(t_offset, t_mode))
	{
		// Failed to move cursor.
		return 0;
	}
	return file->get_cursor();

#endif
}

static span<std::byte> map(void* t_file, std::size_t t_offset, std::size_t t_length)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	// Not supported.
	return {};

#elif KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->map(t_offset, t_length, true);

#elif KM_SERIALIZATION_FILE_STREAM_USE_WINDOWS_API

	auto const file = reinterpret_cast<windows_file*>(t_file);
	return file->map(t_offset, t_length, true);

#endif
}

static span<std::byte const> map_read_only(void* t_file, std::size_t t_offset, std::size_t t_length)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	// Not supported.
	return {};

#elif KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->map(t_offset, t_length, false);

#elif KM_SERIALIZATION_FILE_STREAM_USE_WINDOWS_API

	auto const file = reinterpret_cast<windows_file*>(t_file);
	return file->map(t_offset, t_length, false);

#endif
}

static bool unmap(void* t_file, span<std::byte const> t_buffer)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	// Not supported.
	return false;

#elif KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->unmap(t_buffer);

#elif KM_SERIALIZATION_FILE_STREAM_USE_WINDOWS_API

	auto const file = reinterpret_cast<windows_file*>(t_file);
	return file->unmap(t_buffer);

#endif
}

//! @brief Implementation-dependent file flush.
//! @param t_file The implementation-dependent file handle.
//! @return true on success; false otherwise.
static bool flush(void* t_file)
{
#if KM_SERIALIZATION_FILE_STREAM_USE_ISO_C_API

	auto const file = reinterpret_cast<std::FILE*>(t_file);
	return std::fflush(file) == 0;

#elif KM_SERIALIZATION_FILE_STREAM_USE_POSIX_API

	auto const file = reinterpret_cast<posix_file*>(t_file);
	return file->flush();

#elif KM_SERIALIZATION_FILE_STREAM_USE_WINDOWS_API

	auto const file = reinterpret_cast<windows_file*>(t_file);
	return file->flush();

#endif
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

std::optional<std::size_t> file_stream::get_size() const
{
	if (m_file)
	{
		return detail_file_stream::get_size(m_file);
	}

	return std::nullopt;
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

span<std::byte> file_stream::map(std::size_t t_offset, std::size_t t_length)
{
	if (m_file && is_mappable() && is_output())
	{
		return detail_file_stream::map(m_file, t_offset, t_length);
	}

	return stream::map(t_offset, t_length);
}

span<std::byte const> file_stream::map_read_only(std::size_t t_offset, std::size_t t_length)
{
	if (m_file && is_mappable())
	{
		return detail_file_stream::map_read_only(m_file, t_offset, t_length);
	}

	return stream::map_read_only(t_offset, t_length);
}

bool file_stream::unmap(span<std::byte const> t_buffer)
{
	if (m_file && is_mappable())
	{
		return detail_file_stream::unmap(m_file, t_buffer);
	}

	return stream::unmap(t_buffer);
}

bool file_stream::flush()
{
	if (m_file)
	{
		return detail_file_stream::flush(m_file);
	}

	return false;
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

#ifdef KM_SERIALIZATION_FILE_STREAM_CAN_MAP
#undef KM_SERIALIZATION_FILE_STREAM_CAN_MAP
#endif
