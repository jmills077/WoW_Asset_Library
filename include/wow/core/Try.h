#pragma once

#include <utility>

#include "wow/core/Error.h"
#include "wow/core/Result.h"

// Error-propagation helpers for functions that return wow::core::Result.
//
// They replace the repeated pattern
//
//     auto result = parse(...);
//     if (!result)
//     {
//         return Result<X>::failure(withContext("stage", result.error()));
//     }
//     auto value = std::move(result).value();
//
// with
//
//     WOW_TRY(auto value, parse(...), "stage");
//
// The enclosing function may return any Result<U>.

#define WOW_TRY_CONCAT_IMPL(a, b) a##b
#define WOW_TRY_CONCAT(a, b) WOW_TRY_CONCAT_IMPL(a, b)
#define WOW_TRY_TEMP WOW_TRY_CONCAT(wowTryResult_, __LINE__)

/// Evaluates `expr` (a Result<T>). On failure, returns the error from the
/// enclosing function with `context` prefixed to its message. On success,
/// moves the value into `declaration` (e.g. `auto header`).
#define WOW_TRY(declaration, expr, context)                                  \
    auto WOW_TRY_TEMP = (expr);                                              \
    if (!WOW_TRY_TEMP)                                                       \
    {                                                                        \
        return ::wow::core::Failure{::wow::core::withContext(                \
            (context), std::move(WOW_TRY_TEMP).error())};                    \
    }                                                                        \
    declaration = std::move(WOW_TRY_TEMP).value()

/// Like WOW_TRY for a Result<void>, or when the value is not needed.
#define WOW_TRY_VOID(expr, context)                                          \
    do                                                                       \
    {                                                                        \
        auto wowTryVoidResult = (expr);                                      \
        if (!wowTryVoidResult)                                               \
        {                                                                    \
            return ::wow::core::Failure{::wow::core::withContext(            \
                (context), std::move(wowTryVoidResult).error())};            \
        }                                                                    \
    } while (false)
