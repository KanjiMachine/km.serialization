//!
//! \file   km/serialization/contexts/factory.h
//! \author KanjiMachine
//! \brief  Factory context object for containers.
//!

#pragma once

// C++
#include <functional>

namespace km::serialization
{

//! \brief Context object that provides a factory to construct objects of a given type.
//! \details A context object of this type is required when restoring containers whose element type is not default-constructible.
template<typename T>
class factory
{
public:
	//! \brief Signature of a factory function.
	using function_type = std::function<T()>;

public:
	//! \brief Construct a factory object.
	//! \param t_function The factory function.
	constexpr factory(function_type t_function) noexcept;

	//! \brief Check whether this factory object can construct objects or not.
	//! \return true if this factory can construct objects; false otherwise.
	constexpr bool is_valid() const noexcept;

	//! \brief Create an object.
	//! \details is_valid() is a pre-condition in order to be able to call is method.
	//! \return The created object.
	T create() const;

private:
	function_type m_function;
};

}

#include "factory.inl"
