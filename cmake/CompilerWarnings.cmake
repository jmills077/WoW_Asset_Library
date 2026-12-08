# Applies the project's warning set to a target.
# WOW_WARNINGS_AS_ERRORS turns warnings into errors (used by CI).
option(WOW_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

function(wow_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
        if(WOW_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion)
        if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            # Parsers check "count > vector::max_size()" so they stay safe
            # on 32-bit targets; on 64-bit Clang flags that as always false.
            target_compile_options(${target} PRIVATE
                -Wno-tautological-constant-out-of-range-compare)
        endif()
        if(WOW_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()
