//!
//! @file   KM/Serialization/ArchiveFramework.h
//! @author KanjiMachine
//! @brief  Serialization archive framework.
//!

#pragma once

#include "Archive.h"
#include "Context.h"
#include "Contexts/Factory.h"
#include "Error.h"
#include "ErrorHelpers.h"
#include "Interfaces/Blob.h"
#include "Interfaces/Block.h"
#include "Interfaces/Container.h"
#include "Interfaces/KeyValuePair.h"
#include "Interfaces/String.h"
#include "Interfaces/VersionedData.h"
#include "PrimitiveTypes.h"
#include "Section.h"
#include "Types/Array.h"
#include "Types/BitMask.h"
#include "Types/Span.h"
#include "Types/Enum.h"
#include "Types/MacAddress.h"
#include "Types/StdArray.h"
#include "Types/StdMap.h"
#include "Types/StdSet.h"
#include "Types/StdString.h"
#include "Types/StdUnorderedMap.h"
#include "Types/StdUnorderedSet.h"
#include "Types/StdVector.h"
#include "Types/StringView.h"
#include "Types/Uuid.h"
#include "VersionedClass.h"
