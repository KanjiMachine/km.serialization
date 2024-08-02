//!
//! \file   km/serialization/types/std_variant.inl
//! \author KanjiMachine
//! \brief  Non-intrusive serialization function for std::variant.
//!

#pragma once

#include "std_variant.h"

// C++
#include <cstdint>

// km.common
#include <km/format_string.h>
#include <km/platform.h>

// km.type_id
#include <km/traits.h>
#include <km/type_id.h>

#include "../archive.h"
#include "../contexts/factory.h"
#include "../error_helpers.h"
#include "../interfaces/variant.h"

#if !KM_HAS_UINT8 || !KM_HAS_UINT16 || !KM_HAS_UINT32 || !KM_HAS_UINT64
#error "Serialization of std::variant requires 8-bit, 16-bit, 32-bit and 64-bit fixed-width integer types, but the target platform doesn't define all of them."
#endif

namespace km::serialization
{

namespace detail_std_variant
{

//! \brief Class that manages factory contexts for a specific type in the variant's type list.
//! \details The factory context is stored and used only if the type is non-default-constructible.
//! \tparam Variant The variant type.
//! \tparam Index Index of the type in the variant's type list that this context holder refers to.
template<typename Variant, std::size_t Index, typename = void>
class _context_holder
{
public:
	_context_holder(archive& t_archive)
	{
	}

	void emplace(Variant& t_variant)
	{
		t_variant.template emplace<Index>();
	}
};

template<typename Variant, std::size_t Index>
class _context_holder<Variant, Index, std::enable_if_t<!std::is_default_constructible_v<std::variant_alternative_t<Index, Variant>>>>
{
	using element_type = std::variant_alternative_t<Index, Variant>;

public:
	_context_holder(archive& t_archive) :
		m_context{ t_archive },
		m_factory{ m_context.get_context() }
	{
		// Ensure that we got a valid factory context. We won't check this again.
		if ((m_factory == nullptr) || !m_factory->is_valid())
		{
			throw error_helpers::no_factory_context<element_type>(t_archive);
		}
	}

	void emplace(Variant& t_variant)
	{
		t_variant.template emplace<Index>(m_factory->create());
	}

private:
	exclusive_context_access<factory<element_type> const> m_context;
	factory<element_type> const* m_factory;
};

template<typename Variant, std::size_t ...Indices>
class _context_holders : public _context_holder<Variant, Indices>...
{
public:
	_context_holders(archive& t_archive) :
		_context_holder<Variant, Indices>{ t_archive }...
	{
	}
};

template<typename Variant, std::size_t ...Indices>
_context_holders<Variant, Indices...> _make_context_holders(std::index_sequence<Indices...>);

template<typename Variant>
using _context_holders_t = decltype(_make_context_holders<Variant>(std::declval<std::make_index_sequence<std::variant_size_v<Variant>>>()));

//! \brief Helper function used in decltype expressions to build a variant type out of a list of types.
//! \tparam ...Types The list of types to put in the variant.
template<typename ...Types>
std::variant<Types...> _make_variant(Types&&...);

//! \brief Serialization of std::variant as variant.
template<typename ...Types>
class _impl final : public variant, private _context_holders_t<std::variant<Types...>>
{
public:
	using type = std::variant<Types...>;

private:
	using _base_context_holders = _context_holders_t<type>;
	template<std::size_t Index>
	using _base_context_holder = _context_holder<type, Index>;

	//! \brief Fixed size type used to serialize the type index.
	//! \details It depends on the amount of types in the variant.
	using index_type = std::conditional_t<
		sizeof...(Types) <= UINT64_C(0xFF),
		std::uint8_t,
		std::conditional_t<
			sizeof...(Types) <= UINT64_C(0xFFFF),
			std::uint16_t,
			std::conditional_t<
				sizeof...(Types) <= UINT64_C(0xFFFFFFFF),
				std::uint32_t,
				std::uint64_t
			>
		>
	>;

public:
	_impl(type& t_object, archive& t_archive) :
		_base_context_holders{ t_archive },
		m_object{ t_object }
	{
	}

	// variant
	virtual bool has_value() const noexcept override
	{
		return std::visit(
			[](auto&& t_value) -> bool
			{
				// Empty std::variant objects hold a value of type std::monostate.
				using value_type = traits::remove_cvref_t<decltype(t_value)>;
				if constexpr (std::is_same_v<value_type, std::monostate>)
				{
					return false;
				}
				else
				{
					return true;
				}
			},
			m_object);
	}

	virtual void serialize_type(archive& t_archive) override
	{
		if (t_archive.is_output())
		{
			if (m_object.valueless_by_exception())
			{
				const_string_view const variant_type_name = type_id::of<type>().to_string();
				throw runtime_error{
					t_archive,
					"Cannot save a valueless variant of type '" KM_FMT_STRING_VIEW "'.",
					KM_FMTARG_STRING_VIEW(variant_type_name)
				};
			}
		}
		auto index = static_cast<index_type>(m_object.index());
		t_archive(index);
		if (t_archive.is_input())
		{
			emplace_by_index(static_cast<std::size_t>(index), t_archive);
		}
	}

	virtual void serialize_value(archive& t_archive) override
	{
		std::visit(
			[&t_archive](auto& t_value) -> void
			{
				// It's not necessary for std::monostate to be serializable.
				using value_type = traits::remove_cvref_t<decltype(t_value)>;
				if constexpr (!std::is_same_v<value_type, std::monostate>)
				{
					t_archive(t_value);
				}
			},
			m_object);
	}
	// ~variant

	template<std::size_t Index>
	void operator()(std::integral_constant<std::size_t, Index> const&)
	{
		static_cast<_base_context_holder<Index>*>(this)->emplace(m_object);
	}

private:
	void emplace_by_index(std::size_t t_index, archive& t_archive)
	{
		this->_emplace_by_index(std::make_index_sequence<sizeof...(Types)>{}, t_index, t_archive);
	}

	template<std::size_t ...Indices>
	void _emplace_by_index(std::index_sequence<Indices...>, std::size_t t_index, archive& t_archive)
	{
		static_assert(sizeof...(Types) == sizeof...(Indices));
		if (t_index >= sizeof...(Indices))
		{
			const_string_view const variant_type_name = type_id::of<type>().to_string();
			throw runtime_error{
				t_archive,
				"Index %zu out of range for variant of type '" KM_FMT_STRING_VIEW "'.",
				t_index,
				KM_FMTARG_STRING_VIEW(variant_type_name)
			};
		}

		// This variant table allows us to map a run-time index to a compile-time index that can be used with std::variant::emplace().
		using variant_table_element_type = decltype(_make_variant(std::declval<std::integral_constant<std::size_t, Indices>>()...));
		constexpr variant_table_element_type variant_table[std::variant_size_v<variant_table_element_type>]{
			(variant_table_element_type{ std::in_place_index<Indices> })...
		};
		std::visit(*this, variant_table[t_index]);
	}

private:
	type& m_object;
};

}

template<typename ...Types>
void serialize(archive& t_archive, std::variant<Types...>& t_object)
{
	t_archive(detail_std_variant::_impl{ t_object, t_archive });
}

}

template<typename ...Types>
KM_SERIALIZATION_INTERFACE_IMPLEMENTATION_TEMPLATE((km::serialization::detail_std_variant::_impl<Types...>), (km::serialization::variant))
