//!
//! @file   km/serialization/interfaces/blob.inl
//! @author KanjiMachine
//! @brief  Opaque byte blocks serialization.
//!

#pragma once

#include "blob.h"

#include "../error_helpers.h"
#include "../primitive_types.h"

// C++
#include <type_traits>

namespace km::serialization
{
namespace detail_serialization
{
template<typename TAllocator, bool KIsConst>
class Blob : public IBlob
{
public:
	using Type = std::conditional_t<KIsConst, std::vector<std::byte, TAllocator> const, std::vector<std::byte, TAllocator>>;

public:
	Blob(Type& t_vector) noexcept :
		IBlob{ EFeature::IncludeSize },
		m_vector{ t_vector }
	{
	}

	// IBlob
	virtual std::size_t GetSize() const noexcept override
	{
		return m_vector.size();
	}

	virtual void Resize(std::size_t t_newSize) override
	{
		if constexpr (KIsConst)
		{
			throw error_helpers::instanceCannotBeResized<Type>();
		}
		else
		{
			m_vector.resize(t_newSize);
		}
	}

	virtual std::byte* GetData() noexcept override
	{
		if constexpr (KIsConst)
		{
			return nullptr;
		}
		else
		{
			return m_vector.data();
		}
	}

	virtual std::byte const* GetConstData() const noexcept override
	{
		return m_vector.data();
	}
	// ~IBlob

private:
	Type& m_vector;
};

template<bool KIsConst>
class FixedSizeBlob : public IBlob
{
public:
	using Type = std::conditional_t<KIsConst, Span<std::byte const>, Span<std::byte>>;

public:
	FixedSizeBlob(Type t_span) noexcept :
		IBlob{ EFeature::None },
		m_span{ t_span }
	{
	}

	// IBlob
	virtual std::size_t GetSize() const noexcept override
	{
		return m_span.GetSize();
	}

	virtual void Resize(std::size_t t_newSize) override
	{
		throw error_helpers::cannotResize<Type>();
	}

	virtual std::byte* GetData() noexcept override
	{
		if constexpr (KIsConst)
		{
			return nullptr;
		}
		else
		{
			return m_span.GetData();
		}
	}

	virtual std::byte const* GetConstData() const noexcept override
	{
		return m_span.GetData();
	}
	// ~IBlob

private:
	Type m_span;
};
}

template<typename TAllocator>
auto blob(std::vector<std::byte, TAllocator>& t_blob) noexcept
{
	return detail_serialization::Blob<TAllocator, false>{ t_blob };
}

template<typename TAllocator>
auto blob(std::vector<std::byte, TAllocator>&& t_blob) noexcept
{
	return blob(t_blob);
}

template<typename TAllocator>
auto constBlob(std::vector<std::byte, TAllocator> const& t_blob) noexcept
{
	return detail_serialization::Blob<TAllocator, true>{ t_blob };
}

inline auto fixedSizeBlob(Span<std::byte> t_blob) noexcept
{
	return detail_serialization::FixedSizeBlob<false>{ t_blob };
}

inline auto fixedSizeConstBlob(Span<std::byte const> t_blob) noexcept
{
	return detail_serialization::FixedSizeBlob<true>{ t_blob };
}
}

template<typename TAllocator, bool KIsConst>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_serialization::Blob<TAllocator, KIsConst>), (km::serialization::IBlob))

template<bool KIsConst>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_serialization::FixedSizeBlob<KIsConst>), (km::serialization::IBlob))
