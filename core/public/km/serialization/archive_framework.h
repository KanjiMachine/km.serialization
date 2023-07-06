//!
//! @file   km/serialization/archive_framework.h
//! @author KanjiMachine
//! @brief  Serialization archive framework.
//!

#pragma once

#include "archive.h"
#include "context.h"
#include "contexts/factory.h"
#include "error.h"
#include "error_helpers.h"
#include "interfaces/blob.h"
#include "interfaces/block.h"
#include "interfaces/container.h"
#include "interfaces/key_value_pair.h"
#include "interfaces/string.h"
#include "interfaces/versioned_data.h"
#include "primitive_types.h"
#include "section.h"
#include "types/array.h"
#include "types/enum.h"
#include "types/km_bit_mask.h"
#include "types/km_span.h"
#include "types/km_mac_address.h"
#include "types/km_string_view.h"
#include "types/km_uuid.h"
#include "types/std_array.h"
#include "types/std_map.h"
#include "types/std_set.h"
#include "types/std_string.h"
#include "types/std_unordered_map.h"
#include "types/std_unordered_set.h"
#include "types/std_vector.h"
#include "versioned_class.h"
