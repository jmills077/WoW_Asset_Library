#pragma once

#include <wow/core/Result.h>

#include <cstddef>
#include <filesystem>
#include <span>
#include <vector>

namespace wow::io
{
	class BinaryFile
	{
	public:

		[[nodiscard]]
		static core::Result<BinaryFile> load(const std::filesystem::path& path);

		[[nodiscard]]
		std::span<const std::byte> data() const noexcept;

		[[nodiscard]]
		std::size_t size() const noexcept;

		[[nodiscard]]
		bool empty() const noexcept;

		[[nodiscard]]
		const std::filesystem::path& path() const noexcept;

	private:

		BinaryFile(std::filesystem::path path, std::vector<std::byte> data);

		std::filesystem::path m_path;
		std::vector<std::byte> m_data;
	};
}