#pragma once

#include "Error.h"

#include <cassert>
#include <optional>
#include <utility>
#include <variant>

namespace wow::core
{
	template<typename T>
	class [[nodiscard]] Result
	{
	public:

		static Result success(T value)
		{
			return Result(std::move(value));
		}

		static Result failure(Error error)
		{
			return Result(std::move(error));
		}

		[[nodiscard]]
		bool hasValue() const noexcept
		{
			return std::holds_alternative<T>(m_data);
		}

		explicit operator bool() const noexcept
		{
			return hasValue();
		}

		T& value() &
		{
			assert(hasValue());
			return *std::get_if<T>(&m_data);
		}

		const T& value() const &
		{
			assert(hasValue());
			return *std::get_if<T>(&m_data);
		}

		T&& value()&&
		{
			assert(hasValue());
			return std::move(*std::get_if<T>(&m_data));
		}

		const Error& error() const&
		{
			assert(!hasValue());
			return *std::get_if<Error>(&m_data);
		}

		Error&& error()&&
		{
			assert(!hasValue());
			return std::move(*std::get_if<Error>(&m_data));
		}

	private:
		explicit Result(T value) : m_data(std::move(value))
		{
		}

		explicit Result(Error error) : m_data(std::move(error))
		{
		}

		std::variant<T, Error> m_data;
	};

	template<>
	class [[nodiscard]] Result<void>
	{
	public:

		static Result success()
		{
			return Result();
		}

		static Result failure(Error error)
		{
			return Result(std::move(error));
		}

		[[nodiscard]]
		bool hasValue() const noexcept
		{
			return !m_error.has_value();
		}

		explicit operator bool() const noexcept
		{
			return hasValue();
		}

		const Error& error() const&
		{
			assert(!hasValue());
			return *m_error;
		}

		Error&& error()&&
		{
			assert(!hasValue());
			return std::move(*m_error);
		}

	private:

		Result() = default;

		explicit Result(Error error)
			: m_error(std::move(error))
		{
		}

		std::optional<Error> m_error;
	};
}