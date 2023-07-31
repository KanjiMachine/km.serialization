//!
//! @file   interfaces/bit_set.cc
//! @author KanjiMachine
//! @brief  Serialization of a collection of bits.
//!

#include "interfaces/bit_set.h"

#include "archive.h"
#include "interfaces/container.h"
#include "error_helpers.h"

namespace km::serialization::detail_bit_set
{

//! @brief Serialize bit_set as generic container.
class _container_impl : public container
{
public:
	explicit _container_impl(bit_set& t_bit_set) noexcept :
		container{ container_feature::include_size * t_bit_set.include_size() },
		m_bit_set{ t_bit_set },
		m_size{ t_bit_set.get_size() }
	{
	}

	// container
	virtual std::size_t get_size() const noexcept override
	{
		return m_size;
	}

	virtual void resize(std::size_t t_new_size) override
	{
		m_bit_set.resize(t_new_size);
		m_size = t_new_size;
	}

	virtual void serialize_next_element(archive& t_archive) override
	{
		if (t_archive.is_input())
		{
			bool value{};
			t_archive(value);
			m_bit_set.set_next(value);
		}
		else
		{
			t_archive(m_bit_set.get_next());
		}
	}
	// ~container

private:
	bit_set& m_bit_set;
	std::size_t m_size;
};

}

KM_SERIALIZATION_INTERFACE_IMPLEMENTATION((km::serialization::detail_bit_set::_container_impl), (km::serialization::container))

namespace km::serialization
{

void serialize(archive& t_archive, bit_set& t_object)
{
	t_archive(detail_bit_set::_container_impl{ t_object });
}

}
