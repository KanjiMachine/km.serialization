//!
//! @file   KM/Serialization/Context.inl
//! @author KanjiMachine
//! @brief  Serialization context.
//!

#pragma once

#include "Context.h"

#include "IArchive.h"

// KM.Common
#include <KM/ConstexprUtils.h>

namespace km::serialization
{
template<typename T, typename>
Context::Context(IArchive& t_archive, T&& t_object) noexcept :
	m_pArchive{ &t_archive },
	m_pNextContext{ km::exchange(t_archive.m_pFirstContext, this) },
  m_pPreviousContext{ nullptr },
	m_objectTypeId{ CvrTypeId::Of<std::remove_reference_t<T>>() },
	m_pObject{ const_cast<std::remove_cv_t<std::remove_reference_t<T>>*>(&t_object) }
{
  if (m_pNextContext)
  {
    m_pNextContext->m_pPreviousContext = this;
  }
}

inline Context::Context(Context&& t_other) noexcept :
  m_pArchive{},
  m_pNextContext{},
  m_pPreviousContext{},
  m_objectTypeId{},
  m_pObject{}
{
  InitFrom(std::move(t_other));
}

inline Context::~Context() noexcept
{
  Release();
}

inline void Context::InitFrom(Context&& t_other) noexcept
{
  m_pArchive = km::exchange(t_other.m_pArchive, nullptr);
  m_pNextContext = km::exchange(t_other.m_pNextContext, nullptr);
  m_pPreviousContext = km::exchange(t_other.m_pPreviousContext, nullptr);
  m_objectTypeId = std::move(t_other.m_objectTypeId);
  m_pObject = km::exchange(t_other.m_pObject, nullptr);

  if (m_pArchive)
  {
    // Fix the pointers in the rest of the context list.
    if (m_pPreviousContext)
    {
      m_pPreviousContext->m_pNextContext = this;
    }
    else if (m_pArchive->m_pFirstContext == &t_other)
    {
      // Other was the head of the context list.
      m_pArchive->m_pFirstContext = this;
    }

    if (m_pNextContext)
    {
      m_pNextContext->m_pPreviousContext = this;
    }
  }
}

inline void Context::Release() noexcept
{
  if (m_pArchive)
  {
    // Remove the context from the list.
    if (m_pPreviousContext)
    {
      m_pPreviousContext->m_pNextContext = m_pNextContext;
    }
    else if (m_pArchive->m_pFirstContext == this)
    {
      // This is the head of the context list.
      m_pArchive->m_pFirstContext = m_pNextContext;
    }

    if (m_pNextContext)
    {
      m_pNextContext->m_pPreviousContext = m_pPreviousContext;
    }

    m_pArchive = nullptr;
  }
}

inline Context& Context::operator=(Context t_other) noexcept
{
  Release();
  InitFrom(std::move(t_other));

  return *this;
}

template<typename T>
ExclusiveContextAccess<T>::ExclusiveContextAccess(IArchive& t_archive) noexcept :
  m_pAcquiredContext{ t_archive.FindContext(CvrTypeId::Of<T>()) },
  m_objectTypeId{}
{
  if (m_pAcquiredContext)
  {
    // Disable the context by "stealing" its object type identifier.
    m_objectTypeId = std::move(m_pAcquiredContext->m_objectTypeId);
  }
}

template<typename T>
ExclusiveContextAccess<T>::ExclusiveContextAccess(ExclusiveContextAccess&& t_other) noexcept :
  m_pAcquiredContext{ km::exchange(t_other.m_pAcquiredContext, nullptr) },
  m_objectTypeId{ std::move(t_other.m_objectTypeId) }
{
}

template<typename T>
ExclusiveContextAccess<T>::~ExclusiveContextAccess() noexcept
{
  if (m_pAcquiredContext)
  {
    // Re-enable the acquired context.
    m_pAcquiredContext->m_objectTypeId = std::move(m_objectTypeId);
  }
}

template<typename T>
T* ExclusiveContextAccess<T>::GetContext() const noexcept
{
  if (m_pAcquiredContext)
  {
    return static_cast<T*>(m_pAcquiredContext->m_pObject);
  }

  // No context was acquired.
  return nullptr;
}

template<typename T>
ExclusiveContextAccess<T>& ExclusiveContextAccess<T>::operator=(ExclusiveContextAccess t_other) noexcept
{
  using std::swap;
  swap(m_pAcquiredContext, t_other.m_pAcquiredContext);
  swap(m_objectTypeId, t_other.m_objectTypeId);

  return *this;
}
}
