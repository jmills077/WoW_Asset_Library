#pragma once

#include "ErrorCode.h"

#include <cstddef>
#include <optional>
#include <string>

namespace wow::core
{
	struct Error
	{
		ErrorCode code = ErrorCode::Unknown;
		std::string message;
		std::optional<std::size_t> offset;
	};
}