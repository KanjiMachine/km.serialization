//!
//! @file   interfaces/blob.cc
//! @author KanjiMachine
//! @brief  Serialization of byte blocks.
//!

#include "interfaces/blob.h"

#include "archive.h"
#include "interfaces/container.h"
#include "error_helpers.h"

namespace km::serialization::detail_blob
{

//! @brief Serialize blob as generic container.
class _container_impl : public container
{
public:
	explicit _container_impl(blob& t_blob, archive& t_archive) noexcept :
		container{ container_feature::include_size * t_blob.include_size() },
		m_source_archive{ t_archive },
		m_blob{ t_blob },
		m_size{ t_blob.get_size() },
		m_index{}
	{
	}

	// container
	virtual std::size_t get_size() const noexcept override
	{
		return m_size;
	}

	virtual void resize(std::size_t t_new_size) override
	{
		m_blob.resize(t_new_size);
		m_size = t_new_size;
		m_index = 0;
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if (m_index == m_size)
		{
			throw error_helpers::too_many_elements<blob>(m_source_archive, m_size);
		}

		if (t_archive.is_input())
		{
			t_archive(m_blob.get_data()[m_index]);
		}
		else
		{
			t_archive(m_blob.get_const_data()[m_index]);
		}

		++m_index;
	}
	// ~container

private:
	archive& m_source_archive;
	blob& m_blob;
	std::size_t m_size;
	std::size_t m_index;
};

}

KM_SERIALIZATION_INTERFACE_IMPLEMENTATION((km::serialization::detail_blob::_container_impl), (km::serialization::container))

namespace km::serialization
{

void serialize(archive& t_archive, blob& t_object)
{
	t_archive(detail_blob::_container_impl{ t_object, t_archive });
}

}
