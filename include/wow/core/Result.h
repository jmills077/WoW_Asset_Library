#pragma once

#include "Error.h"

#include <cstdio>
#include <cstdlib>
#include <optional>
#include <utility>
#include <variant>

namespace wow::core
{
	/// A failed result that converts to any Result<T>, so a function can
	/// `return Failure{error};` without naming its own return type.
	struct Failure
	{
		Error error;
	};

	namespace detail
	{
		/// Accessing value() on a failed Result (or error() on a successful
		/// one) is a programming error. Abort in every build configuration
		/// instead of relying on assert(), which is compiled out in Release.
		[[noreturn]]
		inline void invalidResultAccess(const char* what) noexcept
		{
			std::fputs(what, stderr);
			std::fputc('\n', stderr);
			std::abort();
		}
	}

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

		Result(Failure failure)
			: m_data(std::move(failure.error))
		{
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
			requireValue();
			return *std::get_if<T>(&m_data);
		}

		const T& value() const &
		{
			requireValue();
			return *std::get_if<T>(&m_data);
		}

		T&& value()&&
		{
			requireValue();
			return std::move(*std::get_if<T>(&m_data));
		}

		const Error& error() const&
		{
			requireError();
			return *std::get_if<Error>(&m_data);
		}

		Error&& error()&&
		{
			requireError();
			return std::move(*std::get_if<Error>(&m_data));
		}

	private:
		void requireValue() const noexcept
		{
			if (!hasValue())
			{
				detail::invalidResultAccess(
					"wow::core::Result: value() called on a failed result.");
			}
		}

		void requireError() const noexcept
		{
			if (hasValue())
			{
				detail::invalidResultAccess(
					"wow::core::Result: error() called on a successful result.");
			}
		}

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

		Result(Failure failure)
			: m_error(std::move(failure.error))
		{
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
			requireError();
			return *m_error;
		}

		Error&& error()&&
		{
			requireError();
			return std::move(*m_error);
		}

	private:

		void requireError() const noexcept
		{
			if (hasValue())
			{
				detail::invalidResultAccess(
					"wow::core::Result: error() called on a successful result.");
			}
		}

		Result() = default;

		explicit Result(Error error)
			: m_error(std::move(error))
		{
		}

		std::optional<Error> m_error;
	};
}