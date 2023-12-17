//!
//! @file   types/km_uuid.cc
//! @author KanjiMachine
//! @brief  Unit tests for serialization of 'km::uuid'.
//!

// km.common
#include <km/string_view.h>
#include <km/uuid.h>

// km.serialization
#include <km/serialization/archives/portable_binary_input_archive.h>
#include <km/serialization/archives/portable_binary_output_archive.h>
#include <km/serialization/archives/text_input_archive.h>
#include <km/serialization/archives/text_output_archive.h>
#include <km/serialization/types/km_uuid.h>
#include <km/serialization/streams/buffer_stream.h>
#include <km/serialization/streams/buffer_view_stream.h>

// km.test
#include <km/test/framework.h>

#include "utils/common.h"

namespace km::serialization::unit_tests
{

// Test output serialization for 'km::uuid'.
KM_TEST("km/serialization/types/km_uuid/output")
{
	uuid constexpr input_uuid = "83ff2f6d-44bd-4a83-941c-31d693dcdba8"_uuid;
	std::byte constexpr expected_output_binary_data[] = {
		0x94_b, 0x1C_b, 0x31_b, 0xD6_b, 0x93_b, 0xDC_b, 0xDB_b, 0xA8_b,
		0x83_b, 0xFF_b, 0x2F_b, 0x6D_b, 0x44_b, 0xBD_b, 0x4A_b, 0x83_b
	};
	char constexpr expected_output_text_data[] = "83ff2f6d-44bd-4a83-941c-31d693dcdba8";

	{
		// Binary serialization.
		buffer_stream output_stream;
		{
			portable_binary_output_archive output_archive{ output_stream };
			output_archive(input_uuid);
		}
		span<std::byte const> const output_buffer = output_stream.get_buffer();
		KM_TEST_REQUIRED(are_byte_buffers_equal(output_buffer, expected_output_binary_data));
	}

	{
		// Text serialization.
		buffer_stream output_stream;
		{
			text_output_archive output_archive{ text_archive_encoding::utf8, output_stream };
			output_archive(input_uuid);
		}
		const_string_view const output_buffer = buffer_to_string_view(output_stream.get_buffer());
		KM_TEST_REQUIRED(output_buffer == expected_output_text_data);
	}
}

// Test input serialization for 'km::uuid'.
KM_TEST("km/serialization/types/km_uuid/input")
{
	uuid constexpr expected_output_uuid = "aec50177-ac09-4e57-9cd1-cd6643bbb798"_uuid;
	std::byte constexpr input_binary_data[] = {
		0x9C_b, 0xD1_b, 0xCD_b, 0x66_b, 0x43_b, 0xBB_b, 0xB7_b, 0x98_b,
		0xAE_b, 0xC5_b, 0x01_b, 0x77_b, 0xAC_b, 0x09_b, 0x4E_b, 0x57_b
	};
	char constexpr input_text_data[] = "aec50177-ac09-4e57-9cd1-cd6643bbb798";

	{
		// Binary serialization.
		const_buffer_view_stream input_stream{ input_binary_data };
		{
			portable_binary_input_archive input_archive{ input_stream };
			uuid input_uuid;
			input_archive(input_uuid);
			KM_TEST_REQUIRED(input_uuid == expected_output_uuid);
		}
	}

	{
		// Text serialization.
		const_buffer_view_stream input_stream{ string_to_buffer_view(input_text_data) };
		{
			text_input_archive input_archive{ text_archive_encoding::utf8, input_stream };
			uuid input_uuid;
			input_archive(input_uuid);
			KM_TEST_REQUIRED(input_uuid == expected_output_uuid);
		}
	}
}

}
