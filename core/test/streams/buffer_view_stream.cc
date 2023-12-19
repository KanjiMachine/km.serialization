//!
//! @file   streams/buffer_view_stream.cc
//! @author KanjiMachine
//! @brief  Unit tests for 'km::serialization::(const_)buffer_view_stream'.
//!

// C++
#include <algorithm>

// km.common
#include <km/span_utils.h>

// km.serialization
#include <km/serialization/streams/buffer_view_stream.h>

// km.test
#include <km/test/framework.h>

#include "utils/common.h"

namespace km::serialization::unit_tests
{

// Test the properties of 'km::serialization::buffer_view_stream'.
KM_TEST("km/serialization/streams/buffer_view_stream/properties")
{
	buffer_view_stream stream{ {} };
	KM_TEST_REQUIRED(stream.is_valid());
	KM_TEST_REQUIRED(stream.is_input());
	KM_TEST_REQUIRED(stream.is_output());
	KM_TEST_REQUIRED(stream.is_seekable());
	KM_TEST_REQUIRED(stream.is_mappable());
}

// Test read operations for 'km::serialization::buffer_view_stream' with complete reads.
KM_TEST("km/serialization/streams/buffer_view_stream/read")
{
	std::size_t constexpr read_size = 16;
	std::size_t constexpr input_data_size = read_size * 4;

	// Fill a buffer with random data.
	std::vector<std::byte> backing_buffer;
	backing_buffer.reserve(input_data_size);
	std::generate_n(std::back_inserter(backing_buffer), input_data_size, random_byte_generator{});
	buffer_view_stream stream{ to_span(backing_buffer) };

	std::vector<std::byte> input_data;
	std::size_t offset = 0;
	while (offset < input_data_size)
	{
		input_data.resize(offset + read_size);
		KM_TEST_REQUIRED(read_size == stream.read({ input_data.data() + offset, read_size }));
		offset += read_size;
	}
	KM_TEST_REQUIRED(are_byte_buffers_equal({ input_data.data(), offset }, stream.get_buffer()));

	// No more data should be available.
	std::byte dummy_buffer[read_size];
	KM_TEST_REQUIRED(0 == stream.read(dummy_buffer));
}

// Test read operations for 'km::serialization::buffer_view_stream' with incomplete reads.
KM_TEST("km/serialization/streams/buffer_view_stream/read_incomplete")
{
	std::size_t constexpr read_size = 16;
	std::size_t constexpr big_read_size = read_size * 3;
	std::size_t constexpr input_data_size = read_size * 4;

	// Fill a buffer with random data.
	std::vector<std::byte> backing_buffer;
	backing_buffer.reserve(input_data_size);
	std::generate_n(std::back_inserter(backing_buffer), input_data_size, random_byte_generator{});
	buffer_view_stream stream{ to_span(backing_buffer) };

	std::vector<std::byte> input_data;
	std::size_t offset = 0;
	while (offset < input_data_size)
	{
		input_data.resize(offset + big_read_size);
		std::size_t const data_read = stream.read({ input_data.data() + offset, big_read_size });
		KM_TEST_REQUIRED(data_read == std::min(big_read_size, input_data_size - offset));
		offset += data_read;
	}
	KM_TEST_REQUIRED(are_byte_buffers_equal({ input_data.data(), offset }, stream.get_buffer()));

	// No more data should be available.
	std::byte dummy_buffer[big_read_size];
	KM_TEST_REQUIRED(0 == stream.read(dummy_buffer));
}

// Test write operations for 'km::serialization::buffer_view_stream'.
KM_TEST("km/serialization/streams/buffer_view_stream/write")
{
	std::size_t constexpr write_size = 16;
	std::size_t constexpr output_data_size = write_size * 4;

	std::vector<std::byte> backing_buffer;
	backing_buffer.resize(output_data_size);
	buffer_view_stream stream{ to_span(backing_buffer) };

	// Fill a buffer with random data.
	std::vector<std::byte> output_data;
	output_data.reserve(output_data_size);
	std::generate_n(std::back_inserter(output_data), output_data_size, random_byte_generator{});

	std::size_t offset = 0;
	while (offset + write_size <= output_data_size)
	{
		std::size_t const data_written = stream.write({ output_data.data() + offset, write_size });
		KM_TEST_REQUIRED(data_written == write_size);
		offset += data_written;
	}
	KM_TEST_REQUIRED(are_byte_buffers_equal({ output_data.data(), offset }, stream.get_buffer()));

	// It shouldn't be possible to write more data.
	std::byte dummy_buffer[write_size];
	KM_TEST_REQUIRED(0 == stream.write(dummy_buffer));
}

// Test write operations for 'km::serialization::buffer_view_stream' with incomplete writes.
KM_TEST("km/serialization/streams/buffer_view_stream/write_incomplete")
{
	std::size_t constexpr write_size = 16;
	std::size_t constexpr output_data_size = write_size * 4;

	std::vector<std::byte> backing_buffer;
	backing_buffer.resize(output_data_size - (write_size / 2));
	buffer_view_stream stream{ to_span(backing_buffer) };

	// Fill a buffer with random data.
	std::vector<std::byte> output_data;
	output_data.reserve(output_data_size);
	std::generate_n(std::back_inserter(output_data), output_data_size, random_byte_generator{});

	std::size_t offset = 0;
	while (offset + write_size <= output_data_size)
	{
		std::size_t const data_written = stream.write({ output_data.data() + offset, write_size });
		KM_TEST_REQUIRED(data_written == std::min(write_size, backing_buffer.size() - offset));
		offset += data_written;
	}
	KM_TEST_REQUIRED(are_byte_buffers_equal({ output_data.data(), offset }, stream.get_buffer()));

	// It shouldn't be possible to write more data.
	std::byte dummy_buffer[write_size];
	KM_TEST_REQUIRED(0 == stream.write(dummy_buffer));
}

// Test the seekable aspects of 'km::serialization::buffer_view_stream'.
KM_TEST("km/serialization/streams/buffer_view_stream/seeking")
{
	std::vector<std::byte> backing_buffer;
	backing_buffer.resize(15);

	buffer_view_stream stream{ to_span(backing_buffer) };
	KM_TEST_REQUIRED(stream.tell() == 0);

	// seek() doesn't extend the underlying buffer.
	KM_TEST_REQUIRED(stream.seek(17, seek_mode::begin) == 15);
	KM_TEST_REQUIRED(stream.tell() == 15);
	KM_TEST_REQUIRED(stream.seek(12, seek_mode::begin) == 12);
	KM_TEST_REQUIRED(stream.tell() == 12);
	KM_TEST_REQUIRED(stream.seek(2, seek_mode::offset) == 14);
	KM_TEST_REQUIRED(stream.tell() == 14);
	KM_TEST_REQUIRED(stream.seek(-10, seek_mode::offset) == 4);
	KM_TEST_REQUIRED(stream.tell() == 4);
	KM_TEST_REQUIRED(stream.seek(0, seek_mode::end) == 15);
	KM_TEST_REQUIRED(stream.tell() == 15);
	KM_TEST_REQUIRED(stream.seek(-6, seek_mode::end) == 9);
	KM_TEST_REQUIRED(stream.tell() == 9);
	{
		// Read operations advance the stream.
		std::byte dummy_data_to_read[3]{};
		KM_TEST_REQUIRED(stream.read(dummy_data_to_read) == 3);
		KM_TEST_REQUIRED(stream.tell() == 12);
	}
	{
		// Write operations advance the stream, and the cursor is shared between reads and writes.
		std::byte dummy_data_to_write[2]{ 0x33_b, 0x44_b };
		KM_TEST_REQUIRED(stream.write(dummy_data_to_write) == 2);
		KM_TEST_REQUIRED(stream.tell() == 14);
	}
}

// Test the mmio aspects of 'km::serialization::buffer_view_stream'.
KM_TEST("km/serialization/streams/buffer_view_stream/mmio")
{
	std::vector<std::byte> backing_buffer;
	backing_buffer.resize(30);

	buffer_view_stream stream{ to_span(backing_buffer) };
	span<std::byte> const stream_buffer = stream.get_buffer();
	KM_TEST_REQUIRED(stream_buffer.get_data() == backing_buffer.data());
	KM_TEST_REQUIRED(stream_buffer.get_size() == backing_buffer.size());

	{
		span<std::byte const> const data = stream.map_all_read_only();
		KM_TEST_REQUIRED(data.get_size() == stream_buffer.get_size());
		KM_TEST_REQUIRED(data.get_data() == stream_buffer.get_data());
	}
	{
		span<std::byte> const data = stream.map_all();
		KM_TEST_REQUIRED(data.get_size() == stream_buffer.get_size());
		KM_TEST_REQUIRED(data.get_data() == stream_buffer.get_data());
	}
	{
		span<std::byte const> const data = stream.map_read_only(10, 4);
		KM_TEST_REQUIRED(data.get_size() == 4);
		KM_TEST_REQUIRED(data.get_data() == (stream_buffer.get_data() + 10));
	}
	{
		span<std::byte const> const data = stream.map_read_only(20, 20);
		KM_TEST_REQUIRED(data.get_size() == 10);
		KM_TEST_REQUIRED(data.get_data() == (stream_buffer.get_data() + 20));
	}
	{
		span<std::byte> const data = stream.map(7, 15);
		KM_TEST_REQUIRED(data.get_size() == 15);
		KM_TEST_REQUIRED(data.get_data() == (stream_buffer.get_data() + 7));
	}
	{
		span<std::byte> const data = stream.map(27, 8);
		KM_TEST_REQUIRED(data.get_size() == 3);
		KM_TEST_REQUIRED(data.get_data() == (stream_buffer.get_data() + 27));
	}
}

// Test the properties of 'km::serialization::const_buffer_view_stream'.
KM_TEST("km/serialization/streams/const_buffer_view_stream/properties")
{
	const_buffer_view_stream stream{ {} };
	KM_TEST_REQUIRED(stream.is_valid());
	KM_TEST_REQUIRED(stream.is_input());
	KM_TEST_REQUIRED(!stream.is_output());
	KM_TEST_REQUIRED(stream.is_seekable());
	KM_TEST_REQUIRED(stream.is_mappable());
}

// Test read operations for 'km::serialization::const_buffer_view_stream' with complete reads.
KM_TEST("km/serialization/streams/const_buffer_view_stream/read")
{
	std::size_t constexpr read_size = 16;
	std::size_t constexpr input_data_size = read_size * 4;

	// Fill a buffer with random data.
	std::vector<std::byte> backing_buffer;
	backing_buffer.reserve(input_data_size);
	std::generate_n(std::back_inserter(backing_buffer), input_data_size, random_byte_generator{});
	const_buffer_view_stream stream{ to_span(backing_buffer) };

	std::vector<std::byte> input_data;
	std::size_t offset = 0;
	while (offset < input_data_size)
	{
		input_data.resize(offset + read_size);
		KM_TEST_REQUIRED(read_size == stream.read({ input_data.data() + offset, read_size }));
		offset += read_size;
	}
	KM_TEST_REQUIRED(are_byte_buffers_equal({ input_data.data(), offset }, stream.get_buffer()));

	// No more data should be available.
	std::byte dummy_buffer[read_size];
	KM_TEST_REQUIRED(0 == stream.read(dummy_buffer));
}

// Test read operations for 'km::serialization::const_buffer_view_stream' with incomplete reads.
KM_TEST("km/serialization/streams/const_buffer_view_stream/read_incomplete")
{
	std::size_t constexpr read_size = 16;
	std::size_t constexpr big_read_size = read_size * 3;
	std::size_t constexpr input_data_size = read_size * 4;

	// Fill a buffer with random data.
	std::vector<std::byte> backing_buffer;
	backing_buffer.reserve(input_data_size);
	std::generate_n(std::back_inserter(backing_buffer), input_data_size, random_byte_generator{});
	const_buffer_view_stream stream{ to_span(backing_buffer) };

	std::vector<std::byte> input_data;
	std::size_t offset = 0;
	while (offset < input_data_size)
	{
		input_data.resize(offset + big_read_size);
		std::size_t const data_read = stream.read({ input_data.data() + offset, big_read_size });
		KM_TEST_REQUIRED(data_read == std::min(big_read_size, input_data_size - offset));
		offset += data_read;
	}
	KM_TEST_REQUIRED(are_byte_buffers_equal({ input_data.data(), offset }, stream.get_buffer()));

	// No more data should be available.
	std::byte dummy_buffer[big_read_size];
	KM_TEST_REQUIRED(0 == stream.read(dummy_buffer));
}

// Test the seekable aspects of 'km::serialization::const_buffer_view_stream'.
KM_TEST("km/serialization/streams/const_buffer_view_stream/seeking")
{
	std::vector<std::byte> backing_buffer;
	backing_buffer.resize(15);

	const_buffer_view_stream stream{ to_span(backing_buffer) };
	KM_TEST_REQUIRED(stream.tell() == 0);

	// seek() doesn't extend the underlying buffer.
	KM_TEST_REQUIRED(stream.seek(17, seek_mode::begin) == 15);
	KM_TEST_REQUIRED(stream.tell() == 15);
	KM_TEST_REQUIRED(stream.seek(12, seek_mode::begin) == 12);
	KM_TEST_REQUIRED(stream.tell() == 12);
	KM_TEST_REQUIRED(stream.seek(2, seek_mode::offset) == 14);
	KM_TEST_REQUIRED(stream.tell() == 14);
	KM_TEST_REQUIRED(stream.seek(-10, seek_mode::offset) == 4);
	KM_TEST_REQUIRED(stream.tell() == 4);
	KM_TEST_REQUIRED(stream.seek(0, seek_mode::end) == 15);
	KM_TEST_REQUIRED(stream.tell() == 15);
	KM_TEST_REQUIRED(stream.seek(-6, seek_mode::end) == 9);
	KM_TEST_REQUIRED(stream.tell() == 9);
	{
		// Read operations advance the stream, and the cursor is shared between reads and writes.
		std::byte dummy_data_to_read[3]{};
		KM_TEST_REQUIRED(stream.read(dummy_data_to_read) == 3);
		KM_TEST_REQUIRED(stream.tell() == 12);
	}
}

// Test the mmio aspects of 'km::serialization::const_buffer_view_stream'.
KM_TEST("km/serialization/streams/const_buffer_view_stream/mmio")
{
	std::vector<std::byte> backing_buffer;
	backing_buffer.resize(30);

	const_buffer_view_stream stream{ to_span(backing_buffer) };
	span<std::byte const> const stream_buffer = stream.get_buffer();
	KM_TEST_REQUIRED(stream_buffer.get_data() == backing_buffer.data());
	KM_TEST_REQUIRED(stream_buffer.get_size() == backing_buffer.size());

	{
		span<std::byte const> const data = stream.map_all_read_only();
		KM_TEST_REQUIRED(data.get_size() == stream_buffer.get_size());
		KM_TEST_REQUIRED(data.get_data() == stream_buffer.get_data());
	}
	{
		span<std::byte const> const data = stream.map_read_only(10, 4);
		KM_TEST_REQUIRED(data.get_size() == 4);
		KM_TEST_REQUIRED(data.get_data() == (stream_buffer.get_data() + 10));
	}
	{
		span<std::byte const> const data = stream.map_read_only(20, 20);
		KM_TEST_REQUIRED(data.get_size() == 10);
		KM_TEST_REQUIRED(data.get_data() == (stream_buffer.get_data() + 20));
	}
}

}
