//!
//! @file   km/serialization/error_helpers.inl
//! @author KanjiMachine
//! @brief  Helper methods to generate predefined error objects for common serialization errors.
//!

#pragma once

#include "error_helpers.h"

// KM.Common
#include <KM/FormatString.h>

// KM.TypeId
#include <KM/TypeId.h>

namespace km::serialization::error_helpers
{
template<typename TContainer>
RuntimeError tooManyElements(std::size_t t_availableSize)
{
	ConstStringView const containerTypeName = TypeId::Of<TContainer>().ToString();
	return RuntimeError{
		formatString(
			"Attempting to serialize more elements than available (%zu) in the container of type '" KM_FMT_STRINGVIEW "'.",
			t_availableSize,
			KM_FMTARG_STRINGVIEW(containerTypeName)
		)
	};
}

template<typename TContainer>
RuntimeError duplicateElement()
{
	// Insertion failed.
	ConstStringView const containerTypeName = TypeId::Of<TContainer>().ToString();
	return RuntimeError{
		formatString(
			"Cannot insert duplicate element in a container of type '" KM_FMT_STRINGVIEW "'.",
			KM_FMTARG_STRINGVIEW(containerTypeName)
		)
	};
}

template<typename TContainer>
RuntimeError duplicateKey()
{
	// Insertion failed.
	ConstStringView const containerTypeName = TypeId::Of<TContainer>().ToString();
	return RuntimeError{
		formatString(
			"Cannot insert duplicate key in a container of type '" KM_FMT_STRINGVIEW "'.",
			KM_FMTARG_STRINGVIEW(containerTypeName)
		)
	};
}

template<typename T>
LogicError cannotRestoreConstObject(char const* t_szKey)
{
	ConstStringView const typeName = TypeId::Of<T>().ToString();
	if (t_szKey && t_szKey[0])
	{
		return LogicError{
			formatString(
				"Object '%s' of type '" KM_FMT_STRINGVIEW "' cannot be restored because it's const.",
				t_szKey,
				KM_FMTARG_STRINGVIEW(typeName)
			)
		};
	}
	else
	{
		return LogicError{
			formatString(
				"Object of type '" KM_FMT_STRINGVIEW "' cannot be restored because it's const.",
				KM_FMTARG_STRINGVIEW(typeName)
			)
		};
	}
}

template<typename TResizeable>
LogicError cannotResize()

{
	ConstStringView const resizeableTypeName = TypeId::Of<TResizeable>().ToString();
	return LogicError{
		formatString(
			"Object of type '" KM_FMT_STRINGVIEW "' cannot be resized.",
			KM_FMTARG_STRINGVIEW(resizeableTypeName)
		)
	};
}

template<typename TResizeable>
LogicError instanceCannotBeResized()
{
	ConstStringView const resizeableTypeName = TypeId::Of<TResizeable>().ToString();
	return LogicError{
		formatString(
			"This instance of type '" KM_FMT_STRINGVIEW "' cannot be resized.",
			KM_FMTARG_STRINGVIEW(resizeableTypeName)
		)
	};
}

template<typename TContainer, typename TElement>
LogicError missingContainerElementFactoryContext()
{
	ConstStringView const containerTypeName = TypeId::Of<TContainer>().ToString();
	ConstStringView const elementTypeName = TypeId::Of<TElement>().ToString();
	return LogicError{
		formatString(
			"Cannot restore a container of type '" KM_FMT_STRINGVIEW "' without a factory context for element type '" KM_FMT_STRINGVIEW "'.",
			KM_FMTARG_STRINGVIEW(containerTypeName),
			KM_FMTARG_STRINGVIEW(elementTypeName)
		)
	};
}

template<typename TContainer, typename TElement>
LogicError invalidContainerElementFactoryContext()
{
	ConstStringView const containerTypeName = TypeId::Of<TContainer>().ToString();
	ConstStringView const elementTypeName = TypeId::Of<TElement>().ToString();
	return LogicError{
		formatString(
			"A container of type '" KM_FMT_STRINGVIEW "' requires a valid factory context for element type '" KM_FMT_STRINGVIEW "', but the provided one is invalid.",
			KM_FMTARG_STRINGVIEW(containerTypeName),
			KM_FMTARG_STRINGVIEW(elementTypeName)
		)
	};
}

template<typename TContainer, typename TKey>
LogicError missingContainerKeyFactoryContext()
{
	ConstStringView const containerTypeName = TypeId::Of<TContainer>().ToString();
	ConstStringView const keyTypeName = TypeId::Of<TKey>().ToString();
	return LogicError{
		formatString(
			"Cannot restore a container of type '" KM_FMT_STRINGVIEW "' without a factory context for key type '" KM_FMT_STRINGVIEW "'.",
			KM_FMTARG_STRINGVIEW(containerTypeName),
			KM_FMTARG_STRINGVIEW(keyTypeName)
		)
	};
}

template<typename TContainer, typename TKey>
LogicError invalidContainerKeyFactoryContext()
{
	ConstStringView const containerTypeName = TypeId::Of<TContainer>().ToString();
	ConstStringView const keyTypeName = TypeId::Of<TKey>().ToString();
	return LogicError{
		formatString(
			"A container of type '" KM_FMT_STRINGVIEW "' requires a valid factory context for key type '" KM_FMT_STRINGVIEW "', but the provided one is invalid.",
			KM_FMTARG_STRINGVIEW(containerTypeName),
			KM_FMTARG_STRINGVIEW(keyTypeName)
		)
	};
}

template<typename TContainer, typename TValue>
LogicError missingContainerValueFactoryContext()
{
	ConstStringView const containerTypeName = TypeId::Of<TContainer>().ToString();
	ConstStringView const valueTypeName = TypeId::Of<TValue>().ToString();
	return LogicError{
		formatString(
			"Cannot restore a container of type '" KM_FMT_STRINGVIEW "' without a factory context for value type '" KM_FMT_STRINGVIEW "'.",
			KM_FMTARG_STRINGVIEW(containerTypeName),
			KM_FMTARG_STRINGVIEW(valueTypeName)
		)
	};
}

template<typename TContainer, typename TValue>
LogicError invalidContainerValueFactoryContext()
{
	ConstStringView const containerTypeName = TypeId::Of<TContainer>().ToString();
	ConstStringView const valueTypeName = TypeId::Of<TValue>().ToString();
	return LogicError{
		formatString(
			"A container of type '" KM_FMT_STRINGVIEW "' requires a valid factory context for value type '" KM_FMT_STRINGVIEW "', but the provided one is invalid.",
			KM_FMTARG_STRINGVIEW(containerTypeName),
			KM_FMTARG_STRINGVIEW(valueTypeName)
		)
	};
}

template<typename TContainer>
LogicError wrongSizeOnSave(std::size_t t_actualSize, std::size_t t_expectedSize)
{
	ConstStringView const containerTypeName = TypeId::Of<TContainer>().ToString();
	return LogicError{
		formatString(
			"The actual size (%zu) of container of type '" KM_FMT_STRINGVIEW "' doesn't match the expected size (%zu) on save.",
			t_actualSize,
			KM_FMTARG_STRINGVIEW(containerTypeName),
			t_expectedSize
		)
	};
}
}
