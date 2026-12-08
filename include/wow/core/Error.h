#pragma once

#include "ErrorCode.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace wow::core
{
	struct Error
	{
		ErrorCode code = ErrorCode::Unknown;
		std::string message;
		std::optional<std::size_t> offset;
	};

	/// Prefixes an error message with the stage that produced it,
	/// e.g. "M2 header parsing: Invalid MD20 header signature."
	[[nodiscard]]
	inline Error withContext(std::string_view context, Error error)
	{
		error.message =
			std::string(context) + ": " + error.message;

		return error;
	}
}
