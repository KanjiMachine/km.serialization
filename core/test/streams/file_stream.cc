//!
//! \file   streams/file_stream.cc
//! \author KanjiMachine
//! \brief  Unit tests for 'km::serialization::file_stream'.
//!

// C++
#include <filesystem>
#include <fstream>
#include <string>

// km.common
#include <km/span_utils.h>
#include <km/string_view_utils.h>

// km.serialization
#include <km/serialization/streams/file_stream.h>

// km.test
#include <km/test/framework.h>

#include "utils/common.h"

namespace km::serialization::unit_tests
{

//! \brief Get the path to the test file used by file stream tests.
//! \return The path to the test file.
std::string get_file_stream_test_file_path()
{
	const_string_view const tests_working_dir = test::dir();
	std::filesystem::path test_file_path{ tests_working_dir.cbegin(), tests_working_dir.cend() };
	test_file_path /= "km.serialization.streams.test_file.bin";
	return test_file_path.string();
}

// Test the properties of 'km::serialization::buffer_stream'.
KM_TEST("km/serialization/streams/file_stream/properties")
{
	KM_TEST_REQUIRED(touch_file(get_file_stream_test_file_path()));
	{
		file_stream const stream{ to_string_view(get_file_stream_test_file_path()), file_stream_mode::read_only };
		KM_TEST_REQUIRED(stream.is_valid());
		KM_TEST_REQUIRED(stream.is_input());
		KM_TEST_REQUIRED(!stream.is_output());
		KM_TEST_REQUIRED(stream.is_seekable());
		//KM_TEST_REQUIRED(stream.is_mappable()); // This is implementation-defined.
	}
	{
		file_stream const stream{ to_string_view(get_file_stream_test_file_path()), file_stream_mode::read_only | file_stream_mode::unbuffered };
		KM_TEST_REQUIRED(stream.is_valid());
		KM_TEST_REQUIRED(stream.is_input());
		KM_TEST_REQUIRED(!stream.is_output());
		KM_TEST_REQUIRED(stream.is_seekable());
		//KM_TEST_REQUIRED(stream.is_mappable()); // This is implementation-defined.
	}
	{
		file_stream const stream{ to_string_view(get_file_stream_test_file_path()), file_stream_mode::write_only };
		KM_TEST_REQUIRED(stream.is_valid());
		KM_TEST_REQUIRED(!stream.is_input());
		KM_TEST_REQUIRED(stream.is_output());
		KM_TEST_REQUIRED(stream.is_seekable());
		//KM_TEST_REQUIRED(stream.is_mappable()); // This is implementation-defined.
	}
	{
		file_stream const stream{ to_string_view(get_file_stream_test_file_path()), file_stream_mode::write_only | file_stream_mode::unbuffered };
		KM_TEST_REQUIRED(stream.is_valid());
		KM_TEST_REQUIRED(!stream.is_input());
		KM_TEST_REQUIRED(stream.is_output());
		KM_TEST_REQUIRED(stream.is_seekable());
		//KM_TEST_REQUIRED(stream.is_mappable()); // This is implementation-defined.
	}
	{
		file_stream const stream{ to_string_view(get_file_stream_test_file_path()), file_stream_mode::read_write };
		KM_TEST_REQUIRED(stream.is_valid());
		KM_TEST_REQUIRED(stream.is_input());
		KM_TEST_REQUIRED(stream.is_output());
		KM_TEST_REQUIRED(stream.is_seekable());
		//KM_TEST_REQUIRED(stream.is_mappable()); // This is implementation-defined.
	}
	{
		file_stream const stream{ to_string_view(get_file_stream_test_file_path()), file_stream_mode::read_write | file_stream_mode::unbuffered };
		KM_TEST_REQUIRED(stream.is_valid());
		KM_TEST_REQUIRED(stream.is_input());
		KM_TEST_REQUIRED(stream.is_output());
		KM_TEST_REQUIRED(stream.is_seekable());
		//KM_TEST_REQUIRED(stream.is_mappable()); // This is implementation-defined.
	}
}

void file_stream_read(bool unbuffered)
{
	std::size_t constexpr read_size = 16;
	std::size_t constexpr input_data_size = read_size * 4;

	// Fill a buffer with random data.
	std::vector<std::byte> file_data;
	file_data.reserve(input_data_size);
	std::generate_n(std::back_inserter(file_data), input_data_size, random_byte_generator{});
	KM_TEST_REQUIRED(write_file(get_file_stream_test_file_path(), file_data));

	file_stream_mode mode = file_stream_mode::read_only;
	if (unbuffered)
	{
		mode |= file_stream_mode::unbuffered;
	}
	file_stream stream{ to_string_view(get_file_stream_test_file_path()), mode };

	std::vector<std::byte> input_data;
	std::size_t offset = 0;
	while (offset < input_data_size)
	{
		input_data.resize(offset + read_size);
		KM_TEST_REQUIRED(read_size == stream.read({ input_data.data() + offset, read_size }));
		offset += read_size;
	}
	KM_TEST_REQUIRED(are_byte_buffers_equal({ input_data.data(), offset }, { file_data.data(), file_data.size() }));

	// No more data should be available.
	std::byte dummy_buffer[read_size];
	KM_TEST_REQUIRED(0 == stream.read(dummy_buffer));
}

// Test read operations for buffered 'km::serialization::file_stream' with complete reads.
KM_TEST("km/serialization/streams/file_stream/buffered/read")
{
	file_stream_read(false);
}

// Test read operations for unbuffered 'km::serialization::file_stream' with complete reads.
KM_TEST("km/serialization/streams/file_stream/unbuffered/read")
{
	file_stream_read(true);
}

void file_stream_read_incomplete(bool unbuffered)
{
	std::size_t constexpr read_size = 16;
	std::size_t constexpr big_read_size = read_size * 3;
	std::size_t constexpr input_data_size = read_size * 4;

	// Fill a buffer with random data.
	std::vector<std::byte> file_data;
	file_data.reserve(input_data_size);
	std::generate_n(std::back_inserter(file_data), input_data_size, random_byte_generator{});
	KM_TEST_REQUIRED(write_file(get_file_stream_test_file_path(), file_data));

	file_stream_mode mode = file_stream_mode::read_only;
	if (unbuffered)
	{
		mode |= file_stream_mode::unbuffered;
	}
	file_stream stream{ to_string_view(get_file_stream_test_file_path()), mode };

	std::vector<std::byte> input_data;
	std::size_t offset = 0;
	while (offset < input_data_size)
	{
		input_data.resize(offset + big_read_size);
		std::size_t const data_read = stream.read({ input_data.data() + offset, big_read_size });
		KM_TEST_REQUIRED(data_read == std::min(big_read_size, input_data_size - offset));
		offset += data_read;
	}
	KM_TEST_REQUIRED(are_byte_buffers_equal({ input_data.data(), offset }, { file_data.data(), file_data.size() }));

	// No more data should be available.
	std::byte dummy_buffer[big_read_size];
	KM_TEST_REQUIRED(0 == stream.read(dummy_buffer));
}

// Test read operations for buffered 'km::serialization::file_stream' with incomplete reads.
KM_TEST("km/serialization/streams/file_stream/buffered/read_incomplete")
{
	file_stream_read_incomplete(false);
}

// Test read operations for unbuffered 'km::serialization::file_stream' with incomplete reads.
KM_TEST("km/serialization/streams/file_stream/unbuffered/read_incomplete")
{
	file_stream_read_incomplete(true);
}

void file_stream_write(bool unbuffered)
{
	std::size_t constexpr write_size = 16;
	std::size_t constexpr output_data_size = write_size * 4;

	// Fill a buffer with random data.
	std::vector<std::byte> output_data;
	output_data.reserve(output_data_size);
	std::generate_n(std::back_inserter(output_data), output_data_size, random_byte_generator{});

	std::size_t offset = 0;
	{
		file_stream_mode mode = file_stream_mode::write_only;
		if (unbuffered)
		{
			mode |= file_stream_mode::unbuffered;
		}
		file_stream stream{ to_string_view(get_file_stream_test_file_path()), mode };

		while (offset + write_size <= output_data_size)
		{
			std::size_t const data_written = stream.write({ output_data.data() + offset, write_size });
			KM_TEST_REQUIRED(data_written == write_size);
			offset += data_written;
		}
	}

	std::vector<std::byte> const file_data = read_file(get_file_stream_test_file_path());
	KM_TEST_REQUIRED(are_byte_buffers_equal({ output_data.data(), offset }, { file_data.data(), file_data.size() }));
}

// Test write operations for buffered 'km::serialization::file_stream'.
KM_TEST("km/serialization/streams/file_stream/buffered/write")
{
	file_stream_write(false);
}

// Test write operations for unbuffered 'km::serialization::file_stream'.
KM_TEST("km/serialization/streams/file_stream/unbuffered/write")
{
	file_stream_write(true);
}

void file_stream_write_then_read(bool unbuffered)
{
	std::size_t constexpr io_size = 16;
	std::size_t constexpr data_size = io_size * 4;

	touch_file(get_file_stream_test_file_path());

	// Fill a buffer with random data.
	std::vector<std::byte> output_data;
	output_data.reserve(data_size);
	std::generate_n(std::back_inserter(output_data), data_size, random_byte_generator{});

	{
		file_stream_mode mode = file_stream_mode::read_write;
		if (unbuffered)
		{
			mode |= file_stream_mode::unbuffered;
		}
		file_stream stream{ to_string_view(get_file_stream_test_file_path()), mode };

		std::size_t output_offset = 0;
		while (output_offset + io_size <= data_size)
		{
			std::size_t const data_written = stream.write({ output_data.data() + output_offset, io_size });
			KM_TEST_REQUIRED(data_written == io_size);
			output_offset += data_written;
		}

		// Read back the data.
		KM_TEST_REQUIRED(stream.seek(0, seek_mode::begin) == 0);
		std::vector<std::byte> input_data;
		std::size_t input_offset = 0;
		while (input_offset + io_size <= data_size)
		{
			input_data.resize(input_offset + io_size);
			std::size_t const data_read = stream.read({ input_data.data() + input_offset, io_size });
			KM_TEST_REQUIRED(data_read == io_size);
			input_offset += data_read;
		}

		KM_TEST_REQUIRED(are_byte_buffers_equal(to_span(output_data), to_span(input_data)));
	}
}

// Test write-then-read operations for buffered 'km::serialization::file_stream'.
KM_TEST("km/serialization/streams/file_stream/buffered/write_then_read")
{
	file_stream_write_then_read(false);
}

// Test write-then-read operations for unbuffered 'km::serialization::file_stream'.
KM_TEST("km/serialization/streams/file_stream/unbuffered/write_then_read")
{
	file_stream_write_then_read(true);
}

// Test the seekable aspects of 'km::serialization::buffer_stream'.
void file_stream_seek(bool unbuffered)
{
	{
		std::vector<std::byte> data;
		data.resize(16);
		write_file(get_file_stream_test_file_path(), data);
	}

	file_stream_mode mode = file_stream_mode::read_write;
	if (unbuffered)
	{
		mode |= file_stream_mode::unbuffered;
	}
	file_stream stream{ to_string_view(get_file_stream_test_file_path()), mode };
	KM_TEST_REQUIRED(stream.tell() == 0);

	// seek() past the file end should be fine.
	KM_TEST_REQUIRED(stream.seek(17, seek_mode::begin) == 17);
	KM_TEST_REQUIRED(stream.tell() == 17);
	KM_TEST_REQUIRED(stream.seek(12, seek_mode::begin) == 12);
	KM_TEST_REQUIRED(stream.tell() == 12);
	KM_TEST_REQUIRED(stream.seek(3, seek_mode::offset) == 15);
	KM_TEST_REQUIRED(stream.tell() == 15);
	KM_TEST_REQUIRED(stream.seek(-10, seek_mode::offset) == 5);
	KM_TEST_REQUIRED(stream.tell() == 5);
	KM_TEST_REQUIRED(stream.seek(0, seek_mode::end) == 16);
	KM_TEST_REQUIRED(stream.tell() == 16);
	KM_TEST_REQUIRED(stream.seek(-6, seek_mode::end) == 10);
	KM_TEST_REQUIRED(stream.tell() == 10);
	{
		// Read operations advance the stream.
		std::byte dummy_data_to_read[3]{};
		KM_TEST_REQUIRED(stream.read(dummy_data_to_read) == 3);
		KM_TEST_REQUIRED(stream.tell() == 13);
	}
	{
		// Write operations advance the stream, and the cursor is shared between reads and writes.
		std::byte dummy_data_to_write[2]{ 0x33_b, 0x44_b };
		KM_TEST_REQUIRED(stream.write(dummy_data_to_write) == 2);
		KM_TEST_REQUIRED(stream.tell() == 15);
	}
}

// Test the seekable aspects of buffered 'km::serialization::file_stream'.
KM_TEST("km/serialization/streams/file_stream/buffered/seeking")
{
	file_stream_seek(false);
}

// Test the seekable aspects of unbuffered 'km::serialization::file_stream'.
KM_TEST("km/serialization/streams/file_stream/unbuffered/seeking")
{
	file_stream_seek(true);
}

}
