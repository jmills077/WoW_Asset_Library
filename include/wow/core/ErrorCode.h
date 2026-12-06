#pragma once

#include <cstdint>

namespace wow::core
{
	enum class ErrorCode : std::uint32_t
	{
		//General
		Unknown,
		InvalidArgument,

		//File I/O
		FileNotFound,
		FileOpenFailed,
		FileReadFailed,
		FileWriteFailed,

		//Binary I/O
		OutOfBounds,

		//Format Parsing
		InvalidMagic,
		UnsupportedVersion,
		UnsupportedFormat,
		InvalidData
	};
}