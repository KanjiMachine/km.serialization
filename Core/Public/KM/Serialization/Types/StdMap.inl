//!
//! @file   KM/Serialization/Types/StdMap.inl
//! @author KanjiMachine
//! @brief  Non-intrusive serialization function for std::map.
//!

#pragma once

#include "StdMap.h"

#include "../Archive.h"
#include "../Context.h"
#include "../Contexts/Factory.h"
#include "../Error.h"
#include "../Interfaces/Container.h"
#include "../Interfaces/KeyValuePair.h"

// KM.Common
#include <KM/Traits.h>

// C++
#include <optional>
#include <type_traits>

namespace km::serialization
{
namespace detail_serialization
{
template<typename TKey, typename TValue, typename TKeyComparator, typename TAllocator>
class StdMapSave : public IContainer
{
public:
	using Type = std::map<TKey, TValue, TKeyComparator, TAllocator>;
	using ConstIterator = typename Type::const_iterator;

public:
	explicit StdMapSave(Type const& t_container, bool t_includeSize) noexcept :
		IContainer{ (EFeature::IncludeSize * t_includeSize) | EFeature::KeyBased },
		m_container{ t_container },
		m_it{ t_container.cbegin() }
	{
	}

	// IContainer
	virtual std::size_t GetSize() const noexcept override
	{
		return m_container.size();
	}

	virtual void Resize(std::size_t t_newSize) override
	{
		throw LogicError{ "std::map cannot be resized on save." };
	}

	virtual void SerializeNextElement(IArchive& t_archive) override
	{
		if (m_it == m_container.end())
		{
			throw RuntimeError{ "Attempting to serialize more elements than available in the map." };
		}

		t_archive(bindKeyValuePair(m_it->first, m_it->second));
		++m_it;
	}
	// ~IContainer

private:
	Type const& m_container;
	ConstIterator m_it;
};

template<typename TKey, typename TValue, typename TKeyComparator, typename TAllocator>
class StdMapRestore : public IContainer
{
public:
	using Type = std::map<TKey, TValue, TKeyComparator, TAllocator>;
	using Iterator = typename Type::iterator;

public:
	explicit StdMapRestore(Type& t_container, std::size_t t_size, IArchive& t_archive, bool t_includeSize) :
		IContainer{ (EFeature::IncludeSize * t_includeSize) | EFeature::KeyBased },
		m_container{ t_container },
		m_size{},
		m_currentIndex{},
		m_canResize{ t_includeSize && t_archive.IsInput() },
		m_it{},
		m_keyFactoryContext{},
		m_valueFactoryContext{},
		m_pKeyFactory{},
		m_pValueFactory{}
	{
		SetSize(t_size);
		if constexpr (!std::is_default_constructible_v<TKey>)
		{
			if (m_canResize)
			{
				// We need a factory context in order to construct the new keys upon resize.
				m_keyFactoryContext.emplace(t_archive);
				if (!m_keyFactoryContext.has_value())
				{
					throw LogicError{ "Cannot restore std::map without a factory context for its key type." };
				}

				// Ensure that we got a valid factory context. We won't check this again.
				m_pKeyFactory = (*m_keyFactoryContext).GetContext();
				if ((m_pKeyFactory == nullptr) || !m_pKeyFactory->IsValid())
				{
					throw LogicError{ "The key factory context is invalid." };
				}
			}
		}
		if constexpr (!std::is_default_constructible_v<TValue>)
		{
			if (m_canResize)
			{
				// We need a factory context in order to construct the new values upon resize.
				m_valueFactoryContext.emplace(t_archive);
				if (!m_valueFactoryContext.has_value())
				{
					throw LogicError{ "Cannot restore std::map without a factory context for its value type." };
				}

				// Ensure that we got a valid factory context. We won't check this again.
				m_pValueFactory = (*m_valueFactoryContext).GetContext();
				if ((m_pValueFactory == nullptr) || !m_pValueFactory->IsValid())
				{
					throw LogicError{ "The value factory context is invalid." };
				}
			}
		}
	}

	//! @brief Set the size of the container.
	//! It also resets the internal state.
	//! @param t_newSize The new size.
	void SetSize(std::size_t t_newSize)
	{
		m_size = t_newSize;
		m_currentIndex = 0;
		// The container is cleared. The elements will be created on the fly and then placed in the container.
		m_container.clear();
		m_it = m_container.begin();
	}

	//! @brief Create a new key to be serialized and placed in the map.
	//! @return A new key.
	TKey CreateKey()
	{
		if constexpr (std::is_default_constructible_v<TKey>)
		{
			return TKey{};
		}
		else
		{
			return m_pKeyFactory->Create();
		}
	}

	//! @brief Create a new value to be serialized and placed in the map.
	//! @return A new value.
	TValue CreateValue()
	{
		if constexpr (std::is_default_constructible_v<TValue>)
		{
			return TValue{};
		}
		else
		{
			return m_pValueFactory->Create();
		}
	}

	// IContainer
	virtual std::size_t GetSize() const noexcept override
	{
		return m_size;
	}

	virtual void Resize(std::size_t t_newSize) override
	{
		if (!m_canResize)
		{
			throw LogicError{ "This std::map cannot be resized." };
		}

		SetSize(t_newSize);
	}

	virtual void SerializeNextElement(IArchive& t_archive) override
	{
		if (m_currentIndex >= m_size)
		{
			throw RuntimeError{ "Attempting to serialize more elements than available in the map." };
		}
		++m_currentIndex;

		// Restore the key and value.
		TKey newKey = CreateKey();
		TValue newValue = CreateValue();
		t_archive(bindKeyValuePair(newKey, newValue));

		// Add it to the map.
		std::size_t const beforeInsert = m_container.size();
		if constexpr (std::is_move_constructible_v<TKey> && std::is_move_constructible_v<TValue>)
		{
			m_it = m_container.emplace_hint(m_it, std::move(newKey), std::move(newValue));
		}
		else if constexpr (std::is_copy_constructible_v<TKey> && std::is_move_constructible_v<TValue>)
		{
			m_it = m_container.emplace_hint(m_it, newKey, std::move(newValue));
		}
		else if constexpr (std::is_move_constructible_v<TKey> && std::is_copy_constructible_v<TValue>)
		{
			m_it = m_container.emplace_hint(m_it, std::move(newKey), newValue);
		}
		else if constexpr (std::is_copy_constructible_v<TKey> && std::is_copy_constructible_v<TValue>)
		{
			m_it = m_container.emplace_hint(m_it, newKey, newValue);
		}
		else
		{
			static_assert(km::traits::kStaticError<TKey>, "Restoring std::map<TKey, TValue, ...> requires both TKey and TValue to be move- or copy-constructible.");
		}
		std::size_t const afterInsert = m_container.size();
		if (afterInsert != (beforeInsert + 1))
		{
			// Insertion failed.
			throw RuntimeError{ "Cannot insert duplicate key in std::map." };
		}
	}
	// ~IContainer

private:
	Type& m_container;
	std::size_t m_size;
	std::size_t m_currentIndex;
	bool m_canResize;
	Iterator m_it;
	std::optional<ExclusiveContextAccess<Factory<TKey> const>> m_keyFactoryContext;
	std::optional<ExclusiveContextAccess<Factory<TValue> const>> m_valueFactoryContext;
	Factory<TKey> const* m_pKeyFactory;
	Factory<TValue> const* m_pValueFactory;
};

template<typename TKey, typename TValue, typename TKeyComparator, typename TAllocator, bool KIsConst>
class StdMapNoSize
{
	using ContainerType = std::map<TKey, TValue, TKeyComparator, TAllocator>;

public:
	using Type = std::conditional_t<KIsConst, ContainerType const, ContainerType>;

public:
	explicit StdMapNoSize(Type& t_container, std::size_t t_size) noexcept :
		m_container{ t_container },
		m_size{ t_size }
	{
	}

	void Save(IArchive& t_archive) const
	{
		if (m_size != m_container.size())
		{
			throw LogicError{ "The expected size doesn't match the actual size of the map on save." };
		}

		t_archive(detail_serialization::StdMapSave{ m_container, false });
	}

	void Restore(IArchive& t_archive)
	{
		if constexpr (KIsConst)
		{
			// Prevent input serialization of const map.
			throw LogicError{ "Const map cannot be restored." };
		}
		else
		{
			t_archive(detail_serialization::StdMapRestore{ m_container, m_size, t_archive, false });
		}
	}

private:
	Type& m_container;
	std::size_t m_size;
};
}

template<typename TKey, typename TValue, typename TKeyComparator, typename TAllocator>
void save(IArchive& t_archive, std::map<TKey, TValue, TKeyComparator, TAllocator> const& t_object)
{
	t_archive(detail_serialization::StdMapSave{ t_object, true });
}

template<typename TKey, typename TValue, typename TKeyComparator, typename TAllocator>
void restore(IArchive& t_archive, std::map<TKey, TValue, TKeyComparator, TAllocator>& t_object)
{
	t_archive(detail_serialization::StdMapRestore{ t_object, t_object.size(), t_archive, true });
}

template<typename TKey, typename TValue, typename TKeyComparator, typename TAllocator>
auto omitSize(std::map<TKey, TValue, TKeyComparator, TAllocator>& t_object, std::size_t t_size) noexcept
{
	return detail_serialization::StdMapNoSize<TKey, TValue, TKeyComparator, TAllocator, false>{ t_object, t_size };
}

template<typename TKey, typename TValue, typename TKeyComparator, typename TAllocator>
auto omitSize(std::map<TKey, TValue, TKeyComparator, TAllocator> const& t_object, std::size_t t_size) noexcept
{
	return detail_serialization::StdMapNoSize<TKey, TValue, TKeyComparator, TAllocator, true>{ t_object, t_size };
}

template<typename TKey, typename TValue, typename TKeyComparator, typename TAllocator>
auto omitSize(std::map<TKey, TValue, TKeyComparator, TAllocator>&& t_object, std::size_t t_size) noexcept
{
	return omitSize(t_object, t_size);
}
}

template<typename TKey, typename TValue, typename TKeyComparator, typename TAllocator>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_serialization::StdMapSave<TKey, TValue, TKeyComparator, TAllocator>), (km::serialization::IContainer))

template<typename TKey, typename TValue, typename TKeyComparator, typename TAllocator>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_serialization::StdMapRestore<TKey, TValue, TKeyComparator, TAllocator>), (km::serialization::IContainer))
